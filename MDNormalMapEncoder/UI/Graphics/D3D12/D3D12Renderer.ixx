module;

/////////////
// LINKING //
/////////////
#pragma comment(lib, "dxguid.lib")

#include <d3d12.h>
#include <dxgi1_5.h>
#include <dxgidebug.h>

#include "imgui.h"
#include "backends/imgui_impl_dx12.h"

export module GraphicsClass:D3D12Renderer;

import :IRenderer;

export class D3D12Renderer : public IRenderer
{
	static const int APP_NUM_FRAMES_IN_FLIGHT = 2;
	static const int APP_NUM_BACK_BUFFERS = 2;
	static const int APP_SRV_HEAP_SIZE = 64;

	ID3D12Device* m_pDevice{ nullptr };
	IDXGIFactory5* m_pDXGIFactory{ nullptr };
	ID3D12CommandQueue* m_pCommandQueue{ nullptr };
	ID3D12DescriptorHeap* m_pRenderTargetViewDescriptorHeap{ nullptr };
	ID3D12DescriptorHeap* m_pShaderResourceViewDescriptorHeap{ nullptr };
	D3D12_CPU_DESCRIPTOR_HANDLE m_oMainRenderTargetDescriptors[APP_NUM_BACK_BUFFERS] = {};

	static ID3D12Debug* EnableDebugLayer()
	{
		ID3D12Debug* pDebugInterface = nullptr;
		if (HRESULT oResult = D3D12GetDebugInterface(IID_PPV_ARGS(&pDebugInterface)); SUCCEEDED(oResult))
			pDebugInterface->EnableDebugLayer();
		else
			throw std::runtime_error("Failed to obtain D3D Debug Layer");
		return pDebugInterface;
	}

	static ID3D12Device* CreateDevice()
	{
		ID3D12Device* pDevice{ nullptr };
		constexpr D3D_FEATURE_LEVEL eFeatureLevel = D3D_FEATURE_LEVEL_11_0;
		if (FAILED(D3D12CreateDevice(nullptr, eFeatureLevel, IID_PPV_ARGS(&pDevice))))
			throw std::runtime_error("Failed to create D3D Device");
		return pDevice;
	}

	static void SetupDebugInterface(ID3D12Device& _oDevice, ID3D12Debug& _oDebugInterface)
	{
		ID3D12InfoQueue* pInfoQueue = nullptr;
		_oDevice.QueryInterface(IID_PPV_ARGS(&pInfoQueue));
		pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true);
		pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, true);
		pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, true);
		// Disable breaking on this warning because of a suspected bug in the D3D12 SDK layer, see #9084 for details.
		constexpr int D3D12_MESSAGE_ID_FENCE_ZERO_WAIT_ = 1424; // not in all copies of d3d12sdklayers.h
		D3D12_MESSAGE_ID oDisabledMessages[] = { (D3D12_MESSAGE_ID)D3D12_MESSAGE_ID_FENCE_ZERO_WAIT_ };
		D3D12_INFO_QUEUE_FILTER oFilter = {
			.AllowList = {},
			.DenyList = {
				.NumCategories = 0,
				.pCategoryList = nullptr,
				.NumSeverities = 0,
				.pSeverityList = nullptr,
				.NumIDs = 1,
				.pIDList = oDisabledMessages
			}
		};
		pInfoQueue->AddStorageFilterEntries(&oFilter);
		pInfoQueue->Release();
	}

	static IDXGIFactory5* CreateDXGIFactory()
	{
		IDXGIFactory5* pFactory{ nullptr };
		if (HRESULT oResult = CreateDXGIFactory1(IID_PPV_ARGS(&pFactory)); FAILED(oResult))
			throw std::runtime_error("Failed to create DXGI Factory");
		return pFactory;
	}

	static ID3D12DescriptorHeap* CreateRenderTargetViewDescriptorHeap(ID3D12Device& _oDevice)
	{
		ID3D12DescriptorHeap* pRenderTargetViewDescriptorHeap{ nullptr };
		D3D12_DESCRIPTOR_HEAP_DESC oDescriptorHeapDescription = {
			.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
			.NumDescriptors = 1,
			.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE,
			.NodeMask = 1,
		};
		if (HRESULT oResult = _oDevice.CreateDescriptorHeap(&oDescriptorHeapDescription, IID_PPV_ARGS(&pRenderTargetViewDescriptorHeap)); FAILED(oResult))
			throw std::runtime_error("Failed to create D3D Descriptor Heap");
		return pRenderTargetViewDescriptorHeap;
	}

	static void FillRenderTargetDescriptors(ID3D12Device& _oDevice, ID3D12DescriptorHeap& _oDescriptorHeap, D3D12_CPU_DESCRIPTOR_HANDLE* _pMainRenderTargetDescriptors)
	{
		SIZE_T uRenderTargetViewDescriptorSize = _oDevice.GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
		D3D12_CPU_DESCRIPTOR_HANDLE oRenderTargetViewHandle = _oDescriptorHeap.GetCPUDescriptorHandleForHeapStart();
		for (size_t uBufferIndex = 0; uBufferIndex < APP_NUM_BACK_BUFFERS; ++uBufferIndex)
		{
			_pMainRenderTargetDescriptors[uBufferIndex] = oRenderTargetViewHandle;
			oRenderTargetViewHandle.ptr += uRenderTargetViewDescriptorSize;
		}
	}

	static ID3D12DescriptorHeap* CreateShaderResourceViewDescriptorHeap(ID3D12Device& _oDevice)
	{
		ID3D12DescriptorHeap* pShaderResourceViewDescriptorHeap{ nullptr };
		D3D12_DESCRIPTOR_HEAP_DESC oDescriptorHeapDescription = {
			.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
			.NumDescriptors = APP_SRV_HEAP_SIZE,
			.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
			.NodeMask = 0
		};
		if (HRESULT oResult = _oDevice.CreateDescriptorHeap(&oDescriptorHeapDescription, IID_PPV_ARGS(&pShaderResourceViewDescriptorHeap)); FAILED(oResult))
			throw std::runtime_error("Failed to create D3D Shader Resource View Descriptor Heap");
		return pShaderResourceViewDescriptorHeap;
	}

	static ID3D12CommandQueue* CreateD3DCommandQueue(ID3D12Device& _oDevice)
	{
		ID3D12CommandQueue* pCommandQueue{ nullptr };
		D3D12_COMMAND_QUEUE_DESC oQueueDesc = {
			.Type = D3D12_COMMAND_LIST_TYPE_DIRECT,
			.Priority = 0,
			.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE,
			.NodeMask = 0
		};
		if (HRESULT oResult = _oDevice.CreateCommandQueue(&oQueueDesc, IID_PPV_ARGS(&pCommandQueue)); FAILED(oResult))
			throw std::runtime_error("Failed to create D3D Command Queue");
		return pCommandQueue;
	}

public:
	virtual void InitializeImGui() final override
	{
		ID3D12Debug* pDebugInterface = EnableDebugLayer();
		m_pDevice = CreateDevice();
		SetupDebugInterface(*m_pDevice, *pDebugInterface);
		pDebugInterface->Release();
		m_pRenderTargetViewDescriptorHeap = CreateRenderTargetViewDescriptorHeap(*m_pDevice);
		m_pShaderResourceViewDescriptorHeap = CreateShaderResourceViewDescriptorHeap(*m_pDevice);

		FillRenderTargetDescriptors(*m_pDevice, *m_pRenderTargetViewDescriptorHeap, m_oMainRenderTargetDescriptors);

		m_pCommandQueue = CreateD3DCommandQueue(*m_pDevice);
	}

	virtual void ShutdownImGui() final override {}
	virtual void BeginFrameImGui() final override {}
	virtual void RenderDrawDataImGui(ImDrawData* _pDrawData) final override {}

	virtual void SetMainRenderTarget() final override
	{

	}

	virtual void ClearMainRenderTarget(const std::array<float, 4>& _oClearColor) final override
	{

	}

	virtual bool IsWindowOccluded() final override
	{
		return false;
	}

	virtual bool Present(bool _bIsPresentTest = false) final override
	{
		return false;
	}

	virtual void ResizeBuffers(unsigned int _uWidth, unsigned int _uHeight) final override
	{
	}
};

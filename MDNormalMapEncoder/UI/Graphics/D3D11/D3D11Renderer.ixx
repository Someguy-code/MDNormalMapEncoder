module;

/////////////
// LINKING //
/////////////
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d11.h>
#include <dxgidebug.h>
#include <windows.h>

#include "imgui.h"
#include "backends/imgui_impl_dx11.h"

export module GraphicsClass:D3D11Renderer;

import :IRenderer;
import DebugUtils;
import ScreenUtils;
import std;

template <class T>
concept HasRelease  = requires (T Reference)
{
	{ Reference.Release() } -> std::same_as<ULONG>;
};

export class D3D11Renderer : public IRenderer
{
	static constexpr unsigned int m_scuDirectXInitializationFlags = D3D11_CREATE_DEVICE_DEBUG;
	static constexpr D3D_FEATURE_LEVEL m_scuFeatureLevel = D3D_FEATURE_LEVEL_10_0;
	static constexpr DXGI_FORMAT m_scuOutputFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

	bool m_bVSyncEnabled;

	IDXGISwapChain* m_pSwapChain{nullptr};
	ID3D11Device* m_pDevice{nullptr};
	ID3D11DeviceContext* m_pDeviceContext{nullptr};
	ID3D11RenderTargetView* m_pRenderTargetView{nullptr};

	static DXGI_MODE_SCANLINE_ORDER GetScanlineOrder(const DISPLAYCONFIG_PATH_TARGET_INFO& _oScreenInfo)
	{
		switch (_oScreenInfo.scanLineOrdering)
		{
		case DISPLAYCONFIG_SCANLINE_ORDERING_PROGRESSIVE:
			return DXGI_MODE_SCANLINE_ORDER_PROGRESSIVE;
		case DISPLAYCONFIG_SCANLINE_ORDERING_INTERLACED_UPPERFIELDFIRST:
			return DXGI_MODE_SCANLINE_ORDER_UPPER_FIELD_FIRST;
		case DISPLAYCONFIG_SCANLINE_ORDERING_INTERLACED_LOWERFIELDFIRST:
			return DXGI_MODE_SCANLINE_ORDER_LOWER_FIELD_FIRST;
		default:
			return DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
		}
	}

	static DXGI_MODE_SCALING GetScalingMode(const DISPLAYCONFIG_PATH_TARGET_INFO& _oScreenInfo)
	{
		switch (_oScreenInfo.scaling)
		{
		case DISPLAYCONFIG_SCALING_IDENTITY:
			return DXGI_MODE_SCALING_CENTERED;
		case DISPLAYCONFIG_SCALING_CENTERED:
			return DXGI_MODE_SCALING_CENTERED;
		case DISPLAYCONFIG_SCALING_STRETCHED:
			return DXGI_MODE_SCALING_STRETCHED;
		default:
			return DXGI_MODE_SCALING_UNSPECIFIED;
		}
	}

	static std::tuple<IDXGISwapChain*, ID3D11Device*, ID3D11DeviceContext*> SetupSwapChain(HWND _oWindowHandle, size_t _uPositionX, size_t _uPositionY, unsigned int _uWindowWidth, unsigned int _uWindowHeight, bool _bVsyncEnabled)
	{
		DISPLAYCONFIG_PATH_TARGET_INFO oScreenInfo = ScreenUtils::GetTargetInfoFoRect({ static_cast<LONG>(_uPositionX), static_cast<LONG>(_uPositionY), static_cast<LONG>(_uWindowWidth), static_cast<LONG>(_uWindowHeight) });
		DXGI_SWAP_CHAIN_DESC oSwapChainDescription = {
			.BufferDesc = {
				.Width = _uWindowWidth,
				.Height = _uWindowHeight,
				.RefreshRate = {
					.Numerator = _bVsyncEnabled ? oScreenInfo.refreshRate.Numerator : 0,
					.Denominator = _bVsyncEnabled ? oScreenInfo.refreshRate.Denominator : 1,
				},
				.Format = m_scuOutputFormat,
				.ScanlineOrdering = GetScanlineOrder(oScreenInfo),
				.Scaling = GetScalingMode(oScreenInfo)
			},
			// No multisampling
			.SampleDesc = {
				.Count = 1,
				.Quality = 0
			},
			.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
			.BufferCount = 2,
			.OutputWindow = _oWindowHandle,
			.Windowed = TRUE,
			.SwapEffect = DXGI_SWAP_EFFECT_DISCARD,
			.Flags = 0
		};

		const D3D_FEATURE_LEVEL FeatureLevel = m_scuFeatureLevel;

		// Create the swap chain, Direct3D device, and Direct3D device context.
		IDXGISwapChain* pSwapChain = nullptr;
		ID3D11Device* pDevice = nullptr;
		ID3D11DeviceContext* pDeviceContext = nullptr;
		HRESULT hResult = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, m_scuDirectXInitializationFlags, &FeatureLevel, 1, D3D11_SDK_VERSION,
			&oSwapChainDescription, &pSwapChain, &pDevice, nullptr, &pDeviceContext);
		if (FAILED(hResult))
			throw std::runtime_error(std::format("Failed to create swap chain: {}", DebugUtils::GetHResultErrorMessage(hResult)));

		return { pSwapChain, pDevice, pDeviceContext };
	}

	static ID3D11RenderTargetView* SetupBackBufferRenderTargetView(IDXGISwapChain* _pSwapChain, ID3D11Device* _pDevice)
	{
		// Get the pointer to the back buffer.
		ID3D11Texture2D* pBackBuffer = nullptr;
		HRESULT oResult = _pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
		if (FAILED(oResult))
			throw std::runtime_error(std::format("Failed to retrieve the back buffer pointer: {}", DebugUtils::GetHResultErrorMessage(oResult)));

		// Create the render target view from the back buffer pointer.
		ID3D11RenderTargetView* pRenderTargetView = nullptr;
		oResult = _pDevice->CreateRenderTargetView(pBackBuffer, nullptr, &pRenderTargetView);
		if (FAILED(oResult))
			throw std::runtime_error(std::format("Failed to create render target view: {}", DebugUtils::GetHResultErrorMessage(oResult)));

		// Release pointer to the back buffer as we no longer need it.
		pBackBuffer->Release();

		return pRenderTargetView;
	}

	static void ReportLiveObjects()
	{
		const auto oHandle = GetModuleHandle(L"dxgidebug.dll");
		if (oHandle != INVALID_HANDLE_VALUE)
		{
			auto GetDebugInterface = reinterpret_cast<decltype(&DXGIGetDebugInterface)>(GetProcAddress(oHandle, "DXGIGetDebugInterface"));
			if (GetDebugInterface) // TODO FIXME: "DXGIGetDebugInterface" not found on certain systems
			{
				IDXGIDebug* pDebug = nullptr;
				GetDebugInterface(__uuidof(IDXGIDebug), (void**)&pDebug);
				if (pDebug)
				{
					const GUID DXGI_DEBUG_ALL = { 0xe48ae283, 0xda80, 0x490b,{ 0x87, 0xe6,  0x43,  0xe9,  0xa9,  0xcf,  0xda,  0x8 } };
					pDebug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
				}
			}
		}
	}

	template<HasRelease T>
	static void SafeRelease(T* _pObject)
	{
		if (_pObject)
			_pObject->Release();
	}

public:
	D3D11Renderer(HWND _oWindowHandle, unsigned int _uPositionX, unsigned int _uPositionY, unsigned int _uScreenWidth, unsigned int _uScreenHeight, bool _bVsyncEnabled)
		: m_bVSyncEnabled(_bVsyncEnabled)
	{
		std::tie(m_pSwapChain, m_pDevice, m_pDeviceContext) = SetupSwapChain(_oWindowHandle, _uPositionX, _uPositionY, _uScreenWidth, _uScreenHeight, _bVsyncEnabled);
		m_pRenderTargetView = SetupBackBufferRenderTargetView(m_pSwapChain, m_pDevice);
	}

	~D3D11Renderer()
	{
		SafeRelease(m_pRenderTargetView);
		SafeRelease(m_pDeviceContext);
		SafeRelease(m_pDevice);
		SafeRelease(m_pSwapChain);

		ReportLiveObjects();
	}

protected:
	void InitializeImGui() final override
	{
		ImGui_ImplDX11_Init(m_pDevice, m_pDeviceContext);
	}

	virtual void ShutdownImGui() final override
	{
		ImGui_ImplDX11_Shutdown();
	}

	virtual void BeginFrameImGui() final override
	{
		ImGui_ImplDX11_NewFrame();
	}

	virtual void RenderDrawDataImGui(ImDrawData* _pDrawData) final override
	{
		ImGui_ImplDX11_RenderDrawData(_pDrawData);
	}

	void SetMainRenderTarget() final override
	{
		m_pDeviceContext->OMSetRenderTargets(1, &m_pRenderTargetView, nullptr);
	}

	void ClearMainRenderTarget(const std::array<float, 4>& _oClearColor) final override
	{
		m_pDeviceContext->ClearRenderTargetView(m_pRenderTargetView, _oClearColor.data());
	}

	bool IsWindowOccluded() final override
	{
		return Present(true);
	}

	bool Present(bool _bIsPresentTest = false) final override
	{
		const HRESULT oResult = m_pSwapChain->Present((m_bVSyncEnabled && !_bIsPresentTest ) ? 1 : 0, _bIsPresentTest ? DXGI_PRESENT_TEST : 0);
		if (FAILED(oResult))
			throw std::runtime_error(std::format("Failed to present swap chain: {}", DebugUtils::GetHResultErrorMessage(oResult)));
		return oResult == DXGI_STATUS_OCCLUDED;
	}

	void ResizeBuffers(unsigned int _uWidth, unsigned int _uHeight) final override
	{
		SafeRelease(m_pRenderTargetView);
		const HRESULT oResult = m_pSwapChain->ResizeBuffers(0, _uWidth, _uHeight, DXGI_FORMAT_UNKNOWN, 0);
		if (FAILED(oResult))
			throw std::runtime_error(std::format("Failed to resize swap chain buffers: {}", DebugUtils::GetHResultErrorMessage(oResult)));
		m_pRenderTargetView = SetupBackBufferRenderTargetView(m_pSwapChain, m_pDevice);
	}
};

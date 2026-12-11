module;
#include "imgui.h"
#include "backends/imgui_impl_dx12.h"

export module GraphicsClass:D3D12Renderer;

import :IRenderer;

export class D3D12Renderer : public IRenderer
{
public:
	virtual void InitializeImGui() final override
	{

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

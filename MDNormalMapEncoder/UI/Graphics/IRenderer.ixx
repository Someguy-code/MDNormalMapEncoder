module;
#include "imgui.h"

export module GraphicsClass:IRenderer;

import std;

export class IRenderer
{
public:
	virtual ~IRenderer() {};

	virtual void InitializeImGui() = 0;
	virtual void ShutdownImGui() = 0;
	virtual void BeginFrameImGui() = 0;
	virtual void RenderDrawDataImGui(ImDrawData* _pDrawData) = 0;

	virtual void SetMainRenderTarget() = 0;
	virtual void ClearMainRenderTarget(const std::array<float, 4>& _oClearColor) = 0;
	virtual bool IsWindowOccluded() = 0;
	virtual bool Present(bool _bIsPresentTest = false) = 0;
	virtual void ResizeBuffers(unsigned int _uWidth, unsigned int _uHeight) = 0;
};
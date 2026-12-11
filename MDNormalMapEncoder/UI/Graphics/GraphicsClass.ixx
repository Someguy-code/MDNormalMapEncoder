module;

#include <windows.h>

//#include <EventManager/EventListener.h>

export module GraphicsClass;

import :D3D11Renderer;
export import :IRenderer;
import std;

export class GraphicsClass
{
	size_t m_uWindowWidth;
	size_t m_uWindowHeight;
	std::unique_ptr<IRenderer> m_pRenderer;

	//cEventListener<cGraphicsClass> m_oEventListener;

public:
	GraphicsClass(HWND _HWND, unsigned int _uPositionX, unsigned int _uPositionY, unsigned int _uScreenWidth, unsigned int _uScreenHeight):
		m_pRenderer(std::unique_ptr<D3D11Renderer>(new D3D11Renderer(_HWND, _uPositionX, _uPositionY, _uScreenWidth, _uScreenHeight, true))),
		m_uWindowWidth(_uScreenWidth),
		m_uWindowHeight(_uScreenHeight)
	{
		//m_oEventListener.RegisterEventHandler(this, &cGraphicsClass::OnWindowResized, eEventType::WINDOW_RESIZED);
	}

	~GraphicsClass() = default;

	size_t GetWindowWidth() const { return m_uWindowWidth; };
	size_t GetWindowHeight() const { return m_uWindowHeight; };
	IRenderer* GetRenderer() { return m_pRenderer.get(); };

	bool Frame() { return true; }

	//void OnWindowResized(const cResizeWindowEvent& _oEvent);

private:
	bool Render() { return true; }
};

module;

#include <windows.h>

//#include <EventManager/EventListener.h>

export module GraphicsClass;

import D3D11Class;

export class GraphicsClass
{
	size_t m_uWindowWidth;
	size_t m_uWindowHeight;
	D3D11Class m_oD3D11Class;

	//cEventListener<cGraphicsClass> m_oEventListener;

public:
	GraphicsClass(HWND _HWND, unsigned int _uPositionX, unsigned int _uPositionY, unsigned int _uScreenWidth, unsigned int _uScreenHeight):
		m_oD3D11Class(_HWND, _uPositionX, _uPositionY, _uScreenWidth, _uScreenHeight, true),
		m_uWindowWidth(_uScreenWidth),
		m_uWindowHeight(_uScreenHeight)
	{
		//m_oEventListener.RegisterEventHandler(this, &cGraphicsClass::OnWindowResized, eEventType::WINDOW_RESIZED);
	}

	~GraphicsClass() = default;

	size_t GetWindowWidth() const { return m_uWindowWidth; };
	size_t GetWindowHeight() const { return m_uWindowHeight; };
	D3D11Class& GetD3D11Class() { return m_oD3D11Class; };

	bool Frame() { return true; }

	//void OnWindowResized(const cResizeWindowEvent& _oEvent);

private:
	bool Render() { return true; }
};

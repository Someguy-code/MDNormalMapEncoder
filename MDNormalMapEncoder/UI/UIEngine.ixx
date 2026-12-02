module;
#include <windows.h>

export module UI:UIEngine;

import :Window;
import :Concepts;
import DebugUtils;
import GraphicsClass;
import StringUtils;
import std;

export template<class T>
class UIEngine
{
	T* m_pWindowMessagesProcessor;
    Window<UIEngine> m_oWindow;
	std::unique_ptr<GraphicsClass> m_pGraphicsClass;

	bool m_bWindowOccluded{ false };

	struct ResizeData
	{
		UINT m_uWidth{ 0 };
		UINT m_uHeight{ 0 };
	};
	std::optional<ResizeData> m_oResizeData;

	std::optional<WPARAM> ProcessMessages()
	{
		std::optional<WPARAM> oQuitWParam;
		MSG oMessage;
		while (::PeekMessage(&oMessage, nullptr, 0U, 0U, PM_REMOVE))
		{
			::TranslateMessage(&oMessage);
			::DispatchMessage(&oMessage);
			if (oMessage.message == WM_QUIT)
			{
				oQuitWParam = oMessage.wParam;
			}
		}
		return oQuitWParam;
	}

public:
	UIEngine(T* _pWindowMessagesProcessor, int _iWindowPositionX, int _iWindowPositionY, unsigned int _uWindowWidth, unsigned int _uWindowHeight) :
		m_pWindowMessagesProcessor(_pWindowMessagesProcessor),
		m_oWindow(this, _iWindowPositionX, _iWindowPositionY, _uWindowWidth, _uWindowHeight, L"Megadrive normal map encoder", L"MDNormalMapEncoder", true, true)
	{
		static_assert(HasProcessWindowMessages<T>, "T must implement ProcessWindowMessages(HWND, UINT, WPARAM, LPARAM) -> LRESULT");
		m_pGraphicsClass = std::make_unique<GraphicsClass>(m_oWindow.GetWindowHandle(), _iWindowPositionX, _iWindowPositionY, _uWindowWidth, _uWindowHeight);
	}

	Window<UIEngine>& GetWindow()
	{
		return m_oWindow;
	}

	GraphicsClass* GetGraphicsClass()
	{
		return m_pGraphicsClass.get();
	}

	std::optional<int> StartFrame(bool& _bSkipFrame)
	{
		if (std::optional<WPARAM> oQuitParam = ProcessMessages(); oQuitParam.has_value())
			return oQuitParam.transform([](WPARAM _oWparam) { return static_cast<int>(_oWparam); });
		else
		{
			_bSkipFrame = m_bWindowOccluded && m_pGraphicsClass->GetD3D11Class().IsWindowOccluded();
			if (_bSkipFrame)
				::Sleep(10);
			else
				ConsumeResize();
			return std::nullopt;
		}
	}

	void EndFrame()
	{
		m_bWindowOccluded = m_pGraphicsClass->GetD3D11Class().Present();
	}

	void ConsumeResize()
	{
		if (m_oResizeData.has_value())
		{
			m_pGraphicsClass->GetD3D11Class().ResizeBuffers(m_oResizeData->m_uWidth, m_oResizeData->m_uHeight);
			m_oResizeData.reset();
		}
	}

	LRESULT ProcessWindowMessages(HWND _oWindowHandle, UINT _uMessage, WPARAM _wPARAM, LPARAM _lPARAM)
	{
		LRESULT uResult = 0;

		if (m_pWindowMessagesProcessor != nullptr)
		{
			uResult = m_pWindowMessagesProcessor->ProcessWindowMessages(_oWindowHandle, _uMessage, _wPARAM, _lPARAM);
			if (uResult != 0)
				return uResult;
		}

		switch (_uMessage)
		{
		case WM_SIZE:
			if (_wPARAM != SIZE_MINIMIZED) // Schedule resize. Do not perform immediately as we may get multiple WM_SIZE messages in a row
				m_oResizeData = ResizeData{ (UINT)LOWORD(_lPARAM), (UINT)HIWORD(_lPARAM) };
			break;
		case WM_CLOSE:
			DestroyWindow(_oWindowHandle);
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		case WM_SYSCOMMAND:
			if ((_wPARAM & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
				break;
		default:
			uResult = DefWindowProcA(_oWindowHandle, _uMessage, _wPARAM, _lPARAM);
			break;
		}
		return uResult;
	}
};


module;
#include <windows.h>

export module UIEngine;

import :Window;
import DebugUtils;
import GraphicsClass;
import StringUtils;
import std;

export class UIEngine
{
    Window<UIEngine> m_oWindow;
	std::unique_ptr<GraphicsClass> m_pGraphicsClass;

	WPARAM ProcessMessageLoop()
	{
        while (true)
        {
            MSG oMessage;
            switch (GetMessage(&oMessage, NULL, 0, 0))
            {
            case -1:
                throw std::runtime_error(std::format("GetMessage failed: {}", DebugUtils::GetLastErrorMessage()));
                break;
            case 0:
                //exit loop
                return oMessage.wParam;
                break;
            default:
                TranslateMessage(&oMessage);
                DispatchMessage(&oMessage);
                break;
            }
        }
        return 0;
	}

public:
	UIEngine(int _iWindowPositionX, int _iWindowPositionY, unsigned int _uWindowWidth, unsigned int _uWindowHeight) : 
		m_oWindow(this, _iWindowPositionX, _iWindowPositionY, _uWindowWidth, _uWindowHeight, L"Megadrive normal map encoder", L"MDNormalMapEncoder", true, true)
	{
		m_pGraphicsClass = std::make_unique<GraphicsClass>(m_oWindow.GetWindowHandle(), _iWindowPositionX, _iWindowPositionY, _uWindowWidth, _uWindowHeight);
	}

	int Execute()
	{
        return static_cast<int>(ProcessMessageLoop());
	}

	LRESULT ProcessWindowMessages(HWND _oWindowHandle, UINT _uMessage, WPARAM _wPARAM, LPARAM _lPARAM)
	{
		LRESULT uResult = 0;
		switch (_uMessage)
		{
		case WM_CLOSE:
			DestroyWindow(_oWindowHandle);
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		default:
			uResult = DefWindowProcA(_oWindowHandle, _uMessage, _wPARAM, _lPARAM);
			break;
		}
		return uResult;
	}
};


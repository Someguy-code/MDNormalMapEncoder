module;
/*#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"*/

export module UI;

import UIEngine;

export class UI
{
	UIEngine m_oUIEngine;
public:
	UI(int _iWindowPositionX, int _iWindowPositionY, unsigned int _uWindowWidth, unsigned int _uWindowHeight) :
		m_oUIEngine(_iWindowPositionX, _iWindowPositionY, _uWindowWidth, _uWindowHeight)
	{
	}

	int Execute()
	{
		return m_oUIEngine.Execute();
	}
};
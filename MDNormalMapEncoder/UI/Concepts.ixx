module;
#include <windows.h>

export module UI:Concepts;

import std;

export template <class T>
concept HasProcessWindowMessages = requires (T Reference, HWND _oWindowHandle, UINT _uMessage, WPARAM _wPARAM, LPARAM _lPARAM)
{
	{ Reference.ProcessWindowMessages(_oWindowHandle, _uMessage, _wPARAM, _lPARAM) } -> std::same_as<LRESULT>;
};

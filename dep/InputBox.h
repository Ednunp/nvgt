#pragma once

#include <windows.h>
#include <string>

// password: altered for SpaceBlaster's copy (Ednunp/nvgt), what's typed shows as stars, with a Show password button after it.
std::wstring InputBox(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szDefaultText = L"", HWND hWnd = NULL, bool password = false);
BOOL InfoBox(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szText, HWND hWnd=NULL);

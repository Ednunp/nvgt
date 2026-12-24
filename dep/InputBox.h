#pragma once

#include <windows.h>
#include <string>

// password: altered for SpaceBlaster's copy (Ednunp/nvgt), what's typed shows as stars, with a Show password button after it.
// many_lines: altered for SpaceBlaster's copy too, Enter starts a new line in the field, and Tab goes on to OK.
std::wstring InputBox(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szDefaultText = L"", HWND hWnd = NULL, bool password = false, bool many_lines = false);
BOOL InfoBox(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szText, HWND hWnd=NULL);
// Altered for SpaceBlaster's copy (Ednunp/nvgt): with a button of the game's own under the text, one Tab along from it and
// before Close; the focus starts on the text. 2 when that button shut the box, 1 when it was shut any other way, 0 when it
// couldn't be made.
int InfoBoxChoice(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szText, const std::wstring& szButton, HWND hWnd=NULL);

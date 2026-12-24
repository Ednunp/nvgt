// Logic and much/most code from the SG_InputBox code project article, though modified quite a bit at this point. Currently multiple concurrent input boxes are not supported.
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE

#include <windows.h>
#include <tchar.h>
#include "InputBox.h"

#define ASPECT_RATIO_X  2
#define ASPECT_RATIO_Y  2
#define TOP_EDGE        10 * ASPECT_RATIO_Y
#define INPUTBOX_WIDTH  500 * ASPECT_RATIO_X
#define INPUTBOX_HEIGHT 150 * ASPECT_RATIO_Y
#define TEXTEDIT_HEIGHT 30 * ASPECT_RATIO_Y
#define BUTTON_HEIGHT   25 * ASPECT_RATIO_Y
#define BUTTON_WIDTH    120 * ASPECT_RATIO_X
#define FONT_HEIGHT     20 * ASPECT_RATIO_Y

#define CLASSNAME                   _T("NVGTTextbox")
#define PUSH_BUTTON                 _T("Button")
#define FONT_NAME                   _T("Times")
#define SetFontToControl(n)         SendMessage((n), WM_SETFONT, (WPARAM)m_hFont, 0);
#define SOFT_BLUE RGB(206,214,240)
#define REPORTERROR ReportError(__FUNCTION__)
void ReportError(const char *CallingFunction);

HFONT m_hFont = NULL;
HWND m_hWndInputBox = NULL;
HWND m_hWndParent = NULL;
HWND m_hWndEdit = NULL;
HWND m_hWndOK = NULL;
HWND m_hWndCancel = NULL;
HWND m_hWndPrompt = NULL;
bool infobox = false;
// Altered for SpaceBlaster's copy (Ednunp/nvgt): a box of many lines. Enter in the field starts a new line rather than sending
// what's typed, Tab goes on to OK, and Enter on OK sends it. Enter on Cancel cancels.
bool manylinesbox = false;
// Altered for SpaceBlaster's copy (Ednunp/nvgt): a password box. What's typed shows as stars, and a Show password
// toggle button sits between the field and OK, so Tab reaches it before OK. Enter on it toggles it rather than
// sending what's typed.
bool passwordbox = false;
HWND m_hWndShow = NULL;
// Where the focus was as the box last lost it, to put back when it comes to the front again (SpaceBlaster's copy).
HWND m_hWndLastFocus = NULL;
// Altered for SpaceBlaster's copy (Ednunp/nvgt): an info box with a button of the game's own under the text, between the
// text and Close in the Tab order. The focus starts on the text, as in any info box. Enter or Space on the button shuts the
// box and says so (InfoBoxChoice gives 2); Enter anywhere else shuts it as ever.
std::wstring choicebuttonlabel;
HWND m_hWndChoice = NULL;
bool choicepressed = false;
#define CHOICE_BUTTON_ROOM (infobox && !choicebuttonlabel.empty() ? BUTTON_HEIGHT + 20 : 0)
#define PASSWORD_CHAR L'*'
static HBRUSH hbrBkgnd = NULL;

// Get the type of control (used in clipboard preservation and alignment helpers)
int GetRelevantControlType(HWND window) {
	if (!window) return -1;
	if (!IsWindow(window)) return -1;
	wchar_t c[32];
	GetClassName(window, c, 32);
	if (wcscmp(c, L"Static") == 0) return 1;
	if (wcscmp(c, L"Edit") == 0) return 2;
return 0;
}

// Control alignment helper
void SetControlAlignment(HWND h, int align) {
	if (!h) return;
	int type=GetRelevantControlType(h);
	if (type < 1) return; // Not valid control.
	LONG_PTR s = GetWindowLongPtr(h, GWL_STYLE);
	if (type == 1) {
		s &= ~(SS_LEFT | SS_CENTER | SS_RIGHT);
		s |= (align==0?SS_LEFT:align==1?SS_CENTER:SS_RIGHT);
	} else {
		s &= ~(ES_LEFT | ES_CENTER | ES_RIGHT);
		s |= (align==0?ES_LEFT:align==1?ES_CENTER:ES_RIGHT);
	}
	SetWindowLongPtr(h, GWL_STYLE, s);
	SetWindowPos(h, NULL, 0,0,0,0, SWP_NOZORDER|SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_FRAMECHANGED);
}

LRESULT CALLBACK InputBoxWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	LOGFONT lfont;
	HINSTANCE m_hInst = NULL;
	switch (message) {
		case WM_CTLCOLORSTATIC: {
			HDC hdcStatic = (HDC)wParam;
			if (hbrBkgnd == NULL)
				hbrBkgnd = CreateSolidBrush(SOFT_BLUE);
			SetTextColor(hdcStatic, RGB(0, 0, 0));
			SetBkColor(hdcStatic, SOFT_BLUE);
			return (INT_PTR)hbrBkgnd;
		}
		break;
		case WM_CREATE:
			// Define out font
			memset(&lfont, 0, sizeof(lfont));
			lstrcpy(lfont.lfFaceName, FONT_NAME);
			lfont.lfHeight = FONT_HEIGHT;
			lfont.lfWeight = FW_NORMAL;//FW_BOLD;
			lfont.lfItalic = FALSE;
			lfont.lfCharSet = DEFAULT_CHARSET;
			lfont.lfOutPrecision = OUT_DEFAULT_PRECIS;
			lfont.lfClipPrecision = CLIP_DEFAULT_PRECIS;
			lfont.lfQuality = DEFAULT_QUALITY;
			lfont.lfPitchAndFamily = DEFAULT_PITCH;
			m_hFont = CreateFontIndirect(&lfont);
			m_hInst = GetModuleHandle(NULL);
			// The SG_InputBox Caption Static text
			m_hWndPrompt = CreateWindowEx(WS_EX_STATICEDGE, _T("static"), _T(""), WS_VISIBLE | WS_CHILD, 5, TOP_EDGE, INPUTBOX_WIDTH - BUTTON_WIDTH - 50, BUTTON_HEIGHT * 2 + TOP_EDGE, hWnd, NULL, m_hInst, NULL);
			if (m_hWndPrompt == NULL) {
				REPORTERROR;
				return NULL;
			}
			// setting font
			SetFontToControl(m_hWndPrompt);
			// The TextEdit Control - For the text to be input
			m_hWndEdit = CreateWindowEx(WS_EX_STATICEDGE, L"edit", _T(""), WS_VISIBLE | WS_CHILD | WS_TABSTOP | (infobox ? WS_VSCROLL | ES_WANTRETURN | ES_MULTILINE : manylinesbox ? WS_VSCROLL | ES_WANTRETURN | ES_MULTILINE | ES_AUTOVSCROLL : ES_AUTOHSCROLL) | (passwordbox ? ES_PASSWORD : 0), 5, TOP_EDGE + BUTTON_HEIGHT * 2 + 30, INPUTBOX_WIDTH - 30, TEXTEDIT_HEIGHT, hWnd, NULL, m_hInst, NULL);
			if (m_hWndEdit == NULL) {
				REPORTERROR;
				return NULL;
			}
			SetFontToControl(m_hWndEdit);
			SendMessage(m_hWndEdit, EM_SETLIMITTEXT, 0, 0);
			// The Show password button, made after the field and before OK so that Tab reaches it between them.
			if (passwordbox) {
				SendMessage(m_hWndEdit, EM_SETPASSWORDCHAR, PASSWORD_CHAR, 0);
				m_hWndShow = CreateWindowEx(WS_EX_STATICEDGE, PUSH_BUTTON, _T("Show password"), WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX | BS_PUSHLIKE, 5, TOP_EDGE + BUTTON_HEIGHT * 2 + 30 + TEXTEDIT_HEIGHT + 10, BUTTON_WIDTH + 60, BUTTON_HEIGHT, hWnd, NULL, m_hInst, NULL);
				if (m_hWndShow == NULL) {
					REPORTERROR;
					return NULL;
				}
				SetFontToControl(m_hWndShow);
			}
			// SpaceBlaster's copy: the game's own button, under the text and made after it, so Tab goes from the text to it
			// and then to Close.
			if (infobox && !choicebuttonlabel.empty()) {
				m_hWndChoice = CreateWindowEx(WS_EX_STATICEDGE, PUSH_BUTTON, choicebuttonlabel.c_str(), WS_VISIBLE | WS_CHILD | WS_TABSTOP, 5, TOP_EDGE + BUTTON_HEIGHT * 2 + 30 + TEXTEDIT_HEIGHT + 10, BUTTON_WIDTH + 160, BUTTON_HEIGHT, hWnd, NULL, m_hInst, NULL);
				if (m_hWndChoice == NULL) {
					REPORTERROR;
					return NULL;
				}
				SetFontToControl(m_hWndChoice);
			}
			// The Confirm button
			if (!infobox) {
				m_hWndOK = CreateWindowEx(WS_EX_STATICEDGE, PUSH_BUTTON, _T("OK"), WS_VISIBLE | WS_CHILD | WS_TABSTOP, INPUTBOX_WIDTH - BUTTON_WIDTH - 30, TOP_EDGE, BUTTON_WIDTH, BUTTON_HEIGHT, hWnd, NULL, m_hInst, NULL);
				if (m_hWndOK == NULL) {
					REPORTERROR;
					return NULL;
				}
				// setting font
				SetFontToControl(m_hWndOK);
			}
			// The Cancel button
			m_hWndCancel = CreateWindowEx(WS_EX_STATICEDGE, PUSH_BUTTON, infobox ? _T("Close") : _T("Cancel"), WS_VISIBLE | WS_CHILD | WS_TABSTOP, INPUTBOX_WIDTH - BUTTON_WIDTH - 30, TOP_EDGE + BUTTON_HEIGHT + 15, BUTTON_WIDTH, BUTTON_HEIGHT, hWnd, NULL, m_hInst, NULL);
			if (m_hWndCancel == NULL) {
				REPORTERROR;
				return NULL;
			}
			// setting font
			SetFontToControl(m_hWndCancel);
			SetFocus(m_hWndEdit);
			break;
		// SpaceBlaster's copy: coming back to the box from another program puts the focus back where it was - the field,
		// to begin with - as a real dialog does. DefWindowProc gave it to the box's own window instead, so typing and
		// Control V went nowhere until Tab was pressed.
		case WM_ACTIVATE:
			if (LOWORD(wParam) == WA_INACTIVE) {
				HWND f = GetFocus();
				if (f && IsChild(hWnd, f)) m_hWndLastFocus = f;
			} else if (!HIWORD(wParam)) {
				HWND to = m_hWndLastFocus && IsWindow(m_hWndLastFocus) && IsChild(hWnd, m_hWndLastFocus) ? m_hWndLastFocus : m_hWndEdit;
				if (to) SetFocus(to);
			}
			return 0;
		case WM_DESTROY:
			if (hbrBkgnd) {
				DeleteObject(hbrBkgnd);
				hbrBkgnd = NULL;
			}
			if (m_hFont) {
				DeleteObject(m_hFont);
				m_hFont = NULL;
			}
			//EnableWindow(m_hWndParent, TRUE);
			//SetForegroundWindow(m_hWndParent);
			break;
		case WM_COMMAND:
			switch (HIWORD(wParam)) {
				case BN_CLICKED:
					if (!infobox && (HWND)lParam == m_hWndOK)
						PostMessage(m_hWndInputBox, WM_KEYDOWN, VK_RETURN, 0);
					if ((HWND)lParam == m_hWndCancel)
						PostMessage(m_hWndInputBox, WM_KEYDOWN, VK_ESCAPE, 0);
					if (m_hWndChoice && (HWND)lParam == m_hWndChoice) {
						choicepressed = true;
						DestroyWindow(m_hWndInputBox);
					}
					if (m_hWndShow && (HWND)lParam == m_hWndShow) {
						bool shown = SendMessage(m_hWndShow, BM_GETCHECK, 0, 0) == BST_CHECKED;
						SendMessage(m_hWndEdit, EM_SETPASSWORDCHAR, shown ? 0 : PASSWORD_CHAR, 0);
						InvalidateRect(m_hWndEdit, NULL, TRUE);
					}
					break;
			}
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

void InputBoxReset() {
	m_hFont = NULL;
	m_hWndInputBox = NULL;
	m_hWndParent = NULL;
	m_hWndEdit = NULL;
	m_hWndOK = NULL;
	m_hWndCancel = NULL;
	m_hWndPrompt = NULL;
	m_hWndShow = NULL;
	m_hWndLastFocus = NULL;
	m_hWndChoice = NULL;
	choicepressed = false;
	hbrBkgnd = NULL;
}
HWND InputBoxCreateWindow(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szText, HWND hWnd) {
	InputBoxReset();
	RECT r;
	if (!hWnd)
		hWnd = GetDesktopWindow();
	GetWindowRect(hWnd, &r);
	HINSTANCE hInst = GetModuleHandle(NULL);
	WNDCLASSEX wcex;
	if (!GetClassInfoEx(hInst, CLASSNAME, &wcex)) {
		wcex.cbSize = sizeof(WNDCLASSEX);
		wcex.style = CS_HREDRAW | CS_VREDRAW;
		wcex.lpfnWndProc = (WNDPROC)InputBoxWndProc;
		wcex.cbClsExtra = 0;
		wcex.cbWndExtra = 0;
		wcex.hInstance = hInst;
		wcex.hIcon = NULL;//LoadIcon(hInst, (LPCTSTR)IDI_MYINPUTBOX);
		wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
		wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
		wcex.lpszMenuName = NULL;
		wcex.lpszClassName = CLASSNAME;
		wcex.hIconSm = NULL;
		if (RegisterClassEx(&wcex) == 0)
			REPORTERROR;
	}
	m_hWndParent = hWnd;
	/*WS_EX_TOOLWINDOW*/
	m_hWndInputBox = CreateWindowEx(WS_EX_DLGMODALFRAME, CLASSNAME, szCaption.c_str(), WS_OVERLAPPEDWINDOW | WS_CAPTION, (r.right - INPUTBOX_WIDTH) / 2, (r.bottom - INPUTBOX_HEIGHT) / 2, INPUTBOX_WIDTH, INPUTBOX_HEIGHT + (passwordbox ? BUTTON_HEIGHT + 20 : 0) + CHOICE_BUTTON_ROOM, m_hWndParent, NULL, NULL, NULL);
	if (m_hWndInputBox == NULL) {
		REPORTERROR;
		return NULL;
	}
	SetControlAlignment(m_hWndPrompt, 1);
	//SetWindowTitle(m_hWndEdit, szPrompt);
	SetWindowText(m_hWndPrompt, szPrompt.c_str());
	SetControlAlignment(m_hWndEdit, 1);
	SetForegroundWindow(m_hWndInputBox);
	// Set default button
	if (m_hWndOK) SendMessage((HWND)m_hWndOK, BM_SETSTYLE, (WPARAM)LOWORD(BS_DEFPUSHBUTTON), MAKELPARAM(TRUE, 0));
	SendMessage((HWND)m_hWndCancel, BM_SETSTYLE, (WPARAM)LOWORD(BS_PUSHBUTTON), MAKELPARAM(TRUE, 0));
	// Set default text
	SendMessage(m_hWndEdit, EM_SETSEL, 0, -1);
	SendMessage(m_hWndEdit, EM_REPLACESEL, 0, (LPARAM)szText.c_str());
	if (szText.size() > 0) SendMessage(m_hWndEdit, EM_SETSEL, 0, -1);
	if (infobox) {
		SendMessage(m_hWndEdit, EM_SETREADONLY, TRUE, 0);
		SendMessage(m_hWndEdit, EM_SETSEL, 0, 0);
	}
	SetFocus(m_hWndEdit);
	EnableWindow(m_hWndParent, FALSE);
	ShowWindow(m_hWndInputBox, SW_SHOW);
	UpdateWindow(m_hWndInputBox);
	return m_hWndInputBox;
}
std::wstring InputBoxMessageLoop() {
	std::wstring result = _T("");
	MSG msg;
	while (true) {
		if (!IsWindow(m_hWndInputBox)) break;
		if (!GetMessage(&msg, NULL, 0, 0)) break;
		if (msg.message == WM_KEYDOWN) {
			// SpaceBlaster's copy: Enter on the game's own button is that button.
			if (msg.wParam == VK_RETURN && m_hWndChoice && GetFocus() == m_hWndChoice) {
				choicepressed = true;
				DestroyWindow(m_hWndInputBox);
				continue;
			}
			if (msg.wParam == VK_RETURN && m_hWndShow && GetFocus() == m_hWndShow) {
				SendMessage(m_hWndShow, BM_CLICK, 0, 0);
				continue;
			}
			if (msg.wParam == VK_TAB) {
				HWND hWndFocused = GetFocus();
				BOOL prev = GetAsyncKeyState(VK_SHIFT);
				SetFocus(GetNextDlgTabItem(m_hWndInputBox, hWndFocused, prev));
				// A field of many lines would take the Tab as a character as well.
				if (manylinesbox) continue;
			}
			if (manylinesbox && msg.wParam == VK_RETURN && GetFocus() == m_hWndEdit) {
				SendMessage(m_hWndEdit, EM_REPLACESEL, TRUE, (LPARAM)L"\r\n");
				continue;
			}
			if (manylinesbox && msg.wParam == VK_RETURN && GetFocus() == m_hWndCancel) {
				DestroyWindow(m_hWndInputBox);
				result = _T("\xff");
				continue;
			}
			if (msg.wParam == VK_ESCAPE) {
				DestroyWindow(m_hWndInputBox);
				result = _T("\xff");
			}
			if (msg.wParam == VK_RETURN) {
				int nCount = GetWindowTextLength(m_hWndEdit);
				nCount++;
				result.resize(nCount);
				GetWindowText(m_hWndEdit, &result.front(), nCount);
				result.resize(nCount - 1);
				DestroyWindow(m_hWndInputBox);
			}
		}
		if (!IsDialogMessage(m_hWndInputBox, &msg)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	return result;
}

void ReportError(const char *CallingFunction) {
	DWORD error = GetLastError();
	LPVOID lpMsgBuf;
	DWORD bufLen = FormatMessage(
	                   FORMAT_MESSAGE_ALLOCATE_BUFFER |
	                   FORMAT_MESSAGE_FROM_SYSTEM |
	                   FORMAT_MESSAGE_IGNORE_INSERTS,
	                   NULL,
	                   error,
	                   MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
	                   (LPTSTR)&lpMsgBuf,
	                   0, NULL);
	wprintf(L"%S: Error '%s'\n", CallingFunction, (wchar_t *)lpMsgBuf);
}


std::wstring InputBox(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szDefaultText, HWND hWnd, bool password, bool many_lines) {
	infobox = false;
	passwordbox = password;
	manylinesbox = many_lines && !password;
	if (!InputBoxCreateWindow(szCaption, szPrompt, szDefaultText, hWnd))
		return _T("");
	std::wstring result = InputBoxMessageLoop();
	return result;
}
BOOL InfoBox(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szText, HWND hWnd) {
	choicebuttonlabel.clear();
	infobox = true;
	passwordbox = false;
	manylinesbox = false;
	if (!InputBoxCreateWindow(szCaption, szPrompt, szText, hWnd))
		return FALSE;
	InputBoxMessageLoop();
	return TRUE;
}
// SpaceBlaster's copy: the info box with the game's own button under the text. 2 when that button shut it, 1 when it was shut
// any other way, 0 when it couldn't be made.
int InfoBoxChoice(const std::wstring& szCaption, const std::wstring& szPrompt, const std::wstring& szText, const std::wstring& szButton, HWND hWnd) {
	infobox = true;
	passwordbox = false;
	manylinesbox = false;
	choicebuttonlabel = szButton;
	if (!InputBoxCreateWindow(szCaption, szPrompt, szText, hWnd)) {
		choicebuttonlabel.clear();
		return 0;
	}
	InputBoxMessageLoop();
	choicebuttonlabel.clear();
	return choicepressed ? 2 : 1;
}

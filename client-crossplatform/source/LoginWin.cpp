//*****************************************************************************
// File: LoginWin.cpp
//*****************************************************************************

#include "stdafx.h"
#include "LoginWin.h"
#include "Input.h"
#include "UIMng.h"
#include "ZzzBMD.h"
#include "ZzzInfomation.h"
#include "ZzzObject.h"
#include "ZzzCharacter.h"
#include "ZzzInterface.h"
#include "UIControls.h"
#include "ZzzScene.h"
#include "wsclientinline.h"
#include "DSPlaySound.h"
#include "./Utilities/Log/muConsoleDebug.h"
#include "ProtocolSend.h"
#include "ServerListManager.h"
#include "Widescreen.h"
#include "Platform/RenderBackend.h"
#include "Platform/RenderColorCompat.h"
#if defined(__ANDROID__)
#include "Platform/LegacyAndroidUiCompat.h"
#include "Platform/MobileControls/MobileControlsBridge.h"
#include "Platform/MobileControls/MobilePreGameLayout.h"
#include "Platform/MobileControls/MobilePreGameUi.h"
#include "ZzzOpenglUtil.h"
#endif

namespace
{
#if defined(__ANDROID__)
	void SyncAndroidLoginInputBoxes(CUITextInputBox* id_box, CUITextInputBox* pass_box)
	{
		const platform::mobile::LoginDialogLayout layout = platform::mobile::ComputeLoginDialogLayout(GetWindowsX);
		const int field_w = static_cast<int>(layout.account_input.w) - 24;
		const int field_h = 30;
		const int id_x = static_cast<int>(layout.account_input.x) + 12;
		const int id_y = static_cast<int>(layout.account_input.y) + 4;
		const int pass_x = static_cast<int>(layout.password_input.x) + 12;
		const int pass_y = static_cast<int>(layout.password_input.y) + 4;
		if (id_box != NULL)
		{
			id_box->SetSize(field_w, field_h);
			id_box->SetPosition(id_x, id_y);
		}
		if (pass_box != NULL)
		{
			pass_box->SetSize(field_w, field_h);
			pass_box->SetPosition(pass_x, pass_y);
		}
	}

	bool IsAndroidLoginModalBlocking()
	{
		CUIMng& ui = CUIMng::Instance();
		return ui.m_MsgWin.IsShow() || ui.m_SysMenuWin.IsShow();
	}
#endif

	bool HasCustomLoginTextures()
	{
		static int cached = -1;
		if (cached < 0)
		{
			const char* paths[] = {
				"Data\\Custom\\NewInterface\\login_back.ozj",
				"Data\\Custom\\NewInterface\\login_back.jpg"
			};
			cached = 0;
			for (const char* path : paths)
			{
				FILE* fp = fopen(path, "rb");
				if (fp != NULL)
				{
					fclose(fp);
					cached = 1;
					break;
				}
			}
		}
		return cached == 1;
	}
}

#define	LIW_ACCOUNT		0
#define	LIW_PASSWORD	1

#define LIW_OK			0
#define LIW_CANCEL		1

extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
extern int g_iChatInputType;

CLoginWin::CLoginWin()
{
	m_pIDInputBox = NULL;
	m_pPassInputBox = NULL;
}

CLoginWin::~CLoginWin()
{
	SAFE_DELETE(m_pIDInputBox);
	SAFE_DELETE(m_pPassInputBox);
}

void CLoginWin::Create()
{
	const bool useCustomLogin = HasCustomLoginTextures();
#if defined(__ANDROID__)
	CWin::Create(329, 245, -2);
	m_asprInputBox[LIW_ACCOUNT].Create(156, 23, BITMAP_LOG_IN + 8);
	m_asprInputBox[LIW_PASSWORD].Create(156, 23, BITMAP_LOG_IN + 8);
	for (int i = 0; i < 2; ++i)
	{
		m_aBtn[i].Create(54, 30, BITMAP_BUTTON + i, 3, 2, 1);
	}
#else
	CWin::Create(329, 245, useCustomLogin ? -2 : (BITMAP_LOG_IN + 7));

	m_asprInputBox[LIW_ACCOUNT].Create(156, 23, BITMAP_LOG_IN + 8);
	m_asprInputBox[LIW_PASSWORD].Create(156, 23, BITMAP_LOG_IN + 8);

	for (int i = 0; i < 2; ++i)
	{
		m_aBtn[i].Create(54, 30, BITMAP_BUTTON + i, 3, 2, 1);
		CWin::RegisterButton(&m_aBtn[i]);
	}
#endif

	char Acc[32] = { 0 };
	char Pass[32] = { 0 };
#if defined(__ANDROID__)
	{
		const platform::mobile::MobilePreferences& prefs = platform::mobile::GetMobilePreferences();
		m_bRememberLogin = prefs.remember_login;
		if (prefs.remember_login && !prefs.saved_login_user.empty())
		{
			strncpy(Acc, prefs.saved_login_user.c_str(), sizeof(Acc) - 1);
			strncpy(Pass, prefs.saved_login_pass.c_str(), sizeof(Pass) - 1);
		}
	}
#else
	GetPrivateProfileString("AutoLogin", "User", "", Acc, 32, ".\\config.ini");
	GetPrivateProfileString("AutoLogin", "Password", "", Pass, 32, ".\\config.ini");
	{
		char RememberBuf[8] = { 0 };
		GetPrivateProfileString("AutoLogin", "Remember", "", RememberBuf, sizeof(RememberBuf), ".\\config.ini");
		if (RememberBuf[0] == '1')
		{
			m_bRememberLogin = true;
		}
		else if (RememberBuf[0] == '0')
		{
			m_bRememberLogin = false;
		}
		else
		{
			m_bRememberLogin = (Acc[0] != '\0' && Pass[0] != '\0');
		}
	}
#endif

#if defined(__ANDROID__)
	const int inputW = 192;
	const int inputH = 22;
#else
	const int scaledInputW = (g_fScreenRate_x > 0.0f) ? int(144.0f / g_fScreenRate_x) : 140;
	const int scaledInputH = (g_fScreenRate_y > 0.0f) ? int(16.0f / g_fScreenRate_y) : 14;
	const int inputW = useCustomLogin ? 140 : (scaledInputW > 70 ? scaledInputW : 70);
	const int inputH = useCustomLogin ? 14 : (scaledInputH > 12 ? scaledInputH : 12);
#endif

	SAFE_DELETE(m_pIDInputBox);

	m_pIDInputBox = new CUITextInputBox;
	m_pIDInputBox->Init(g_hWnd, inputW, inputH, MAX_ID_SIZE);
	if (useCustomLogin)
		m_pIDInputBox->SetBackColor(0, 0, 0, 255);
	else
		m_pIDInputBox->SetBackColor(0, 0, 0, 0);
	m_pIDInputBox->SetTextColor(255, 255, 230, 210);
	m_pIDInputBox->SetFont(g_hFixFont);
	m_pIDInputBox->SetState(UISTATE_NORMAL);
	m_pIDInputBox->SetText(Acc);

	SAFE_DELETE(m_pPassInputBox);

	m_pPassInputBox = new CUITextInputBox;
	m_pPassInputBox->Init(g_hWnd, inputW, inputH, MAX_PASSWORD_SIZE, TRUE);
	if (useCustomLogin)
		m_pPassInputBox->SetBackColor(0, 0, 0, 25);
	else
		m_pPassInputBox->SetBackColor(0, 0, 0, 0);
	m_pPassInputBox->SetTextColor(255, 255, 230, 210);
	m_pPassInputBox->SetFont(g_hFixFont);
	m_pPassInputBox->SetState(UISTATE_NORMAL);
	m_pPassInputBox->SetText(Pass);

	m_pIDInputBox->SetTabTarget(m_pPassInputBox);
	m_pPassInputBox->SetTabTarget(m_pIDInputBox);
	
	this->FirstLoad = 1;
}

void CLoginWin::PreRelease()
{
	for (int i = 0; i < 2; ++i)
		m_asprInputBox[i].Release();
}

void CLoginWin::SetPosition(int nXCoord, int nYCoord)
{
	int cx = nXCoord - 61; int cy = 0;

	CWin::SetPosition(nXCoord, nYCoord);

	m_asprInputBox[LIW_ACCOUNT].SetPosition(nXCoord + 109, nYCoord + 106);
	m_asprInputBox[LIW_PASSWORD].SetPosition(nXCoord + 109, nYCoord + 131);

	m_aBtn[LIW_OK].SetPosition(nXCoord + 109, nYCoord + 190);
	m_aBtn[LIW_CANCEL].SetPosition(nXCoord + 211, nYCoord + 190);

	if (g_iChatInputType == 1)
	{
		if (HasCustomLoginTextures())
		{
			m_pIDInputBox->SetPosition(int((m_asprInputBox[LIW_ACCOUNT].GetXPos() + 6) / g_fScreenRate_x), int((m_asprInputBox[LIW_ACCOUNT].GetYPos() + 6) / g_fScreenRate_y));
			m_pPassInputBox->SetPosition(int((m_asprInputBox[LIW_PASSWORD].GetXPos() + 6) / g_fScreenRate_x), int((m_asprInputBox[LIW_PASSWORD].GetYPos() + 24) / g_fScreenRate_y));
		}
		else
		{
			m_pIDInputBox->SetPosition(int((m_asprInputBox[LIW_ACCOUNT].GetXPos() + 6) / g_fScreenRate_x), int((m_asprInputBox[LIW_ACCOUNT].GetYPos() + 5) / g_fScreenRate_y));
			m_pPassInputBox->SetPosition(int((m_asprInputBox[LIW_PASSWORD].GetXPos() + 6) / g_fScreenRate_x), int((m_asprInputBox[LIW_PASSWORD].GetYPos() + 5) / g_fScreenRate_y));
		}
	}

	cx = (int)(WindowWidth / g_fScreenRate_x) / 2 - 95;

	cy = (int)(WindowHeight / g_fScreenRate_y) / 2 - 125;
}

void CLoginWin::Show(bool bShow)
{
	CWin::Show(bShow);

	for (int i = 0; i < 2; ++i)
	{
		m_asprInputBox[i].Show(bShow);
		m_aBtn[i].Show(bShow);
	}

#if defined(__ANDROID__)
	if (bShow)
	{
		this->FirstLoad = 1;
		if (m_pIDInputBox != NULL)
			m_pIDInputBox->SetState(UISTATE_NORMAL);
		if (m_pPassInputBox != NULL)
			m_pPassInputBox->SetState(UISTATE_NORMAL);
		SyncAndroidLoginInputBoxes(m_pIDInputBox, m_pPassInputBox);
	}
	else
	{
		platform::BlurAndroidTextInputBox();
		if (m_pIDInputBox != NULL)
			m_pIDInputBox->SetState(UISTATE_HIDE);
		if (m_pPassInputBox != NULL)
			m_pPassInputBox->SetState(UISTATE_HIDE);
	}
	return;
#endif

	if (!HasCustomLoginTextures())
	{
		if (bShow)
		{
			this->FirstLoad = 1;
			if (m_pIDInputBox != NULL)
				m_pIDInputBox->SetState(UISTATE_NORMAL);
			if (m_pPassInputBox != NULL)
				m_pPassInputBox->SetState(UISTATE_NORMAL);
		}
		else
		{
			if (m_pIDInputBox != NULL)
				m_pIDInputBox->SetState(UISTATE_HIDE);
			if (m_pPassInputBox != NULL)
				m_pPassInputBox->SetState(UISTATE_HIDE);
		}
	}
}

bool CLoginWin::CursorInWin(int nArea)
{
	if (!CWin::m_bShow)
		return false;

	switch (nArea)
	{
	case WA_MOVE:
		return false;
	}

#if defined(__ANDROID__)
	const platform::mobile::LoginDialogLayout layout = platform::mobile::ComputeLoginDialogLayout(GetWindowsX);
	if (layout.card.Contains(static_cast<float>(MouseX), static_cast<float>(MouseY)))
		return true;
#endif

	return CWin::CursorInWin(nArea);
}

void CLoginWin::UpdateWhileActive(double dDeltaTick)
{
	CInput& rInput = CInput::Instance();

	if (m_aBtn[LIW_OK].IsClick())
	{
		RequestLogin();
	}
	else if (m_aBtn[LIW_CANCEL].IsClick())
	{
		CancelLogin();
		CUIMng::Instance().SetSysMenuWinShow(false);
	}
	else if (CInput::Instance().IsKeyDown(VK_RETURN))
	{
		::PlayBuffer(SOUND_CLICK01);
#if defined(__ANDROID__)
		platform::BlurAndroidTextInputBox();
#endif
		RequestLogin();
	}
	else if (CInput::Instance().IsKeyDown(VK_ESCAPE))
	{
		::PlayBuffer(SOUND_CLICK01);
#if defined(__ANDROID__)
		platform::BlurAndroidTextInputBox();
#endif
		CancelLogin();
		CUIMng::Instance().SetSysMenuWinShow(false);
	}
}

void CLoginWin::UpdateWhileShow(double dDeltaTick)
{
#if defined(__ANDROID__)
	SyncAndroidLoginInputBoxes(m_pIDInputBox, m_pPassInputBox);

	if (!IsAndroidLoginModalBlocking() && MouseLButtonPush)
	{
		const platform::mobile::LoginDialogLayout layout = platform::mobile::ComputeLoginDialogLayout(GetWindowsX);
		const float mx = static_cast<float>(MouseX);
		const float my = static_cast<float>(MouseY);

		if (layout.account_input.Contains(mx, my))
		{
			MouseLButtonPush = false;
			if (m_pIDInputBox != NULL)
				m_pIDInputBox->GiveFocus(TRUE);
			return;
		}
		if (layout.password_input.Contains(mx, my))
		{
			MouseLButtonPush = false;
			if (m_pPassInputBox != NULL)
				m_pPassInputBox->GiveFocus(TRUE);
			return;
		}
		if (layout.remember_toggle.Contains(mx, my))
		{
			MouseLButtonPush = false;
			::PlayBuffer(SOUND_CLICK01);
			m_bRememberLogin = !m_bRememberLogin;
			if (!m_bRememberLogin)
			{
				platform::mobile::MobilePreferences prefs = platform::mobile::GetMobilePreferences();
				prefs.remember_login = false;
				prefs.saved_login_user.clear();
				prefs.saved_login_pass.clear();
				platform::mobile::ApplyAndSaveMobilePreferences(prefs);
			}
			return;
		}
		if (layout.connect_btn.Contains(mx, my))
		{
			MouseLButtonPush = false;
			platform::BlurAndroidTextInputBox();
			::PlayBuffer(SOUND_CLICK01);
			RequestLogin();
			return;
		}
		if (layout.cancel_btn.Contains(mx, my))
		{
			MouseLButtonPush = false;
			platform::BlurAndroidTextInputBox();
			::PlayBuffer(SOUND_CLICK01);
			CancelLogin();
			return;
		}
	}
#endif
	m_pIDInputBox->DoAction();
	m_pPassInputBox->DoAction();
}

void CLoginWin::RenderControls()
{
	if (this->FirstLoad == 1)
	{
		if (strlen(m_ID) > 0)
			CUIMng::Instance().m_LoginWin.GetPassInputBox()->GiveFocus();
		else
			CUIMng::Instance().m_LoginWin.GetIDInputBox()->GiveFocus();
		this->FirstLoad = 0;
	}

#if defined(__ANDROID__)
	const platform::mobile::LoginDialogLayout layout = platform::mobile::ComputeLoginDialogLayout(GetWindowsX);
	SyncAndroidLoginInputBoxes(m_pIDInputBox, m_pPassInputBox);

	unicode::t_char szAndroidServerName[MAX_TEXT_LENGTH] = { 0, };
	const int serverIdx = g_ServerListManager->GetSelectServerIndex();
	if (serverIdx > 0)
		sprintf(szAndroidServerName, "%s-%d", g_ServerListManager->GetSelectServerName(), serverIdx);
	else
		sprintf(szAndroidServerName, "%s", g_ServerListManager->GetSelectServerName());

	platform::mobile::DrawObsidianCard(layout.card, "MU ALL SEASONS", szAndroidServerName);

	const bool idFocused = (m_pIDInputBox != NULL && m_pIDInputBox->HaveFocus());
	const bool passFocused = (m_pPassInputBox != NULL && m_pPassInputBox->HaveFocus());

	char idBuf[MAX_ID_SIZE + 1] = { 0 };
	char passBuf[MAX_PASSWORD_SIZE + 1] = { 0 };
	if (m_pIDInputBox != NULL)
		m_pIDInputBox->GetText(idBuf, sizeof(idBuf));
	if (m_pPassInputBox != NULL)
		m_pPassInputBox->GetText(passBuf, sizeof(passBuf));

	platform::mobile::DrawInputField(
		layout.account_input,
		GlobalText[450],
		layout.account_label,
		"Enter username",
		idFocused,
		idBuf[0] == '\0');
	platform::mobile::DrawInputField(
		layout.password_input,
		GlobalText[451],
		layout.password_label,
		"Enter password",
		passFocused,
		passBuf[0] == '\0');

	{
		const platform::mobile::UiRect& rt = layout.remember_toggle;
		platform::mobile::DrawGoldButton(
			rt,
			m_bRememberLogin ? "[X] Lembrar login e senha" : "[ ] Lembrar login e senha",
			m_bRememberLogin ? platform::mobile::PreGameBtnStyle::PrimaryGold : platform::mobile::PreGameBtnStyle::SecondaryObsidian,
			false,
			true,
			rt.Contains(static_cast<float>(MouseX), static_cast<float>(MouseY)));
	}

	const float mx = static_cast<float>(MouseX);
	const float my = static_cast<float>(MouseY);
	const bool okPressed = MouseLButton && layout.connect_btn.Contains(mx, my);
	const bool cancelPressed = MouseLButton && layout.cancel_btn.Contains(mx, my);

	platform::mobile::DrawGoldButton(
		layout.connect_btn,
		GlobalText[452],
		platform::mobile::PreGameBtnStyle::PrimaryGold,
		okPressed,
		true,
		layout.connect_btn.Contains(mx, my));
	platform::mobile::DrawGoldButton(
		layout.cancel_btn,
		GlobalText[453],
		platform::mobile::PreGameBtnStyle::SecondaryObsidian,
		cancelPressed,
		true,
		layout.cancel_btn.Contains(mx, my));

	if (m_pIDInputBox != NULL)
		m_pIDInputBox->Render();
	if (m_pPassInputBox != NULL)
		m_pPassInputBox->Render();
	DisableAlphaBlend();
	return;
#endif

	::EnableAlphaTest();
	platform::GetRenderBackend().SetCurrentColor(1.0f, 1.0f, 1.0f, 1.0f);

	const bool useCustomLogin = HasCustomLoginTextures();
	if (!useCustomLogin)
	{
		m_asprInputBox[LIW_ACCOUNT].Render();
		m_asprInputBox[LIW_PASSWORD].Render();

		CWin::RenderButtons();

		unicode::t_char szServerName[MAX_TEXT_LENGTH] = { 0, };
		const int serverIdx = g_ServerListManager->GetSelectServerIndex();
		if (serverIdx > 0)
			sprintf(szServerName, "%s-%d", g_ServerListManager->GetSelectServerName(), serverIdx);
		else
			sprintf(szServerName, "%s", g_ServerListManager->GetSelectServerName());

		g_pRenderText->SetFont(g_hFixFont);
		g_pRenderText->SetBgColor(0);
		g_pRenderText->SetTextColor(ARGB(255, 255, 220, 140));
		g_pRenderText->RenderText(int(CWin::GetXPos() / g_fScreenRate_x), int((CWin::GetYPos() + 72) / g_fScreenRate_y), szServerName, int(CWin::GetWidth() / g_fScreenRate_x), 0, RT3_SORT_CENTER);

		g_pRenderText->SetTextColor(CLRDW_WHITE);
		g_pRenderText->RenderText(int((CWin::GetXPos() + 26) / g_fScreenRate_x), int((CWin::GetYPos() + 111) / g_fScreenRate_y), GlobalText[450], int(76 / g_fScreenRate_x), 0, RT3_SORT_RIGHT);
		g_pRenderText->RenderText(int((CWin::GetXPos() + 26) / g_fScreenRate_x), int((CWin::GetYPos() + 136) / g_fScreenRate_y), GlobalText[451], int(76 / g_fScreenRate_x), 0, RT3_SORT_RIGHT);

		{
			const float remX = float(CWin::GetXPos() + 109) / g_fScreenRate_x;
			const float remY = float(CWin::GetYPos() + 162) / g_fScreenRate_y;
			const float remW = 156.0f / g_fScreenRate_x;
			const float remH = 18.0f;
			if (CheckMouseIn(int(remX), int(remY), int(remW), int(remH)) && MouseLButtonPush)
			{
				MouseLButtonPush = false;
				::PlayBuffer(SOUND_CLICK01);
				m_bRememberLogin = !m_bRememberLogin;
				if (!m_bRememberLogin)
				{
#if !defined(__ANDROID__)
					WritePrivateProfileString("AutoLogin", "Remember", "0", ".\\config.ini");
					WritePrivateProfileString("AutoLogin", "User", "", ".\\config.ini");
					WritePrivateProfileString("AutoLogin", "Password", "", ".\\config.ini");
#endif
				}
			}
			g_pRenderText->SetTextColor(m_bRememberLogin ? ARGB(255, 255, 224, 128) : ARGB(255, 200, 200, 210));
			g_pRenderText->RenderText(int(remX), int(remY + 2), m_bRememberLogin ? "[X] Lembrar login" : "[ ] Lembrar login");
		}

		m_pIDInputBox->Render();
		m_pPassInputBox->Render();
		return;
	}

	RenderBitmap(BITMAP_LOG_IN+7, (GetWindowsX / 2) - 100, int(CWin::GetYPos() / g_fScreenRate_y) + 30, 200, 137, 0, 0, 0.6492025, 0.894812, 1, 1, 0.0);

	GWidescreen.RenderImageF(931316, (GetWindowsX / 2) - 40, int((CWin::GetYPos() + 101) / g_fScreenRate_y), 114.f, 21.f, 0.0, 0.0, 256.f, 46.5f);

	GWidescreen.RenderImageF(931316, (GetWindowsX / 2) - 40, int((CWin::GetYPos() + 142) / g_fScreenRate_y), 114.f, 21.f, 0.0, 0.0, 256.f, 46.5f);

	int buttonPosY = int((CWin::GetYPos() + 186) / g_fScreenRate_y);

	if (CheckMouseIn((GetWindowsX / 2) - 70, buttonPosY, 60, 18))
	{
		if (MouseLButtonPush)
		{
			MouseLButtonPush = false;

			MouseUpdateTime = 0;

			MouseUpdateTimeMax = 6;

			RequestLogin();
		}
		::RenderBitmap(BITMAP_LOG_IN + 8, (GetWindowsX / 2) - 70, buttonPosY, 60, 18, 0.002, 0.213, 0.95, 0.20, 1, 1, 1.0);
	}
	else 
	{
		::RenderBitmap(BITMAP_LOG_IN + 8, (GetWindowsX / 2) - 70, buttonPosY, 60, 18, 0.002, 0.002, 0.95, 0.20, 1, 1, 1.0);
	}

	if (CheckMouseIn((GetWindowsX / 2) + 12, buttonPosY, 60, 18))
	{
		if (MouseLButtonPush)
		{
			MouseLButtonPush = false;

			MouseUpdateTime = 0;

			MouseUpdateTimeMax = 6;

			CancelLogin();
		}
		::RenderBitmap(BITMAP_LOG_IN + 8, (GetWindowsX / 2) + 12, buttonPosY, 60, 18, 0.002, 0.213, 0.95, 0.20, 1, 1, 1.0);
	}
	else {
		::RenderBitmap(BITMAP_LOG_IN + 8, (GetWindowsX / 2) + 12, buttonPosY, 60, 18, 0.002, 0.002, 0.95, 0.20, 1, 1, 1.0);
	}

	g_pRenderText->SetFont(g_hFixFont);
	g_pRenderText->SetBgColor(0);
	g_pRenderText->SetTextColor(237, 214, 161, 255);
	g_pRenderText->RenderText((GetWindowsX / 2) - 70, buttonPosY + ((18 / 2) - 5), GlobalText[452], 60, 0, 3);
	g_pRenderText->RenderText((GetWindowsX / 2) + 12, buttonPosY + ((18 / 2) - 5), GlobalText[453], 60, 0, 3);

	m_pIDInputBox->Render();
	m_pPassInputBox->Render();

	g_pRenderText->SetFont(g_hFixFont);
	g_pRenderText->SetBgColor(0);
	g_pRenderText->SetTextColor(CLRDW_WHITE);
	g_pRenderText->RenderText(int((CWin::GetXPos() + 45) / g_fScreenRate_x), int((CWin::GetYPos() + 110) / g_fScreenRate_y), GlobalText[450]);
	g_pRenderText->RenderText(int((CWin::GetXPos() + 45) / g_fScreenRate_x), int((CWin::GetYPos() + 149) / g_fScreenRate_y), GlobalText[451]);

	unicode::t_char szServerName[MAX_TEXT_LENGTH];

	const char* apszGlobalText[4] = { GlobalText[461], GlobalText[460], GlobalText[3130], GlobalText[3131] };
	sprintf(szServerName, "%s", g_ServerListManager->GetSelectServerName());

	g_pRenderText->RenderText((GetWindowsX / 2) - 100, int((CWin::GetYPos() + 60) / g_fScreenRate_y), szServerName, 200, 0, 3);
	g_pRenderText->SetTextColor(CLRDW_WHITE);
}

void CLoginWin::RequestLogin()
{
	if (CurrentProtocolState == REQUEST_JOIN_SERVER)
		return;

	CUIMng::Instance().HideWin(this);

	char szID[MAX_ID_SIZE+1] = { 0, };
	char szPass[MAX_PASSWORD_SIZE+1] = {0, };
	m_pIDInputBox->GetText(szID, MAX_ID_SIZE+1);
	m_pPassInputBox->GetText(szPass, MAX_PASSWORD_SIZE+1);

	if (unicode::_strlen(szID) <= 0)
		CUIMng::Instance().PopUpMsgWin(MESSAGE_INPUT_ID);
	else if (unicode::_strlen(szPass) <= 0)
		CUIMng::Instance().PopUpMsgWin(MESSAGE_INPUT_PASSWORD);
	else
	{
		if (CurrentProtocolState == RECEIVE_JOIN_SERVER_SUCCESS)
		{
#if defined(__ANDROID__)
			{
				platform::mobile::MobilePreferences prefs = platform::mobile::GetMobilePreferences();
				prefs.remember_login = m_bRememberLogin;
				if (m_bRememberLogin)
				{
					prefs.saved_login_user = szID;
					prefs.saved_login_pass = szPass;
				}
				else
				{
					prefs.saved_login_user.clear();
					prefs.saved_login_pass.clear();
				}
				platform::mobile::ApplyAndSaveMobilePreferences(prefs);
			}
#else
			if (m_bRememberLogin)
			{
				WritePrivateProfileString("AutoLogin", "Remember", "1", ".\\config.ini");
				WritePrivateProfileString("AutoLogin", "User", szID, ".\\config.ini");
				WritePrivateProfileString("AutoLogin", "Password", szPass, ".\\config.ini");
			}
			else
			{
				WritePrivateProfileString("AutoLogin", "Remember", "0", ".\\config.ini");
				WritePrivateProfileString("AutoLogin", "User", "", ".\\config.ini");
				WritePrivateProfileString("AutoLogin", "Password", "", ".\\config.ini");
			}
#endif
			g_ConsoleDebug->Write( MCD_NORMAL, "Login with the following account: %s", szID);

			g_ErrorReport.Write("> Login Request.\r\n");
			g_ErrorReport.Write("> Try to Login \"%s\"\r\n", szID);
			SendRequestLogIn(szID, szPass);
		}
	}
}

void CLoginWin::CancelLogin()
{
	ConnectConnectionServer();
	CUIMng::Instance().HideWin(this);
}

void CLoginWin::ConnectConnectionServer()
{
	LogIn = 0;
	CurrentProtocolState = REQUEST_JOIN_SERVER;
    CreateSocket(szServerIpAddress, g_ServerPort);
}

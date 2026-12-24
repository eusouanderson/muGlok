//*****************************************************************************
// File: CharSelMainWin.cpp
//*****************************************************************************

#include "stdafx.h"
#include "CharSelMainWin.h"
#include "Input.h"
#include "UIMng.h"
#include "ZzzBMD.h"
#include "ZzzInfomation.h"
#include "ZzzObject.h"
#include "ZzzCharacter.h"
#include "ZzzInterface.h"
#include "UIGuildInfo.h"
#include "ZzzOpenData.h"
#include "ZzzOpenglUtil.h"
#include "ServerListManager.h"
#include "CharacterList.h"
#include "Platform/RenderBackend.h"
#if defined(__ANDROID__)
#include "DSPlaySound.h"
#include "Platform/MobileControls/MobilePreGameLayout.h"
#include "Platform/MobileControls/MobilePreGameUi.h"
#endif

extern float g_fScreenRate_x;
extern float g_fScreenRate_y;

namespace
{
	int ResolveCharacterSceneMaxCharacters()
	{
		return gCharacterList.MaxCharacters;
	}
}

CCharSelMainWin::CCharSelMainWin()
{

}

CCharSelMainWin::~CCharSelMainWin()
{

}

void CCharSelMainWin::Create()
{
	m_asprBack[CSMW_SPR_DECO].Create(189, 103, BITMAP_LOG_IN+2);
	m_asprBack[CSMW_SPR_INFO].Create(
	CInput::Instance().GetScreenWidth() - 266, 21);
	m_asprBack[CSMW_SPR_INFO].SetColor(0, 0, 0);
	m_asprBack[CSMW_SPR_INFO].SetAlpha(143);


	m_aBtn[CSMW_BTN_CREATE].Create(54, 30, BITMAP_LOG_IN+3, 4, 2, 1, 3);
	m_aBtn[CSMW_BTN_MENU].Create(54, 30, BITMAP_LOG_IN+4, 3, 2, 1);
	m_aBtn[CSMW_BTN_CONNECT].Create(54, 30, BITMAP_LOG_IN+5, 4, 2, 1, 3);
	m_aBtn[CSMW_BTN_DELETE].Create(54, 30, BITMAP_LOG_IN+6, 4, 2, 1, 3);

	CWin::Create(
		m_aBtn[0].GetWidth() * CSMW_BTN_MAX + m_asprBack[CSMW_SPR_INFO].GetWidth() + 6,
		m_aBtn[0].GetHeight(), -2);

	for (int i = 0; i < CSMW_BTN_MAX; ++i)
		CWin::RegisterButton(&m_aBtn[i]);

	m_bAccountBlockItem = false;

	if (CharactersClient != NULL)
	{
		for (int i = 0; i < ResolveCharacterSceneMaxCharacters(); ++i)
		{
			if (CharactersClient[i].Object.Live)
			{
				if (CharactersClient[i].CtlCode & CTLCODE_10ACCOUNT_BLOCKITEM)
				{
					m_bAccountBlockItem = true;
					break;
				}
			}
		}
	}
}

void CCharSelMainWin::PreRelease()
{
	for (int i = 0; i < CSMW_SPR_MAX; ++i)
		m_asprBack[i].Release();
}

void CCharSelMainWin::SetPosition(int nXCoord, int nYCoord)
{
	CWin::SetPosition(nXCoord, nYCoord);

	int nBtnWidth = m_aBtn[0].GetWidth();

	m_aBtn[CSMW_BTN_CREATE].SetPosition(nXCoord, nYCoord);
	m_aBtn[CSMW_BTN_MENU].SetPosition(nXCoord + nBtnWidth + 1, nYCoord);
	m_asprBack[CSMW_SPR_INFO].SetPosition(m_aBtn[CSMW_BTN_MENU].GetXPos() + nBtnWidth + 2, nYCoord + 5);

	int nWinRPosX = nXCoord + CWin::GetWidth();
	m_asprBack[CSMW_SPR_DECO].SetPosition(nWinRPosX - (m_asprBack[CSMW_SPR_DECO].GetWidth() - 22), nYCoord - 59);
	m_aBtn[CSMW_BTN_DELETE].SetPosition(nWinRPosX - nBtnWidth, nYCoord);
	m_aBtn[CSMW_BTN_CONNECT].SetPosition(nWinRPosX - (nBtnWidth * 2 + 1), nYCoord);
}

void CCharSelMainWin::Show(bool bShow)
{
	CWin::Show(bShow);

	int i;
	for (i = 0; i < CSMW_SPR_MAX; ++i)
		m_asprBack[i].Show(bShow);
	for (i = 0; i < CSMW_BTN_MAX; ++i)
		m_aBtn[i].Show(bShow);
}

bool CCharSelMainWin::CursorInWin(int nArea)
{
	if (!CWin::m_bShow)
		return false;

	switch (nArea)
	{
	case WA_MOVE:
		return false;
	}

#if defined(__ANDROID__)
	const platform::mobile::CharSelBarLayout layout = platform::mobile::ComputeCharSelBarLayout(GetWindowsX);
	const float mx = static_cast<float>(MouseX);
	const float my = static_cast<float>(MouseY);
	if (layout.create_btn.Contains(mx, my) || layout.menu_btn.Contains(mx, my) ||
		layout.connect_btn.Contains(mx, my) || layout.delete_btn.Contains(mx, my))
		return true;
#endif

	return CWin::CursorInWin(nArea);
}

void CCharSelMainWin::UpdateDisplay()
{
	m_aBtn[CSMW_BTN_CREATE].SetEnable(false);
	int i=0;

	if (CharactersClient == NULL)
	{
		m_aBtn[CSMW_BTN_CREATE].SetEnable(true);
		m_aBtn[CSMW_BTN_CONNECT].SetEnable(false);
		m_aBtn[CSMW_BTN_DELETE].SetEnable(false);
		return;
	}

	for (i = 0; i < ResolveCharacterSceneMaxCharacters(); ++i)
	{
		if (!CharactersClient[i].Object.Live)
		{
			m_aBtn[CSMW_BTN_CREATE].SetEnable(true);
			break;
		}
	}

	if (SelectedHero > -1)
	{
		m_aBtn[CSMW_BTN_CONNECT].SetEnable(true);
		m_aBtn[CSMW_BTN_DELETE].SetEnable(true);
	}
	else
	{
		m_aBtn[CSMW_BTN_CONNECT].SetEnable(false);
		m_aBtn[CSMW_BTN_DELETE].SetEnable(false);
	}


	bool bNobodyCharacter = true;

	for (int i = 0; i < ResolveCharacterSceneMaxCharacters(); ++i)
	{
		if (CharactersClient[i].Object.Live == true)
		{
			bNobodyCharacter = false;
			break;
		}
	}
	
	if (bNobodyCharacter == true)
	{
		CUIMng& rUIMng = CUIMng::Instance();
		rUIMng.ShowWin(&rUIMng.m_CharMakeWin);
	}
}

#if defined(__ANDROID__)
void CCharSelMainWin::UpdateWhileShow(double dDeltaTick)
{
	(void)dDeltaTick;
	CUIMng& ui = CUIMng::Instance();
	if (ui.m_MsgWin.IsShow() || ui.m_SysMenuWin.IsShow() || ui.m_CharMakeWin.IsShow())
	{
		return;
	}
	if (MouseLButtonPush)
	{
		const platform::mobile::CharSelBarLayout layout = platform::mobile::ComputeCharSelBarLayout(GetWindowsX);
		const float mx = static_cast<float>(MouseX);
		const float my = static_cast<float>(MouseY);
		if (m_aBtn[CSMW_BTN_CONNECT].IsEnable() && layout.connect_btn.Contains(mx, my))
		{
			MouseLButtonPush = false;
			::PlayBuffer(SOUND_CLICK01);
			::StartGame();
			return;
		}
		if (layout.menu_btn.Contains(mx, my))
		{
			MouseLButtonPush = false;
			::PlayBuffer(SOUND_CLICK01);
			ui.ShowWin(&ui.m_SysMenuWin);
			ui.SetSysMenuWinShow(true);
			return;
		}
		if (m_aBtn[CSMW_BTN_CREATE].IsEnable() && layout.create_btn.Contains(mx, my))
		{
			MouseLButtonPush = false;
			::PlayBuffer(SOUND_CLICK01);
			ui.ShowWin(&ui.m_CharMakeWin);
			return;
		}
		if (m_aBtn[CSMW_BTN_DELETE].IsEnable() && layout.delete_btn.Contains(mx, my))
		{
			MouseLButtonPush = false;
			::PlayBuffer(SOUND_CLICK01);
			DeleteCharacter();
			return;
		}
	}
}
#endif

void CCharSelMainWin::UpdateWhileActive(double dDeltaTick)
{
#if defined(__ANDROID__)
	(void)dDeltaTick;
	return;
#endif

	if (m_aBtn[CSMW_BTN_CONNECT].IsClick())
		::StartGame();
	else if (m_aBtn[CSMW_BTN_MENU].IsClick())
	{
		CUIMng& rUIMng = CUIMng::Instance();
		rUIMng.ShowWin(&rUIMng.m_SysMenuWin);
		rUIMng.SetSysMenuWinShow(true);
	}
	else if (m_aBtn[CSMW_BTN_CREATE].IsClick())
	{
		CUIMng& rUIMng = CUIMng::Instance();
		rUIMng.ShowWin(&rUIMng.m_CharMakeWin);
	}
	else if (m_aBtn[CSMW_BTN_DELETE].IsClick())
		DeleteCharacter();
}

void CCharSelMainWin::RenderControls()
{
#if defined(__ANDROID__)
	const platform::mobile::CharSelBarLayout layout = platform::mobile::ComputeCharSelBarLayout(GetWindowsX);
	const float mx = static_cast<float>(MouseX);
	const float my = static_cast<float>(MouseY);

	if (layout.info_badge.w > 80.0f)
	{
		platform::mobile::DrawObsidianPanel(layout.info_badge, false);
		char server_label[128] = { 0 };
		const int idx = g_ServerListManager->GetSelectServerIndex();
		if (idx > 0)
			sprintf(server_label, "%s-%d", g_ServerListManager->GetSelectServerName(), idx);
		else
			sprintf(server_label, "%s", g_ServerListManager->GetSelectServerName());
		g_pRenderText->SetFont(platform::mobile::GetAndroidUiSmallFont());
		g_pRenderText->SetBgColor(0);
		g_pRenderText->SetTextColor(_ARGB(255, 255, 224, 146));
		const float fh = platform::mobile::GetAndroidFontVirtualHeight(platform::mobile::GetAndroidUiSmallFont());
		g_pRenderText->RenderText(
			static_cast<int>(layout.info_badge.x + 8.0f),
			static_cast<int>(layout.info_badge.y + (layout.info_badge.h - fh) * 0.5f),
			server_label,
			static_cast<int>(layout.info_badge.w - 16.0f),
			0,
			RT3_SORT_CENTER);
	}

	platform::mobile::DrawGoldButton(
		layout.create_btn, "Create",
		platform::mobile::PreGameBtnStyle::SecondaryObsidian,
		MouseLButton && layout.create_btn.Contains(mx, my),
		m_aBtn[CSMW_BTN_CREATE].IsEnable(),
		layout.create_btn.Contains(mx, my));
	platform::mobile::DrawGoldButton(
		layout.menu_btn, "Menu",
		platform::mobile::PreGameBtnStyle::SecondaryObsidian,
		MouseLButton && layout.menu_btn.Contains(mx, my),
		true,
		layout.menu_btn.Contains(mx, my));
	platform::mobile::DrawGoldButton(
		layout.connect_btn, "Connect",
		platform::mobile::PreGameBtnStyle::PrimaryGold,
		MouseLButton && layout.connect_btn.Contains(mx, my),
		m_aBtn[CSMW_BTN_CONNECT].IsEnable(),
		layout.connect_btn.Contains(mx, my));
	platform::mobile::DrawGoldButton(
		layout.delete_btn, "Delete",
		platform::mobile::PreGameBtnStyle::DangerCrimson,
		MouseLButton && layout.delete_btn.Contains(mx, my),
		m_aBtn[CSMW_BTN_DELETE].IsEnable(),
		layout.delete_btn.Contains(mx, my));

	if (m_bAccountBlockItem)
	{
		g_pRenderText->SetFont(platform::mobile::GetAndroidUiSmallFont());
		g_pRenderText->SetTextColor(0, 0, 0, 255);
		g_pRenderText->SetBgColor(255, 255, 0, 160);
		const int cx = static_cast<int>(GetWindowsX * 0.5f);
		g_pRenderText->RenderText(cx, 330, GlobalText[436], 0, 0, RT3_WRITE_CENTER);
		g_pRenderText->RenderText(cx, 348, GlobalText[437], 0, 0, RT3_WRITE_CENTER);
	}
	DisableAlphaBlend();
	return;
#endif

	for (int i = 0; i < CSMW_SPR_MAX; ++i)
		m_asprBack[i].Render();

	::EnableAlphaTest();
	platform::GetRenderBackend().SetCurrentColor(1.0f, 1.0f, 1.0f, 1.0f);
	
	g_pRenderText->SetFont(g_hFixFont);
	g_pRenderText->SetTextColor(CLRDW_WHITE);
	g_pRenderText->SetBgColor(0);

	if (m_bAccountBlockItem)
	{
		g_pRenderText->SetTextColor(0, 0, 0, 255);
		g_pRenderText->SetBgColor(255, 255, 0, 128);
		g_pRenderText->RenderText(320, 330, GlobalText[436], 0, 0, RT3_WRITE_CENTER);
		g_pRenderText->RenderText(320, 348, GlobalText[437], 0, 0, RT3_WRITE_CENTER);
	}
	CWin::RenderButtons();
}

void CCharSelMainWin::DeleteCharacter()
{
    if (CharactersClient[SelectedHero].GuildStatus != G_NONE)
		CUIMng::Instance().PopUpMsgWin(MESSAGE_DELETE_CHARACTER_GUILDWARNING);
	else if (CharactersClient[SelectedHero].CtlCode	& (CTLCODE_02BLOCKITEM | CTLCODE_10ACCOUNT_BLOCKITEM))
		CUIMng::Instance().PopUpMsgWin(MESSAGE_DELETE_CHARACTER_ID_BLOCK);
	else
		CUIMng::Instance().PopUpMsgWin(MESSAGE_DELETE_CHARACTER_CONFIRM);
}

const CButton* CCharSelMainWin::GetButton(int nIndex) const
{
	if (nIndex < 0 || nIndex >= CSMW_BTN_MAX)
	{
		return NULL;
	}

	return &m_aBtn[nIndex];
}

const CSprite* CCharSelMainWin::GetBackSprite(int nIndex) const
{
	if (nIndex < 0 || nIndex >= CSMW_SPR_MAX)
	{
		return NULL;
	}

	return &m_asprBack[nIndex];
}

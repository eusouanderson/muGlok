//*****************************************************************************
// File: CharMakeWin.cpp
//*****************************************************************************

#include "stdafx.h"
#include "CharMakeWin.h"
#include "Input.h"
#include "UIMng.h"
#include "ZzzBMD.h"
#include "ZzzObject.h"
#include "ZzzCharacter.h"
#include "ZzzInterface.h"
#include "ZzzOpenglUtil.h"
#include "DSPlaySound.h"
#include "ZzzAI.h"
#include "ZzzScene.h"
#include "UIControls.h"
#include "wsclientinline.h"
#include "Local.h"
#include "CharacterManager.h"
#if defined(__ANDROID__)
#include "Platform/LegacyAndroidUiCompat.h"
#include "Platform/MobileControls/MobilePreGameLayout.h"
#include "Platform/MobileControls/MobilePreGameUi.h"
#endif

#define	CMW_OK		0
#define	CMW_CANCEL	1

extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
extern int g_iChatInputType;
#if defined(__ANDROID__) && !defined(MU_ANDROID_HAS_ZZZSCENE_RUNTIME)
CUITextInputBox* g_pSingleTextInputBox = NULL;
CHARACTER_ENABLE g_CharCardEnable = {};
int InputTextWidth = 73;
bool InputEnable = true;
int InputNumber = 1;
int InputTextMax[12] = { MAX_ID_SIZE, MAX_ID_SIZE, MAX_ID_SIZE, 30, 30, 10, 14, 20, 40 };
char InputText[12][256] = {};

void ClearInput(BOOL bClearWhisperTarget)
{
	(void)bClearWhisperTarget;
	memset(InputText, 0, sizeof(InputText));
}

void RenderInputText(int x, int y, int Index, int Hide)
{
	(void)Hide;
	if (Index < 0 || Index >= 12 || InputText[Index][0] == '\0')
	{
		return;
	}

	g_pRenderText->RenderText(x, y, InputText[Index]);
}
#else
extern CUITextInputBox* g_pSingleTextInputBox;
#endif

void MoveCharacterCamera(vec3_t Origin,vec3_t Position,vec3_t Angle);

CCharMakeWin::CCharMakeWin()
{
}

CCharMakeWin::~CCharMakeWin()
{
}

void CCharMakeWin::Create()
{
	CInput rInput = CInput::Instance();
	CWin::Create(rInput.GetScreenWidth(), rInput.GetScreenHeight());


	m_winBack.Create(454, 406, -2);


	m_asprBack[CMW_SPR_INPUT].Create(346, 38, BITMAP_LOG_IN);

	m_asprBack[CMW_SPR_STAT].Create(108, 80);

	m_asprBack[CMW_SPR_DESC].Create(454, 51);

	int i;
	for (i = CMW_SPR_STAT; i < CMW_SPR_MAX; ++i)
	{
		m_asprBack[i].SetAlpha(143);
		m_asprBack[i].SetColor(0, 0, 0);
	}

	DWORD adwJobBtnClr[8] =
	{
		CLRDW_BR_GRAY, CLRDW_BR_GRAY, CLRDW_WHITE, CLRDW_GRAY,
		CLRDW_BR_GRAY, CLRDW_BR_GRAY, CLRDW_WHITE, CLRDW_GRAY
	};

	int nText;
	const int _btn_classname[16] = {
		20, 21, 22, 23, 24, 1687, 3150,
		0, 0, 0, 0, 0, 0, 0, 0, 0
	};
	const char* kExtendedClassNames[16] = {
		NULL, NULL, NULL, NULL, NULL, NULL, NULL,
		"Grow Lancer",
		"Rune Wizard",
		"Slayer",
		"Gun Crusher",
		"White Wizard",
		"Mage",
		"Illusion Knight",
		"Alchemist",
		"Crusader"
	};
	for (i = 0; i < MUGLOK_ACTIVE_CLASS_COUNT; ++i)
	{
		m_abtnJob[i].Create(108, 26, BITMAP_LOG_IN+1, 4, 2, 1, 0, 3, 3, 3, 0);
		if (i < 7 && _btn_classname[i] > 0)
		{
			nText = _btn_classname[i];
			m_abtnJob[i].SetText(GlobalText[nText], adwJobBtnClr);
		}
		else if (kExtendedClassNames[i] != NULL)
		{
			m_abtnJob[i].SetText(kExtendedClassNames[i], adwJobBtnClr);
		}
		CWin::RegisterButton(&m_abtnJob[i]);
	}

	for (i = 0; i < 2; ++i)
	{
		m_aBtn[i].Create(54, 30, BITMAP_BUTTON + i, 3, 2, 1);
		CWin::RegisterButton(&m_aBtn[i]);
	}

	::memset(m_aszJobDesc, 0,
		sizeof(char) * CMW_DESC_LINE_MAX * CMW_DESC_ROW_MAX);
	m_nDescLine = 0;

	m_nSelJob = CLASS_KNIGHT;
	m_abtnJob[m_nSelJob].SetCheck(true);

	UpdateDisplay();
}

void CCharMakeWin::PreRelease()
{
	for (int i = 0; i < CMW_SPR_MAX; ++i)
		m_asprBack[i].Release();
	m_winBack.Release();
}

void CCharMakeWin::SetPosition(int nXCoord, int nYCoord)
{
	m_winBack.SetPosition(nXCoord, nYCoord);

	int nBaseX = nXCoord + 346;
	m_asprBack[CMW_SPR_STAT].SetPosition(nBaseX, nYCoord + 24);

	int i;
#ifdef MUGLOK_ADD_GROWLANCER
	const int kRightColOrder[8] = {
		CLASS_WIZARD,
		CLASS_KNIGHT,
		CLASS_ELF,
		CLASS_SUMMONER,
		CLASS_RAGEFIGHTER,
		CLASS_DARK,
		CLASS_DARK_LORD,
		CLASS_GROWLANCER
	};
	int nBaseY = nYCoord + 121;
	for (i = 0; i < 8 && i < MUGLOK_ACTIVE_CLASS_COUNT; ++i)
	{
		m_abtnJob[kRightColOrder[i]].SetPosition(nBaseX, nBaseY + i * 24);
	}
	int nLeftX = nXCoord + 8;
	for (i = 8; i < MUGLOK_ACTIVE_CLASS_COUNT; ++i)
	{
		m_abtnJob[i].SetPosition(nLeftX, nBaseY + (i - 8) * 24);
	}
#else
	int nBaseY = nYCoord + 131;
	int nBtnHeight = m_abtnJob[0].GetHeight();
	for (i = 0; i < 3; ++i)
		m_abtnJob[i].SetPosition(nBaseX, nBaseY + i * nBtnHeight);
	m_abtnJob[CLASS_SUMMONER].SetPosition(nBaseX, nBaseY + 3 * nBtnHeight);
	nBaseY = nYCoord + 246;

#ifdef PBG_ADD_NEWCHAR_MONK
	m_abtnJob[CLASS_RAGEFIGHTER].SetPosition(nBaseX, nBaseY);

	for (; i <= CLASS_DARK_LORD; ++i)
		m_abtnJob[i].SetPosition(nBaseX, nBaseY + (i - 2) * nBtnHeight);
#else //PBG_ADD_NEWCHAR_MONK
	for (; i <= CLASS_DARK_LORD; ++i)
		m_abtnJob[i].SetPosition(nBaseX, nBaseY + (i - 3) * nBtnHeight);
#endif //PBG_ADD_NEWCHAR_MONK
#endif //MUGLOK_ADD_GROWLANCER

	nBaseY = nYCoord + 325;
	m_aBtn[CMW_OK].SetPosition(nBaseX, nBaseY);
	m_aBtn[CMW_CANCEL].SetPosition(nXCoord + 400, nBaseY);

	m_asprBack[CMW_SPR_INPUT].SetPosition(nXCoord, nYCoord + 317);

	if (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL)
	{
		g_pSingleTextInputBox->SetPosition(
			int((m_asprBack[CMW_SPR_INPUT].GetXPos() + 78) / g_fScreenRate_x),
			int((m_asprBack[CMW_SPR_INPUT].GetYPos() + 21) / g_fScreenRate_y));
	}

	m_asprBack[CMW_SPR_DESC].SetPosition(nXCoord, nYCoord + 355);
}

void CCharMakeWin::Show(bool bShow)
{
	CWin::Show(bShow);

	int i;
	for (i = 0; i < CMW_SPR_MAX; ++i)
		m_asprBack[i].Show(bShow);

	for (i = 0; i < MUGLOK_ACTIVE_CLASS_COUNT; ++i)
		m_abtnJob[i].Show(bShow);
	for (i = 0; i < 2; ++i)
		m_aBtn[i].Show(bShow);

	if (bShow)
	{
		InputTextWidth = 73;
		ClearInput();
		InputEnable = true;
		InputNumber = 1;
		InputTextMax[0] = MAX_ID_SIZE;
		if (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL)
		{
			g_pSingleTextInputBox->SetState(UISTATE_NORMAL);
			g_pSingleTextInputBox->SetOption(UIOPTION_NULL);
			g_pSingleTextInputBox->SetBackColor(0, 0, 0, 0);
			g_pSingleTextInputBox->SetTextLimit(10);
#if defined(__ANDROID__)
			const platform::mobile::CharMakeLayout layout = platform::mobile::ComputeCharMakeLayout(GetWindowsX, MUGLOK_ACTIVE_CLASS_COUNT);
			g_pSingleTextInputBox->SetSize(static_cast<int>(layout.name_input.w) - 24, 30);
			g_pSingleTextInputBox->SetPosition(static_cast<int>(layout.name_input.x) + 12, static_cast<int>(layout.name_input.y) + 4);
#endif
			g_pSingleTextInputBox->GiveFocus();
		}
	}
	else
	{
		if (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL)
		{
#if defined(__ANDROID__)
			platform::BlurAndroidTextInputBox();
#endif
			g_pSingleTextInputBox->SetText(NULL);
			g_pSingleTextInputBox->SetState(UISTATE_HIDE);
		}
	}
}

bool CCharMakeWin::CursorInWin(int nArea)
{
	if (!CWin::m_bShow)
		return false;

	switch (nArea)
	{
	case WA_MOVE:
		return false;
	}

#if defined(__ANDROID__)
	const platform::mobile::CharMakeLayout layout = platform::mobile::ComputeCharMakeLayout(GetWindowsX, MUGLOK_ACTIVE_CLASS_COUNT);
	const float mx = static_cast<float>(MouseX);
	const float my = static_cast<float>(MouseY);
	if (layout.name_input.Contains(mx, my) || layout.ok_btn.Contains(mx, my) ||
		layout.cancel_btn.Contains(mx, my) || layout.stat_panel.Contains(mx, my) ||
		layout.desc_panel.Contains(mx, my))
		return true;
	for (int i = 0; i < layout.class_btn_count; ++i)
	{
		if (layout.class_btns[i].Contains(mx, my))
			return true;
	}
#endif

	return CWin::CursorInWin(nArea);
}

void CCharMakeWin::UpdateDisplay()
{
	int i;

	const int _SecondClassCnt = 3;

	for(i=0; i<MUGLOK_ACTIVE_CLASS_COUNT; ++i)
	{
		m_abtnJob[i].SetEnable(true); 
	}

	// All base classes are creatable on this server (the OpenMU Season 6
	// config has CanGetCreated=true for every base class, and its creation
	// handler does not consult character cards). The legacy card gate only
	// greyed out Magic Gladiator/Dark Lord/Summoner for accounts without
	// UnlockedCharacterClasses, so it is not applied here anymore; the
	// 0xDE unlock packet is still received/harmless when sent.
	for(i=0; i<MUGLOK_ACTIVE_CLASS_COUNT; ++i)
	{
		m_abtnJob[i].SetEnable(true);
	}

	if (m_nSelJob == CLASS_DARK_LORD)
		m_asprBack[CMW_SPR_STAT].SetSize(0, 96, Y);
	else
		m_asprBack[CMW_SPR_STAT].SetSize(0, 80, Y);

	int nText = m_nSelJob == CLASS_SUMMONER ? 1690 : 1705 + m_nSelJob;
#ifdef PBG_ADD_NEWCHAR_MONK
	if(m_nSelJob == CLASS_RAGEFIGHTER)
		nText = 3152;
#endif //PBG_ADD_NEWCHAR_MONK
#ifdef MUGLOK_ADD_GROWLANCER
	if (m_nSelJob == CLASS_GROWLANCER)
	{
		m_nDescLine = ::SeparateTextIntoLines(
			"Grow Lancer: agile melee warrior specialized in lances and shields.",
			m_aszJobDesc[0], CMW_DESC_LINE_MAX, CMW_DESC_ROW_MAX);
	}
#ifdef MUGLOK_EXTENDED_CLASSES_16
	else if (m_nSelJob >= CLASS_RUNEWIZARD && m_nSelJob < MAX_CLASS)
	{
		static const char* const kExtDescriptions[8] = {
			"Rune Wizard: arcane spellcaster wielding rune maces and shields.",
			"Slayer: agile assassin dual-wielding short swords.",
			"Gun Crusher: ranged marksman wielding dual-purpose magic guns.",
			"White Wizard: light magician pairing staves with magic books.",
			"Mage: Lemuria sorceress channeling orbs and shields.",
			"Illusion Knight: phantom swordsman wielding dual blades.",
			"Alchemist: mystic scholar wielding alchemical wands.",
			"Crusader: holy paladin wielding hammers and shields."
		};
		m_nDescLine = ::SeparateTextIntoLines(
			kExtDescriptions[m_nSelJob - CLASS_RUNEWIZARD],
			m_aszJobDesc[0], CMW_DESC_LINE_MAX, CMW_DESC_ROW_MAX);
	}
#endif //MUGLOK_EXTENDED_CLASSES_16
	else
#endif //MUGLOK_ADD_GROWLANCER
	{
		m_nDescLine = ::SeparateTextIntoLines(GlobalText[nText], m_aszJobDesc[0], CMW_DESC_LINE_MAX, CMW_DESC_ROW_MAX);
	}

	SelectCreateCharacter();
}

#if defined(__ANDROID__)
void CCharMakeWin::UpdateWhileShow(double dDeltaTick)
{
	(void)dDeltaTick;
	CUIMng& ui = CUIMng::Instance();
	if (ui.m_MsgWin.IsShow() || ui.m_SysMenuWin.IsShow())
	{
		return;
	}
	const platform::mobile::CharMakeLayout layout = platform::mobile::ComputeCharMakeLayout(GetWindowsX, MUGLOK_ACTIVE_CLASS_COUNT);
	if (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL)
	{
		g_pSingleTextInputBox->SetSize(static_cast<int>(layout.name_input.w) - 24, 30);
		g_pSingleTextInputBox->SetPosition(static_cast<int>(layout.name_input.x) + 12, static_cast<int>(layout.name_input.y) + 4);
	}
	if (MouseLButtonPush)
	{
		const float mx = static_cast<float>(MouseX);
		const float my = static_cast<float>(MouseY);
		for (int c = 0; c < layout.class_btn_count && c < MUGLOK_ACTIVE_CLASS_COUNT; ++c)
		{
			if (layout.class_btns[c].Contains(mx, my))
			{
				MouseLButtonPush = false;
				::PlayBuffer(SOUND_CLICK01);
				for (int j = 0; j < MUGLOK_ACTIVE_CLASS_COUNT; ++j)
					m_abtnJob[j].SetCheck(false);
				m_abtnJob[c].SetCheck(true);
				if (m_nSelJob != c)
				{
					m_nSelJob = c;
					UpdateDisplay();
				}
				return;
			}
		}
		if (layout.name_input.Contains(mx, my))
		{
			MouseLButtonPush = false;
			if (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL)
				g_pSingleTextInputBox->GiveFocus(TRUE);
			return;
		}
		if (layout.ok_btn.Contains(mx, my))
		{
			MouseLButtonPush = false;
			platform::BlurAndroidTextInputBox();
			::PlayBuffer(SOUND_CLICK01);
			RequestCreateCharacter();
			return;
		}
		if (layout.cancel_btn.Contains(mx, my))
		{
			MouseLButtonPush = false;
			platform::BlurAndroidTextInputBox();
			::PlayBuffer(SOUND_CLICK01);
			CUIMng::Instance().HideWin(this);
			return;
		}
	}
	UpdateCreateCharacter();
}
#endif

void CCharMakeWin::UpdateWhileActive(double dDeltaTick)
{
#if defined(__ANDROID__)
	(void)dDeltaTick;
	return;
#endif

	int i, j;
	{
		for (i = 0; i < MUGLOK_ACTIVE_CLASS_COUNT; ++i)
		{
			if (m_abtnJob[i].IsClick())
			{
				for (j = 0; j < MUGLOK_ACTIVE_CLASS_COUNT; ++j)
					m_abtnJob[j].SetCheck(false);
				m_abtnJob[i].SetCheck(true);

				if (m_nSelJob == i)
					break;

				m_nSelJob = i;
				UpdateDisplay();
				break;
			}
		}
	}

	{
		if(m_aBtn[CMW_OK].IsClick())
		{
			RequestCreateCharacter();
		}
		else if(m_aBtn[CMW_CANCEL].IsClick())
		{
			CUIMng::Instance().HideWin(this);
		}
		else if (CInput::Instance().IsKeyDown(VK_RETURN))
		{
			::PlayBuffer(SOUND_CLICK01);
			RequestCreateCharacter();
		}
		else if (CInput::Instance().IsKeyDown(VK_ESCAPE))
		{
			::PlayBuffer(SOUND_CLICK01);
			CUIMng::Instance().HideWin(this);
			CUIMng::Instance().SetSysMenuWinShow(false);
		}
	}
	UpdateCreateCharacter();
}

void CCharMakeWin::RequestCreateCharacter()
{
	if (g_iChatInputType == 1)
		g_pSingleTextInputBox->GetText(InputText[0]);

	CUIMng& rUIMng = CUIMng::Instance();

	if (::strlen(InputText[0]) < 4)
		rUIMng.PopUpMsgWin(MESSAGE_MIN_LENGTH);
    else if(::CheckName())
		rUIMng.PopUpMsgWin(MESSAGE_ID_SPACE_ERROR);
	else if(CheckSpecialText(InputText[0]))
		rUIMng.PopUpMsgWin(MESSAGE_SPECIAL_NAME);
	else
	{
		SendRequestCreateCharacter(InputText[0], CharacterView.Class, CharacterView.Skin);
		rUIMng.HideWin(this);
		rUIMng.PopUpMsgWin(MESSAGE_WAIT);
	}
}

void CCharMakeWin::RenderControls()
{
#if defined(__ANDROID__)
	RenderCreateCharacter();
	const platform::mobile::CharMakeLayout layout = platform::mobile::ComputeCharMakeLayout(GetWindowsX, MUGLOK_ACTIVE_CLASS_COUNT);
	const float mx = static_cast<float>(MouseX);
	const float my = static_cast<float>(MouseY);

	for (int c = 0; c < layout.class_btn_count && c < MUGLOK_ACTIVE_CLASS_COUNT; ++c)
	{
		const bool selected = (m_nSelJob == c);
		const char* label = m_abtnJob[c].GetText();
		platform::mobile::DrawGoldButton(
			layout.class_btns[c],
			label != NULL ? label : "Class",
			selected ? platform::mobile::PreGameBtnStyle::SelectedTab : platform::mobile::PreGameBtnStyle::SecondaryObsidian,
			MouseLButton && layout.class_btns[c].Contains(mx, my),
			true,
			selected);
	}

	const char* apszStatAndroid[MAX_CLASS][4] =
	{
		"18", "18", "15", "30",
		"28", "20", "25", "10",
		"22", "25", "20", "15",
		"26", "26", "26", "26",
		"26", "20", "20", "15",
		"21", "21", "18", "23",
#ifdef PBG_ADD_NEWCHAR_MONK
		"32", "27", "25", "20",
#endif
#ifdef MUGLOK_ADD_GROWLANCER
		"30", "30", "25", "24",
#endif
#ifdef MUGLOK_EXTENDED_CLASSES_16
		"13", "18", "14", "40",
		"28", "30", "20", "15",
		"28", "28", "22", "16",
		"18", "20", "18", "35",
		"15", "20", "15", "35",
		"28", "30", "22", "18",
		"16", "20", "16", "35",
		"30", "25", "25", "20",
#endif
	};

	platform::mobile::DrawObsidianPanel(layout.stat_panel, true);
	g_pRenderText->SetFont(platform::mobile::GetAndroidUiSmallFont());
	g_pRenderText->SetBgColor(0);
	for (int s = 0; s < 4; ++s)
	{
		const int sy = static_cast<int>(layout.stat_panel.y + 10.0f + s * 18.0f);
		g_pRenderText->SetTextColor(CLRDW_WHITE);
		g_pRenderText->RenderText(static_cast<int>(layout.stat_panel.x + 12.0f), sy, GlobalText[1701 + s]);
		g_pRenderText->SetTextColor(CLRDW_ORANGE);
		g_pRenderText->RenderText(static_cast<int>(layout.stat_panel.x + layout.stat_panel.w - 38.0f), sy, apszStatAndroid[m_nSelJob][s], 28, 0, RT3_SORT_RIGHT);
	}
	if (m_nSelJob == CLASS_DARK_LORD)
	{
		const int sy = static_cast<int>(layout.stat_panel.y + 10.0f + 4 * 18.0f);
		g_pRenderText->SetTextColor(CLRDW_WHITE);
		g_pRenderText->RenderText(static_cast<int>(layout.stat_panel.x + 12.0f), sy, GlobalText[1738]);
		g_pRenderText->SetTextColor(CLRDW_ORANGE);
		g_pRenderText->RenderText(static_cast<int>(layout.stat_panel.x + layout.stat_panel.w - 38.0f), sy, "25", 28, 0, RT3_SORT_RIGHT);
	}

	platform::mobile::DrawObsidianPanel(layout.desc_panel, false);
	g_pRenderText->SetFont(platform::mobile::GetAndroidUiSmallFont());
	g_pRenderText->SetTextColor(_ARGB(255, 224, 220, 208));
	for (int d = 0; d < m_nDescLine && d < 2; ++d)
	{
		g_pRenderText->RenderText(
			static_cast<int>(layout.desc_panel.x + 12.0f),
			static_cast<int>(layout.desc_panel.y + 7.0f + d * 15.0f),
			m_aszJobDesc[d],
			static_cast<int>(layout.desc_panel.w - 24.0f),
			0,
			RT3_SORT_CENTER);
	}

	char nameBuf[MAX_ID_SIZE + 1] = { 0 };
	if (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL)
		g_pSingleTextInputBox->GetText(nameBuf, sizeof(nameBuf));
	const bool nameFocused = (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL && g_pSingleTextInputBox->HaveFocus());
	platform::mobile::DrawInputField(
		layout.name_input,
		"Character Name",
		layout.name_label,
		"Enter name (4-10 chars)",
		nameFocused,
		nameBuf[0] == '\0');

	platform::mobile::DrawGoldButton(
		layout.ok_btn, "Create",
		platform::mobile::PreGameBtnStyle::PrimaryGold,
		MouseLButton && layout.ok_btn.Contains(mx, my),
		true,
		layout.ok_btn.Contains(mx, my));
	platform::mobile::DrawGoldButton(
		layout.cancel_btn, "Cancel",
		platform::mobile::PreGameBtnStyle::SecondaryObsidian,
		MouseLButton && layout.cancel_btn.Contains(mx, my),
		true,
		layout.cancel_btn.Contains(mx, my));

	if (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL)
	{
		g_pSingleTextInputBox->SetSize(static_cast<int>(layout.name_input.w) - 24, 30);
		g_pSingleTextInputBox->SetPosition(static_cast<int>(layout.name_input.x) + 12, static_cast<int>(layout.name_input.y) + 4);
		g_pSingleTextInputBox->Render();
	}
	DisableAlphaBlend();
	return;
#endif

	RenderCreateCharacter();
	::EnableAlphaTest();

	int i;
	for (i = 0; i < CMW_SPR_MAX; ++i)
	{
		m_asprBack[i].Render();
	}
	CWin::RenderButtons();
	g_pRenderText->SetFont(g_hFixFont);
	g_pRenderText->SetTextColor(CLRDW_WHITE);
	g_pRenderText->SetBgColor(0);

	const char* apszStat[MAX_CLASS][4] =
	{
		"18", "18", "15", "30",
		"28", "20", "25", "10",
		"22", "25", "20", "15",
		"26", "26", "26", "26",
		"26", "20", "20", "15",
		"21", "21", "18", "23",
#ifdef PBG_ADD_NEWCHAR_MONK
		"32", "27", "25", "20",
#endif //PBG_ADD_NEWCHAR_MONK
#ifdef MUGLOK_ADD_GROWLANCER
		"30", "30", "25", "24",
#endif //MUGLOK_ADD_GROWLANCER
#ifdef MUGLOK_EXTENDED_CLASSES_16
		"13", "18", "14", "40", // Rune Wizard
		"28", "30", "20", "15", // Slayer
		"28", "28", "22", "16", // Gun Crusher
		"18", "20", "18", "35", // White Wizard
		"15", "20", "15", "35", // Mage
		"28", "30", "22", "18", // Illusion Knight
		"16", "20", "16", "35", // Alchemist
		"30", "25", "25", "20", // Crusader
#endif //MUGLOK_EXTENDED_CLASSES_16
	};
	int nStatBaseX = m_asprBack[CMW_SPR_STAT].GetXPos() + 22;
	int nStatY;
	for (i = 0; i < 4; ++i)
	{
		nStatY = int((m_asprBack[CMW_SPR_STAT].GetYPos() + 10 + i * 17)
			/ g_fScreenRate_y);

		g_pRenderText->SetTextColor(CLRDW_ORANGE);
		g_pRenderText->RenderText(int((nStatBaseX + 54) / g_fScreenRate_x), nStatY,
			apszStat[m_nSelJob][i]);
		g_pRenderText->SetTextColor(CLRDW_WHITE);
		g_pRenderText->RenderText(int(nStatBaseX / g_fScreenRate_x), nStatY,
			GlobalText[1701 + i]);
	}

	if (m_nSelJob == CLASS_DARK_LORD)
	{
		nStatY = int((m_asprBack[CMW_SPR_STAT].GetYPos() + 10 + 4 * 17)	/ g_fScreenRate_y);

		g_pRenderText->SetTextColor(CLRDW_ORANGE);
		g_pRenderText->RenderText(int((nStatBaseX + 54) / g_fScreenRate_x), nStatY, "25");
		g_pRenderText->SetTextColor(CLRDW_WHITE);
		g_pRenderText->RenderText(int(nStatBaseX / g_fScreenRate_x), nStatY, GlobalText[1738]);
	}

	{
		for (i = 0; i < m_nDescLine; ++i)
		{
			g_pRenderText->RenderText(int((m_asprBack[CMW_SPR_DESC].GetXPos() + 10) / g_fScreenRate_x),
				int((m_asprBack[CMW_SPR_DESC].GetYPos() + 12 + i * 19)
				/ g_fScreenRate_y), m_aszJobDesc[i]);
		}
	}

	g_pRenderText->SetFont(g_hFont);
	
	if (g_iChatInputType == 1 && g_pSingleTextInputBox != NULL)
		g_pSingleTextInputBox->Render();
	else if (g_iChatInputType == 0)
		::RenderInputText(
			int((m_asprBack[CMW_SPR_INPUT].GetXPos() + 78) / g_fScreenRate_x),
			int((m_asprBack[CMW_SPR_INPUT].GetYPos() + 21) / g_fScreenRate_y),
			0);
}

void CCharMakeWin::SelectCreateCharacter()
{
	CharacterView.Class = m_nSelJob;
	CreateCharacterPointer(&CharacterView,MODEL_FACE+CharacterView.Class,0,0);
	CharacterView.Object.Kind = 0;
	SetAction(&CharacterView.Object,1);
}

void CCharMakeWin::UpdateCreateCharacter()
{
	if (!CharacterAnimation(&CharacterView, &CharacterView.Object))
		SetAction(&CharacterView.Object,0);
}

void CCharMakeWin::RenderCreateCharacter()
{
	OBJECT *o = &CharacterView.Object;
	vec3_t Position, Angle;

 	Vector(1.0f,1.0f,1.0f,o->Light);
	Vector(10,-500.f,48.f,Position);
	Vector(-90.f,0.f,0.f,Angle);
    CameraFOV = 10.f;
#ifdef MUGLOK_ADD_GROWLANCER
	if (CharacterView.Class >= CLASS_GROWLANCER)
	{
		Vector(0.f, 0.f, 0.f, o->Position);
	}
#endif //MUGLOK_ADD_GROWLANCER
	MoveCharacterCamera(CharacterView.Object.Position,Position,Angle);

#if defined(__ANDROID__)
	const platform::mobile::CharMakeLayout cmLayout = platform::mobile::ComputeCharMakeLayout(GetWindowsX, MUGLOK_ACTIVE_CLASS_COUNT);
	BeginOpengl(cmLayout.preview_area.x, cmLayout.preview_area.y, cmLayout.preview_area.w, cmLayout.preview_area.h);
#else
	BeginOpengl(m_winBack.GetXPos() / g_fScreenRate_x, m_winBack.GetYPos() / g_fScreenRate_y, 410 / g_fScreenRate_x, 335 / g_fScreenRate_y);
#endif

	if (CharacterView.Class == CLASS_WIZARD)
	{
		Vector(0.f, 0.f, -40.0f, o->Angle);
		o->Scale = 5.9f;
	}
	else if (CharacterView.Class == CLASS_KNIGHT)
	{
		Vector(0.f, 0.f, -12.0f, o->Angle);
		o->Scale = 6.05f;
	}
	else if (CharacterView.Class == CLASS_ELF)
	{
		Vector(8.f, 0.f, 5.0f, o->Angle);
		o->Scale = 9.1f;
		CharacterView.Object.Position[0] += 4.8f;
	}
	else if (CharacterView.Class == CLASS_DARK)
	{
		Vector(8.f, 0.f, -13.0f, o->Angle);
		o->Scale = 6.0f;
		CharacterView.Object.Position[2] += 1.8f;
	}
	else if (CharacterView.Class == CLASS_DARK_LORD)
	{
		Vector(8.f, 0.f, -18.0f, o->Angle);
		o->Scale = 6.0f;
	}
	else if (CharacterView.Class == CLASS_SUMMONER)
	{
		Vector(2.f, 0.f, 2.0f, o->Angle);
		o->Scale = 9.1f;
		CharacterView.Object.Position[0] += 4.8f;
		CharacterView.Object.Position[2] += 4.0f;
	}
#ifdef PBG_ADD_NEWCHAR_MONK
	else if (CharacterView.Class == CLASS_RAGEFIGHTER)
	{
		o->Scale = 6.0f;
		CharacterView.Object.Position[0] += 9.8f;
		CharacterView.Object.Position[2] -= 7.5f;
	}
#endif //PBG_ADD_NEWCHAR_MONK
#ifdef MUGLOK_ADD_GROWLANCER
	else if (CharacterView.Class == CLASS_GROWLANCER)
	{
		Vector(0.f, 0.f, -15.0f, o->Angle);
		o->Scale = 8.30f;
		o->Position[2] = 4.0f;
	}
#endif //MUGLOK_ADD_GROWLANCER
#ifdef MUGLOK_EXTENDED_CLASSES_16
	else if (CharacterView.Class >= CLASS_RUNEWIZARD && CharacterView.Class < MAX_CLASS)
	{
		Vector(0.f, 0.f, -15.0f, o->Angle);
		switch (CharacterView.Class)
		{
		case CLASS_RUNEWIZARD:
			o->Scale = 7.85f;
			o->Position[2] = 6.0f;
			break;
		case CLASS_SLAYER:
			o->Scale = 8.35f;
			o->Position[2] = 4.0f;
			break;
		case CLASS_GUNCRUSHER:
			o->Scale = 5.70f;
			o->Position[2] = 2.0f;
			break;
		case CLASS_WHITEWIZARD:
			o->Scale = 7.50f;
			o->Position[2] = 18.0f;
			break;
		case CLASS_MAGE_LEMURIA:
			o->Scale = 0.086f;
			o->Position[2] = 10.0f;
			break;
		case CLASS_ILLUSIONKNIGHT:
			o->Scale = 7.35f;
			o->Position[2] = 19.0f;
			break;
		case CLASS_ALCHEMIST:
			o->Scale = 8.80f;
			o->Position[2] = 7.0f;
			break;
		case CLASS_CRUSADER:
			o->Scale = 0.137f;
			o->Position[0] = 6.0f;
			o->Position[2] = 16.0f;
			break;
		default:
			o->Scale = 7.50f;
			break;
		}
	}
#endif //MUGLOK_EXTENDED_CLASSES_16

	RenderCharacter(&CharacterView,o);

	glViewport2(0,0,WindowWidth,WindowHeight);

	EndOpengl();
}

const CButton* CCharMakeWin::GetJobButton(int nIndex) const
{
	if (nIndex < 0 || nIndex >= MAX_CLASS)
	{
		return NULL;
	}

	return &m_abtnJob[nIndex];
}

const CButton* CCharMakeWin::GetActionButton(int nIndex) const
{
	if (nIndex < 0 || nIndex >= 2)
	{
		return NULL;
	}

	return &m_aBtn[nIndex];
}

const CSprite* CCharMakeWin::GetBackSprite(int nIndex) const
{
	if (nIndex < 0 || nIndex >= CMW_SPR_MAX)
	{
		return NULL;
	}

	return &m_asprBack[nIndex];
}

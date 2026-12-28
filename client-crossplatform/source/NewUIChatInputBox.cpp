

#include "stdafx.h"
#include "NewUIChatInputBox.h"
#include "NewUIChatLogWindow.h"
#include "UIControls.h"
#include "NewUISystem.h"
#include "wsclientinline.h"
#include "CSChaosCastle.h"
#include "ZzzOpenData.h"
#include "MapManager.h"
#include "Platform/RenderColorCompat.h"
#if defined(__ANDROID__)
#include "Platform/RenderBackend.h"
#include "Platform/LegacyAndroidUiCompat.h"
#include "Platform/MobileControls/MobileHudOverlay.h"
#include "Platform/MobileControls/MobilePreGameUi.h"
#include "ZzzOpenglUtil.h"
#include "WideScreen.h"
#include <cstdio>
extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
namespace
{
	struct AndroidChatBar
	{
		int x, y, w, h;
		int tab_y, tab_h, tab_w, tab_gap;
		int tab_x[4]; // 0=GERAL, 1=PARTY, 2=GUILD, 3=WHISPER
		int whspr_x, whspr_y, whspr_w, whspr_h;
		int input_x, input_y, input_w, input_h;
		int send_x, send_y, send_w, send_h;
		int close_x, close_y, close_w, close_h;
	};

	AndroidChatBar ComputeAndroidChatBar(bool whisper_mode = false)
	{
		const int win_w = (GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX;
		int bar_w = win_w - 110;
		if (bar_w < 380) bar_w = 380;
		if (bar_w > 540) bar_w = 540;
		AndroidChatBar b{};
		b.w = bar_w;
		b.h = 74;
		b.x = (win_w - bar_w) / 2;
		b.y = 48;

		b.tab_y = b.y + 6;
		b.tab_h = 22;
		b.tab_gap = 6;
		b.tab_w = (b.w - 20 - 3 * b.tab_gap) / 4;
		for (int i = 0; i < 4; ++i)
		{
			b.tab_x[i] = b.x + 10 + i * (b.tab_w + b.tab_gap);
		}

		const int row_y = b.y + 34;
		const int row_h = 32;
		b.close_w = 30;
		b.close_h = row_h;
		b.close_x = b.x + b.w - 8 - b.close_w;
		b.close_y = row_y;

		b.send_w = 72;
		b.send_h = row_h;
		b.send_x = b.close_x - 6 - b.send_w;
		b.send_y = row_y;

		if (whisper_mode)
		{
			b.whspr_x = b.x + 10;
			b.whspr_y = row_y;
			b.whspr_w = 104;
			b.whspr_h = row_h;
			b.input_x = b.whspr_x + b.whspr_w + 6;
			b.input_y = row_y;
			b.input_w = b.send_x - 6 - b.input_x;
			b.input_h = row_h;
		}
		else
		{
			b.whspr_x = 0; b.whspr_y = 0; b.whspr_w = 0; b.whspr_h = 0;
			b.input_x = b.x + 10;
			b.input_y = row_y;
			b.input_w = b.send_x - 6 - b.input_x;
			b.input_h = row_h;
		}
		return b;
	}

	void DrawAndroidChatPanel(float x, float y, float w, float h, float r, float g, float b, float a, float virtual_radius)
	{
		const float rate_x = (g_fScreenRate_x > 0.01f) ? g_fScreenRate_x : 1.0f;
		const float rate_y = (g_fScreenRate_y > 0.01f) ? g_fScreenRate_y : 1.0f;
		const float rate_min = (rate_x < rate_y) ? rate_x : rate_y;
		const float max_px_r = (((w * rate_x) < (h * rate_y)) ? (w * rate_x) : (h * rate_y)) * 0.5f;
		float px_r = virtual_radius * rate_min;
		if (px_r > max_px_r) px_r = max_px_r;
		if (px_r < 0.0f) px_r = 0.0f;
		platform::GetRenderBackend().SetCurrentColor(r, g, b, a);
		RenderColorRadius(x, y, w, h, 0.0f, 0, px_r);
	}

	void DrawAndroidChatBordered(
		float x, float y, float w, float h,
		float fr, float fg, float fb, float fa,
		float br, float bg, float bb, float ba,
		float radius, float pad = 1.4f)
	{
		DrawAndroidChatPanel(x - pad, y - pad, w + pad * 2.0f, h + pad * 2.0f, br, bg, bb, ba, radius + pad);
		DrawAndroidChatPanel(x, y, w, h, fr, fg, fb, fa, radius);
	}
} // namespace
#endif
using namespace SEASON3B;

SEASON3B::CNewUIChatInputBox::CNewUIChatInputBox() : MAX_CHAT_SIZE_UTF16((int)(MAX_CHAT_SIZE/(g_pMultiLanguage->GetNumByteForOneCharUTF8())))

{ 
	Init(); 
}

SEASON3B::CNewUIChatInputBox::~CNewUIChatInputBox() 
{ 
	Release(); 
}

void SEASON3B::CNewUIChatInputBox::Init()
{
	m_pNewUIMng = NULL;
	m_pNewUIChatLogWnd = NULL;
	m_WndPos.x = m_WndPos.y = 0;
	m_WndSize.cx = m_WndSize.cy = 0;
	m_pChatInputBox = m_pWhsprIDInputBox = NULL;
	m_iCurChatHistory = m_iCurWhisperIDHistory = 0;

	m_iTooltipType = INPUT_TOOLTIP_NOTHING;
	m_iInputMsgType = INPUT_CHAT_MESSAGE;
	m_bBlockWhisper = false;
	m_bOnlySystemMessage = false;
	m_bShowChatLog = true;
	m_bWhisperSend = true;
	m_ShowMenuChat = false;
	m_posy = 180.f;

	m_bShowMessageElseNormal = false;
}

void SEASON3B::CNewUIChatInputBox::LoadImages()
{
	LoadBitmap("Custom\\NewInterface\\main_frame_chat_button.tga", IMAGE_INPUTBOX_BACK, GL_LINEAR);
}

void SEASON3B::CNewUIChatInputBox::UnloadImages()
{
	DeleteBitmap(IMAGE_INPUTBOX_BACK);
}

bool SEASON3B::CNewUIChatInputBox::Create(CNewUIManager* pNewUIMng, CNewUIChatLogWindow* pNewUIChatLogWnd, int x, int y)
{
	Release();
	
	if(NULL == pNewUIChatLogWnd || NULL == pNewUIMng)
		return false;

	m_pNewUIMng = pNewUIMng;
	m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_CHATINPUTBOX, this);
	
	m_pNewUIChatLogWnd = pNewUIChatLogWnd;
	SetWndPos(x, y);

	m_pChatInputBox = new CUITextInputBox;
	m_pChatInputBox->Init(g_hWnd, 176, 14, MAX_CHAT_SIZE_UTF16-1);
	m_pChatInputBox->SetPosition(GetWindowsCX(252.f), m_WndPos.y + 2);
	m_pChatInputBox->SetTextColor(255, 255, 230, 210);
	m_pChatInputBox->SetBackColor(0, 0, 0, 25);
	m_pChatInputBox->SetFont(g_hFont);
	m_pChatInputBox->SetState(UISTATE_HIDE);

	m_pWhsprIDInputBox = new CUITextInputBox;
	m_pWhsprIDInputBox->Init(g_hWnd, 50, 14, 10);
	m_pWhsprIDInputBox->SetPosition(GetCenterX(640) + 382, m_WndPos.y + 2);
	m_pWhsprIDInputBox->SetSize(50, 14);
	m_pWhsprIDInputBox->SetTextColor(255, 200, 200, 200);
	m_pWhsprIDInputBox->SetBackColor(0, 0, 0, 25);
	m_pWhsprIDInputBox->SetFont(g_hFont);
	m_pWhsprIDInputBox->SetState(UISTATE_HIDE);

	m_pChatInputBox->SetTabTarget(m_pWhsprIDInputBox);
	m_pWhsprIDInputBox->SetTabTarget(m_pChatInputBox);

	LoadImages();

	SetInputMsgType(INPUT_CHAT_MESSAGE);

	Show(false);
	
	return true;
}

void SEASON3B::CNewUIChatInputBox::Release()
{
	UnloadImages();
	
	RemoveAllChatHIstory();
	RemoveAllWhsprIDHIstory();

	SAFE_DELETE(m_pChatInputBox);
	SAFE_DELETE(m_pWhsprIDInputBox);

	if(m_pNewUIMng)
	{
		m_pNewUIMng->RemoveUIObj(this);
		m_pNewUIMng = NULL;
	}
	
	Init();
}

void SEASON3B::CNewUIChatInputBox::SetWndPos(int x, int y)
{
	m_WndPos.x = x; m_WndPos.y = y;
	m_WndSize.cx = CHATBOX_WIDTH; m_WndSize.cy = CHATBOX_HEIGHT;

	if(m_pChatInputBox && m_pWhsprIDInputBox)
	{
		m_pChatInputBox->SetPosition(m_WndPos.x+72, m_WndPos.y+32);
		m_pWhsprIDInputBox->SetPosition(m_WndPos.x+5, m_WndPos.y+32);
	}
}

void SEASON3B::CNewUIChatInputBox::SetInputMsgType(int iInputMsgType)
{
	m_iInputMsgType = iInputMsgType;
}

int SEASON3B::CNewUIChatInputBox::GetInputMsgType() const 
{ 
	return m_iInputMsgType; 
}

void SEASON3B::CNewUIChatInputBox::SetFont(HFONT hFont)
{
	m_pChatInputBox->SetFont(hFont);
	m_pWhsprIDInputBox->SetFont(hFont);
}

bool SEASON3B::CNewUIChatInputBox::HaveFocus() 
{ 
	return (m_pChatInputBox->HaveFocus() || m_pWhsprIDInputBox->HaveFocus()); 
}

void SEASON3B::CNewUIChatInputBox::AddChatHistory(const type_string& strText)
{
	type_vec_history::iterator vi = std::find(m_vecChatHistory.begin(), m_vecChatHistory.end(), strText);
	if(vi != m_vecChatHistory.end())
		m_vecChatHistory.erase(vi);
	else if(m_vecChatHistory.size() > 12)
		m_vecChatHistory.erase(m_vecChatHistory.begin());
	m_vecChatHistory.push_back(strText);
}

void SEASON3B::CNewUIChatInputBox::RemoveChatHistory(int index)
{
	if(index >= 0 && index < (int)m_vecChatHistory.size())
		m_vecChatHistory.erase(m_vecChatHistory.begin() + index);
}

void SEASON3B::CNewUIChatInputBox::RemoveAllChatHIstory()
{
	m_vecChatHistory.clear();
}

void SEASON3B::CNewUIChatInputBox::AddWhsprIDHistory(const type_string& strWhsprID)
{
	type_vec_history::iterator vi = std::find(m_vecWhsprIDHistory.begin(), m_vecWhsprIDHistory.end(), strWhsprID);
	if(vi != m_vecWhsprIDHistory.end())
		m_vecWhsprIDHistory.erase(vi);
	else if(m_vecWhsprIDHistory.size() > 5)
		m_vecWhsprIDHistory.erase(m_vecWhsprIDHistory.begin());
	m_vecWhsprIDHistory.push_back(strWhsprID);
}

void SEASON3B::CNewUIChatInputBox::RemoveWhsprIDHistory(int index)
{
	if(index >= 0 && index < (int)m_vecWhsprIDHistory.size())
	{
		m_vecWhsprIDHistory.erase(m_vecWhsprIDHistory.begin() + index);
	}
}

void SEASON3B::CNewUIChatInputBox::RemoveAllWhsprIDHIstory()
{
	m_vecWhsprIDHistory.clear();
}

bool SEASON3B::CNewUIChatInputBox::IsBlockWhisper()
{
	return m_bBlockWhisper;
}

void SEASON3B::CNewUIChatInputBox::SetBlockWhisper(bool bBlockWhisper)
{
	m_bBlockWhisper = bBlockWhisper;
}
bool SEASON3B::CNewUIChatInputBox::UpdateMouseEvent()
{
#if defined(__ANDROID__)
	if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CHATINPUTBOX) == false)
	{
		return true;
	}
	const bool whisper_mode = (m_pWhsprIDInputBox != NULL && m_pWhsprIDInputBox->GetState() == UISTATE_NORMAL);
	const AndroidChatBar bar = ComputeAndroidChatBar(whisper_mode);

	// Tapping a nearby player while Chat is open auto-fills Whisper target & switches to Whisper tab
	if ((MouseLButtonPush || SEASON3B::IsPress(VK_LBUTTON))
		&& !SEASON3B::CheckMouseIn(bar.x, bar.y, bar.w, bar.h)
		&& SelectedCharacter >= 0 && SelectedCharacter < MAX_CHARACTERS_CLIENT)
	{
		CHARACTER* ch = &CharactersClient[SelectedCharacter];
		if (ch->Object.Live && ch->Object.Kind == KIND_PLAYER && ch != Hero)
		{
			SetWhsprID(ch->ID);
			if (m_pWhsprIDInputBox != NULL)
			{
				m_pWhsprIDInputBox->SetState(UISTATE_NORMAL);
			}
			m_bWhisperSend = true;
			SetInputMsgType(INPUT_CHAT_MESSAGE);
			if (m_pChatInputBox != NULL)
			{
				m_pChatInputBox->GiveFocus();
			}
			MouseLButtonPush = false;
			MouseLButtonPop = false;
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
	}

	if (MouseLButtonPush || SEASON3B::IsPress(VK_LBUTTON))
	{
		// Channel mode tabs: 0=GERAL, 1=PARTY, 2=GUILD, 3=WHISPER
		for (int t = 0; t < 4; ++t)
		{
			if (SEASON3B::CheckMouseIn(bar.tab_x[t], bar.tab_y, bar.tab_w, bar.tab_h))
			{
				MouseLButtonPush = false;
				MouseLButtonPop = false;
				PlayBuffer(SOUND_CLICK01);
				if (t == 0)
				{
					SetInputMsgType(INPUT_CHAT_MESSAGE);
					if (m_pWhsprIDInputBox != NULL) m_pWhsprIDInputBox->SetState(UISTATE_HIDE);
				}
				else if (t == 1)
				{
					SetInputMsgType(INPUT_PARTY_MESSAGE);
					if (m_pWhsprIDInputBox != NULL) m_pWhsprIDInputBox->SetState(UISTATE_HIDE);
				}
				else if (t == 2)
				{
					SetInputMsgType(INPUT_GUILD_MESSAGE);
					if (m_pWhsprIDInputBox != NULL) m_pWhsprIDInputBox->SetState(UISTATE_HIDE);
				}
				else
				{
					SetInputMsgType(INPUT_CHAT_MESSAGE);
					m_bWhisperSend = true;
					if (m_pWhsprIDInputBox != NULL)
					{
						m_pWhsprIDInputBox->SetState(UISTATE_NORMAL);
						char curTarget[MAX_ID_SIZE + 1] = { 0 };
						m_pWhsprIDInputBox->GetText(curTarget, sizeof(curTarget));
						if (curTarget[0] == '\0')
						{
							m_pWhsprIDInputBox->GiveFocus();
						}
					}
				}
				return false;
			}
		}

		if (SEASON3B::CheckMouseIn(bar.send_x, bar.send_y, bar.send_w, bar.send_h))
		{
			MouseLButtonPush = false;
			MouseLButtonPop = false;
			SubmitChatMessage();
			platform::NotifyAndroidSoftKeyboard(false);
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
		if (SEASON3B::CheckMouseIn(bar.close_x, bar.close_y, bar.close_w, bar.close_h))
		{
			MouseLButtonPush = false;
			MouseLButtonPop = false;
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_CHATINPUTBOX);
			platform::NotifyAndroidSoftKeyboard(false);
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
		if (whisper_mode && SEASON3B::CheckMouseIn(bar.whspr_x, bar.whspr_y, bar.whspr_w, bar.whspr_h))
		{
			MouseLButtonPush = false;
			MouseLButtonPop = false;
			if (m_pWhsprIDInputBox != NULL)
			{
				m_pWhsprIDInputBox->GiveFocus();
			}
			return false;
		}
		if (SEASON3B::CheckMouseIn(bar.input_x, bar.input_y, bar.input_w, bar.input_h))
		{
			MouseLButtonPush = false;
			MouseLButtonPop = false;
			if (m_pChatInputBox != NULL)
			{
				m_pChatInputBox->GiveFocus();
			}
			return false;
		}
		if (SEASON3B::CheckMouseIn(bar.x, bar.y, bar.w, bar.h))
		{
			MouseLButtonPush = false;
			MouseLButtonPop = false;
			return false;
		}
	}
	return !SEASON3B::CheckMouseIn(bar.x, bar.y, bar.w, bar.h);
#else
	float x = m_WndPos.x;

	x = GetWindowsCX(254.f);

	if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CHATINPUTBOX) == false)
	{
		return true;
	}

	auto const releaseMouse = SEASON3B::IsRelease(VK_LBUTTON);

	if (SelectedCharacter >= 0 && (IsVisible() && releaseMouse))
	{
		auto const character = &CharactersClient[SelectedCharacter];

		if (character->Object.Kind == KIND_PLAYER
			&& !gMapManager.InChaosCastle()
			&& !(::IsStrifeMap(gMapManager.WorldActive)
				&& Hero->m_byGensInfluence != character->m_byGensInfluence))
		{
			SetWhsprID(character->ID);
		}
	}

	m_iTooltipType = INPUT_TOOLTIP_NOTHING;

	if (IsRelease(VK_LBUTTON))
	{
		if (m_ShowMenuChat)
		{
			int i = 0;

			for (i = 0; i < 7; i++)
			{
				if (i >= 0 && i <= 1)
				{
					if (SEASON3B::CheckMouseIn(x + 256, m_WndPos.y - (i * 18) - 16, 40, 16))
					{
						if (i == 1)
						{
							m_bOnlySystemMessage = !m_bOnlySystemMessage;

							if (m_bOnlySystemMessage)
							{
								m_pNewUIChatLogWnd->ChangeMessage(TYPE_SYSTEM_MESSAGE);
							}
							else
							{
								m_pNewUIChatLogWnd->ChangeMessage(TYPE_ALL_MESSAGE);
							}
						}
						if (i == 0)
						{
							if (m_pNewUIChatLogWnd->m_ShowSystemMessage)
							{
								//m_pNewUIChatLogWnd->ChangeMessage(TYPE_SYSTEM_MESSAGE);
								m_pNewUIChatLogWnd->m_ShowSystemMessage = 0;
							}
							else
							{
								//m_pNewUIChatLogWnd->ChangeMessage(TYPE_ALL_MESSAGE);
								m_pNewUIChatLogWnd->m_ShowSystemMessage = 1;
							}
						}


						PlayBuffer(25, 0, 0);
						return true;
					}
				}
				else if (i >= 4 && i <= 6)
				{
					if (SEASON3B::CheckMouseIn(x + 256, m_WndPos.y - ((i - 2) * 18) - 16, 40, 16))
					{
						if (i == 6)
						{
							if (m_pNewUIChatLogWnd->m_ShowGuildMessage == 0)
							{
								m_pNewUIChatLogWnd->m_ShowPartyMessage = 0;
								m_pNewUIChatLogWnd->m_ShowGuildMessage = 1;
								SetInputMsgType(INPUT_GUILD_MESSAGE);
							}
							else
							{
								m_pNewUIChatLogWnd->m_ShowGuildMessage = 0;
								SetInputMsgType(INPUT_CHAT_MESSAGE);
							}
						}
						else if (i == 5)
						{
							if (m_pNewUIChatLogWnd->m_ShowPartyMessage == 0)
							{
								m_pNewUIChatLogWnd->m_ShowPartyMessage = 1;
								m_pNewUIChatLogWnd->m_ShowGuildMessage = 0;
								SetInputMsgType(INPUT_PARTY_MESSAGE);
							}
							else
							{
								m_pNewUIChatLogWnd->m_ShowPartyMessage = 0;
								SetInputMsgType(INPUT_CHAT_MESSAGE);
							}
						}
						else
						{
							if (i == 4)
							{
								if (m_pNewUIChatLogWnd->m_ShowWhisperMessage == 0)
								{
									m_pNewUIChatLogWnd->m_ShowWhisperMessage = 1;
									m_pNewUIChatLogWnd->ChangeMessage(TYPE_WHISPER_MESSAGE);
								}
								else
								{
									m_pNewUIChatLogWnd->m_ShowWhisperMessage = 0;
									m_pNewUIChatLogWnd->ChangeMessage(TYPE_ALL_MESSAGE);
								}
							}
						}

						PlayBuffer(25, 0, 0);
						return true;
					}
				}
			}

			if (SEASON3B::CheckMouseIn(x + 256, m_WndPos.y - (i * 18) + 24, 12, 12)) //-- size
			{
				if (m_pNewUIChatLogWnd->IsShowFrame())
				{
					m_pNewUIChatLogWnd->SetSizeAuto();
					m_pNewUIChatLogWnd->UpdateWndSize();
					m_pNewUIChatLogWnd->UpdateScrollPos();
				}

				PlayBuffer(25, 0, 0);
				return false;
			}
			if (SEASON3B::CheckMouseIn(x + 270, m_WndPos.y - (i * 18) + 24, 12, 12)) //-- alpha
			{
				if (m_pNewUIChatLogWnd->IsShowFrame())
				{
					m_pNewUIChatLogWnd->SetBackAlphaAuto();
				}
				PlayBuffer(25, 0, 0);
				return false;
			}
			if (SEASON3B::CheckMouseIn(x + 284, m_WndPos.y - (i * 18) + 24, 12, 12)) //-- active
			{
				if (m_pNewUIChatLogWnd->IsShowFrame())
				{
					m_pNewUIChatLogWnd->HideFrame();
				}
				else
				{
					m_pNewUIChatLogWnd->ShowFrame();
				}

				PlayBuffer(25, 0, 0);
				return false;
			}
		}

		if (SEASON3B::CheckMouseIn(x + 238, m_WndPos.y, 16, 16))
		{
			m_ShowMenuChat = !m_ShowMenuChat;
			return false;
		}
	}

	if (m_ShowMenuChat && SEASON3B::CheckMouseIn(x + 256, m_WndPos.y - 160, 40, 160))
	{
		return false;
	}

	return !CheckMouseIn(x, m_WndPos.y, m_WndSize.cx, m_WndSize.cy);
#endif
}

void SEASON3B::CNewUIChatInputBox::SubmitChatMessage()
{
	char	szChatText[MAX_CHAT_SIZE+1]	= {'\0'};
	char	szWhisperID[MAX_ID_SIZE+1]	= {'\0'};		
	wchar_t *szReceivedChat = new wchar_t[MAX_CHAT_SIZE_UTF16];
	
	m_pChatInputBox->GetText(szReceivedChat, MAX_CHAT_SIZE_UTF16);
	m_pWhsprIDInputBox->GetText(szWhisperID, MAX_ID_SIZE+1);

	for (int i = 0; i < MAX_CHAT_SIZE_UTF16; i++)
		szReceivedChat[i] = g_pMultiLanguage->ConvertFulltoHalfWidthChar(szReceivedChat[i]);

	std::wstring wstrText = L"";
	
	if (szReceivedChat[0] != 0x002F)
	{
		switch(m_iInputMsgType) {
		case INPUT_PARTY_MESSAGE:
			wstrText = L"~";
			break;
		case INPUT_GUILD_MESSAGE:
			wstrText = L"@";
			break;
		case INPUT_GENS_MESSAGE:
			wstrText = L"$";
			break;
		default:
			break;
		}
	}
	wstrText.append(szReceivedChat);

	delete [] szReceivedChat;

	std::string strText;

	g_pMultiLanguage->ConvertWideCharToStr(strText, wstrText.c_str(), g_pMultiLanguage->GetCodePage());
	strncpy(szChatText, strText.c_str(), sizeof szChatText);
	
	if(unicode::_strlen(szChatText) != 0)
	{	
		if(!CheckCommand(szChatText))
		{
			{
				if(CheckAbuseFilter(szChatText))
				{
					g_pMultiLanguage->ConvertCharToWideStr(wstrText, GlobalText[570]);
				}
				
				if(m_pWhsprIDInputBox->GetState() == UISTATE_NORMAL && unicode::_strlen(szChatText) && strlen(szWhisperID) > 0 )
				{
					g_pMultiLanguage->ConvertWideCharToStr(strText, wstrText.c_str(), CP_UTF8);
					strncpy(szChatText, strText.c_str(), sizeof szChatText);
					SendChatWhisper(szWhisperID, szChatText);
					g_pChatListBox->AddText(Hero->ID, szChatText, SEASON3B::TYPE_WHISPER_MESSAGE);
					AddWhsprIDHistory(szWhisperID);
				}
				else
				{
					const char* pszMovePrefix = NULL;
					const char* pszGlobalMove = GlobalText[260];
					if (pszGlobalMove && pszGlobalMove[0] != '\0' &&
						_strnicmp(szChatText, pszGlobalMove, strlen(pszGlobalMove)) == 0 &&
						szChatText[strlen(pszGlobalMove)] == ' ')
					{
						pszMovePrefix = pszGlobalMove;
					}
					else if (_strnicmp(szChatText, "/move ", 6) == 0)
					{
						pszMovePrefix = "/move";
					}
					else if (_strnicmp(szChatText, "/warp ", 6) == 0)
					{
						pszMovePrefix = "/warp";
					}

					bool bHandledMove = false;
					if (pszMovePrefix != NULL)
					{
						char szMapName[128] = { 0 };
						const char* pStart = szChatText + strlen(pszMovePrefix);
						while (*pStart == ' ' || *pStart == '\t')
							++pStart;
						strncpy(szMapName, pStart, sizeof(szMapName) - 1);
						size_t mapLen = strlen(szMapName);
						while (mapLen > 0 && (szMapName[mapLen - 1] == ' ' || szMapName[mapLen - 1] == '\t' || szMapName[mapLen - 1] == '\r' || szMapName[mapLen - 1] == '\n'))
							szMapName[--mapLen] = '\0';

						if (mapLen > 0)
						{
							int iMapIndex = g_pMoveCommandWindow->GetMapIndexFromMovereq(szMapName);
							if (iMapIndex >= 0)
							{
								if (g_pMoveCommandWindow->IsTheMapInDifferentServer(gMapManager.WorldActive, iMapIndex))
								{
									SaveOptions();
								}

								SendRequestMoveMap(g_pMoveCommandWindow->GetMoveCommandKey(), static_cast<WORD>(iMapIndex));
								bHandledMove = true;
							}
						}
					}

					if (!bHandledMove)
					{
						if ( Hero->SafeZone || (Hero->Helper.Type != MODEL_HELPER+2 && Hero->Helper.Type != MODEL_HELPER+3 && Hero->Helper.Type != MODEL_HELPER+4 && Hero->Helper.Type != MODEL_HELPER+37) ) 
						{
							CheckChatText(szChatText);
						}
						
						g_pMultiLanguage->ConvertWideCharToStr(strText, wstrText.c_str(), CP_UTF8);
						strncpy(szChatText, strText.c_str(), sizeof szChatText);
						SendChat(szChatText);
						AddChatHistory(szChatText);
					}
				}
			}
		}
	}
	m_pChatInputBox->SetText("");
	m_iCurChatHistory = m_iCurWhisperIDHistory = 0;

	SaveIMEStatus();

	g_pNewUISystem->Hide(SEASON3B::INTERFACE_CHATINPUTBOX);
}

bool SEASON3B::CNewUIChatInputBox::UpdateKeyEvent()
{
	if(SEASON3B::IsPress(VK_F2))
	{
		m_bShowMessageElseNormal = !m_bShowMessageElseNormal;
		
		if(m_bShowMessageElseNormal)
		{
			m_pNewUIChatLogWnd->ChangeMessage( SEASON3B::TYPE_WHISPER_MESSAGE );
		}
		else
		{
			m_pNewUIChatLogWnd->ChangeMessage( SEASON3B::TYPE_ALL_MESSAGE );
		}

		PlayBuffer(SOUND_CLICK01);
		return false;
	}
	
	if(SEASON3B::IsPress(VK_F3))
	{
		if(m_bWhisperSend == false)
		{
			m_bWhisperSend = true;
			m_pWhsprIDInputBox->SetState(UISTATE_NORMAL);
		}
		else
		{
			m_bWhisperSend = false;
			m_pWhsprIDInputBox->SetState(UISTATE_HIDE);
			if(g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CHATINPUTBOX))
			{
				m_pChatInputBox->GiveFocus();
			}
		}

		return false;
	}

	if(m_pNewUIChatLogWnd->IsShowFrame())
	{
		if(SEASON3B::IsPress(VK_F4))
		{	
			m_pNewUIChatLogWnd->SetSizeAuto();
			m_pNewUIChatLogWnd->UpdateWndSize();
			m_pNewUIChatLogWnd->UpdateScrollPos();
			PlayBuffer(SOUND_CLICK01);	
			return false;
		}
	}

	if(SEASON3B::IsPress(VK_F5))
	{
		if(g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CHATINPUTBOX))
		{
			if(m_pNewUIChatLogWnd->IsShowFrame())
			{
				m_pNewUIChatLogWnd->HideFrame();
			}
			else
			{
				m_pNewUIChatLogWnd->ShowFrame();
			}
		}
		
		PlayBuffer(SOUND_CLICK01);
		return false;
	}
	
	if(m_pNewUIChatLogWnd->IsShowFrame())
	{
		if(IsPress(VK_PRIOR))
		{
			m_pNewUIChatLogWnd->Scrolling(m_pNewUIChatLogWnd->GetCurrentRenderEndLine() - m_pNewUIChatLogWnd->GetNumberOfShowingLines());
			return false;
		}
		if(IsPress(VK_NEXT))
		{
			m_pNewUIChatLogWnd->Scrolling(m_pNewUIChatLogWnd->GetCurrentRenderEndLine() + m_pNewUIChatLogWnd->GetNumberOfShowingLines());
			return false;
		}	
	}

	if( false == IsVisible() && SEASON3B::IsPress(VK_RETURN) )
	{
		if(gMapManager.InChaosCastle() == true && g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CHAOSCASTLE_TIME) == false)
		{
			g_pNewUISystem->Show(SEASON3B::INTERFACE_CHATINPUTBOX);
		}
		else if(gMapManager.InChaosCastle() == false)
		{
			g_pNewUISystem->Show(SEASON3B::INTERFACE_CHATINPUTBOX);
		}

		RestoreIMEStatus();
		return false;
	}

	if(IsVisible() && HaveFocus() && SEASON3B::IsPress(VK_RETURN))
	{
		SubmitChatMessage();
		return false;
	}
	if(IsVisible() && m_pChatInputBox->HaveFocus())
	{
		if(SEASON3B::IsPress(VK_UP) && false == m_vecChatHistory.empty())
		{
			m_iCurChatHistory--;
			if(m_iCurChatHistory < 0)
				m_iCurChatHistory = m_vecChatHistory.size()-1;
			m_pChatInputBox->SetText(m_vecChatHistory[m_iCurChatHistory].c_str());

			return false;
		}
		else if(SEASON3B::IsPress(VK_DOWN) && false == m_vecChatHistory.empty())
		{
			m_iCurChatHistory++;

			if(m_iCurChatHistory >= (int)m_vecChatHistory.size())
				m_iCurChatHistory = 0;

			m_pChatInputBox->SetText(m_vecChatHistory[m_iCurChatHistory].c_str());

			return false;
		}
	}
	
	if(IsVisible() && m_pWhsprIDInputBox->HaveFocus() 
		&& m_pWhsprIDInputBox->GetState() == UISTATE_NORMAL)
	{
		if(SEASON3B::IsPress(VK_UP) && false == m_vecWhsprIDHistory.empty())
		{
			m_iCurWhisperIDHistory--;
			if(m_iCurWhisperIDHistory < 0)
				m_iCurWhisperIDHistory = m_vecWhsprIDHistory.size()-1;
			m_pWhsprIDInputBox->SetText(m_vecWhsprIDHistory[m_iCurWhisperIDHistory].c_str());

			return false;
		}
		else if(SEASON3B::IsPress(VK_DOWN) && false == m_vecWhsprIDHistory.empty())
		{
			m_iCurWhisperIDHistory++;

			if(m_iCurWhisperIDHistory >= (int)m_vecWhsprIDHistory.size())
				m_iCurWhisperIDHistory = 0;

			m_pWhsprIDInputBox->SetText(m_vecWhsprIDHistory[m_iCurWhisperIDHistory].c_str());

			return false;
		}
	}
	if(g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_CHATINPUTBOX) == true)
	{
		if(SEASON3B::IsPress(VK_ESCAPE) == true)
		{
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_CHATINPUTBOX);

			PlayBuffer(SOUND_CLICK01);

			return false;
		}
	}

	return true;
}

bool SEASON3B::CNewUIChatInputBox::Update()
{
	if(m_pChatInputBox->HaveFocus() && GetRelatedWnd() != m_pChatInputBox->GetHandle())
	{
		SetRelatedWnd(m_pChatInputBox->GetHandle());
	}
	if(m_pWhsprIDInputBox->HaveFocus() && GetRelatedWnd() != m_pWhsprIDInputBox->GetHandle())
	{
		SetRelatedWnd(m_pWhsprIDInputBox->GetHandle());
	}
	if(!HaveFocus() && GetRelatedWnd() != g_hWnd)
	{
		SetRelatedWnd(g_hWnd);
	}

	if(IsVisible() == false)
	{
		return true;
	}
	
	m_pChatInputBox->DoAction();
	
	if(m_pWhsprIDInputBox->GetState() == UISTATE_NORMAL)
	{
		m_pWhsprIDInputBox->DoAction();
	}
	
	m_pChatInputBox->DoAction();
	
	if(m_pWhsprIDInputBox->GetState() == UISTATE_NORMAL)
	{
		m_pWhsprIDInputBox->DoAction();
	}

	return true;
}

bool SEASON3B::CNewUIChatInputBox::Render()
{
#if defined(__ANDROID__)
	const bool whisper_mode = (m_pWhsprIDInputBox != NULL && m_pWhsprIDInputBox->GetState() == UISTATE_NORMAL);
	const AndroidChatBar bar = ComputeAndroidChatBar(whisper_mode);
	if (m_pChatInputBox != NULL)
	{
		m_pChatInputBox->SetPosition(bar.input_x + 6, bar.input_y);
		m_pChatInputBox->SetSize(bar.input_w - 12, bar.input_h);
	}
	if (whisper_mode && m_pWhsprIDInputBox != NULL)
	{
		m_pWhsprIDInputBox->SetPosition(bar.whspr_x + 6, bar.whspr_y);
		m_pWhsprIDInputBox->SetSize(bar.whspr_w - 12, bar.whspr_h);
	}

	const int active_tab = whisper_mode ? 3
		: (m_iInputMsgType == INPUT_GUILD_MESSAGE ? 2
		: (m_iInputMsgType == INPUT_PARTY_MESSAGE ? 1 : 0));

	EnableAlphaTest();
	// Obsidian & Antique Gold outer bar
	DrawAndroidChatBordered(
		static_cast<float>(bar.x), static_cast<float>(bar.y),
		static_cast<float>(bar.w), static_cast<float>(bar.h),
		0.06f, 0.07f, 0.11f, 0.96f,
		0.84f, 0.66f, 0.25f, 0.98f,
		9.0f, 1.6f);

	// Mode tabs (GERAL / PARTY / GUILD / WHISPER)
	for (int t = 0; t < 4; ++t)
	{
		const bool sel = (t == active_tab);
		DrawAndroidChatBordered(
			static_cast<float>(bar.tab_x[t]), static_cast<float>(bar.tab_y),
			static_cast<float>(bar.tab_w), static_cast<float>(bar.tab_h),
			sel ? 0.28f : 0.10f, sel ? 0.22f : 0.12f, sel ? 0.08f : 0.18f, 0.96f,
			sel ? 0.96f : 0.50f, sel ? 0.78f : 0.42f, sel ? 0.30f : 0.22f, 0.94f,
			5.0f, 1.1f);
	}

	// Whisper target input well
	if (whisper_mode)
	{
		DrawAndroidChatBordered(
			static_cast<float>(bar.whspr_x), static_cast<float>(bar.whspr_y),
			static_cast<float>(bar.whspr_w), static_cast<float>(bar.whspr_h),
			0.04f, 0.04f, 0.08f, 0.95f,
			0.86f, 0.68f, 0.28f, 0.92f,
			6.0f, 1.1f);
	}

	// Dark recessed input well
	DrawAndroidChatBordered(
		static_cast<float>(bar.input_x), static_cast<float>(bar.input_y),
		static_cast<float>(bar.input_w), static_cast<float>(bar.input_h),
		0.02f, 0.03f, 0.05f, 0.95f,
		0.45f, 0.38f, 0.20f, 0.85f,
		6.0f, 1.1f);
	// Emerald ENVIAR button
	DrawAndroidChatBordered(
		static_cast<float>(bar.send_x), static_cast<float>(bar.send_y),
		static_cast<float>(bar.send_w), static_cast<float>(bar.send_h),
		0.14f, 0.50f, 0.26f, 0.96f,
		0.66f, 0.94f, 0.68f, 0.98f,
		6.0f, 1.2f);
	// Crimson X button
	DrawAndroidChatBordered(
		static_cast<float>(bar.close_x), static_cast<float>(bar.close_y),
		static_cast<float>(bar.close_w), static_cast<float>(bar.close_h),
		0.72f, 0.15f, 0.17f, 0.96f,
		1.00f, 0.86f, 0.46f, 0.98f,
		6.0f, 1.2f);
	EndRenderColor();

	if (whisper_mode && m_pWhsprIDInputBox != NULL)
	{
		m_pWhsprIDInputBox->Render();
	}
	if (m_pChatInputBox != NULL)
	{
		m_pChatInputBox->Render();
	}

	if (g_pRenderText != NULL)
	{
		g_pRenderText->SetBgColor(0);
		float tab_vh = 10.0f;
		HFONT tab_font = platform::mobile::GetScaledMobileFont(0.88f, &tab_vh);
		const char* kTabLabels[4] = { "GERAL", "PARTY", "GUILD", "WHISPER" };
		const int tab_ty = bar.tab_y + static_cast<int>((static_cast<float>(bar.tab_h) - tab_vh) * 0.5f);
		g_pRenderText->SetFont(tab_font);
		for (int t = 0; t < 4; ++t)
		{
			if (t == active_tab)
				g_pRenderText->SetTextColor(255, 232, 148, 255);
			else
				g_pRenderText->SetTextColor(195, 202, 218, 230);
			g_pRenderText->RenderText(bar.tab_x[t], tab_ty, kTabLabels[t], bar.tab_w, 0, RT3_SORT_CENTER);
		}

		float body_vh = 10.0f;
		HFONT body_font = platform::mobile::GetScaledMobileFont(0.95f, &body_vh);
		if (whisper_mode && m_pWhsprIDInputBox != NULL)
		{
			char whspr_buf[8] = { 0 };
			m_pWhsprIDInputBox->GetText(whspr_buf, sizeof(whspr_buf));
			if (whspr_buf[0] == '\0')
			{
				const int wy = bar.whspr_y + static_cast<int>((static_cast<float>(bar.whspr_h) - body_vh) * 0.5f);
				g_pRenderText->SetFont(body_font);
				g_pRenderText->SetTextColor(210, 185, 130, 220);
				g_pRenderText->RenderText(bar.whspr_x + 6, wy, "Nome...", bar.whspr_w - 12, 0, RT3_SORT_LEFT);
			}
		}
		if (m_pChatInputBox != NULL)
		{
			unicode::t_char preview_buf[8] = { 0 };
			m_pChatInputBox->GetText(preview_buf, 8);
			if (preview_buf[0] == 0)
			{
				const int py = bar.input_y + static_cast<int>((static_cast<float>(bar.input_h) - body_vh) * 0.5f);
				g_pRenderText->SetFont(body_font);
				g_pRenderText->SetTextColor(150, 158, 175, 220);
				g_pRenderText->RenderText(bar.input_x + 8, py, "Toque para digitar...", bar.input_w - 16, 0, RT3_SORT_LEFT);
			}
		}

		const int btn_y = bar.send_y + static_cast<int>((static_cast<float>(bar.send_h) - tab_vh) * 0.5f);
		g_pRenderText->SetFont(tab_font);
		g_pRenderText->SetTextColor(245, 255, 246, 255);
		g_pRenderText->RenderText(bar.send_x, btn_y, "ENVIAR", bar.send_w, 0, RT3_SORT_CENTER);
		g_pRenderText->SetTextColor(255, 246, 232, 255);
		g_pRenderText->RenderText(bar.close_x, btn_y, "X", bar.close_w, 0, RT3_SORT_CENTER);
		g_pRenderText->SetFont(g_hFont);
	}

	DisableAlphaBlend();
	return true;
#else
	EnableAlphaTest();
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

	RenderFrame();
	m_pChatInputBox->Render();
	m_pWhsprIDInputBox->Render();

	if(m_bWhisperSend == false)
	{
		char szWhisperID[32];
		m_pWhsprIDInputBox->GetText(szWhisperID, 32);
		g_pRenderText->SetTextColor(255, 255, 255, 100);
		g_pRenderText->RenderText(m_pWhsprIDInputBox->GetPosition_x(), m_pWhsprIDInputBox->GetPosition_y(), szWhisperID);

		EnableAlphaTest();
		glColor4f(0.5f, 0.2f, 0.2f, 0.2f);
		RenderColor(m_WndPos.x+2, m_WndPos.y+28, 61, 17);
		EndRenderColor();
	}
			
	DisableAlphaBlend();
	
	return true;
#endif
}

void SEASON3B::CNewUIChatInputBox::RenderButtonProcess(float x, float y, float w, float h, float su)
{
	float sv = 78.f;
	if (SEASON3B::CheckMouseIn((int)x, (int)y, (int)w, (int)h))
	{
		sv -= 38.f;

		if (MouseLButton)
		{
			sv -= 38.f;
		}
	}
	GWidescreen.RenderImageF(IMAGE_INPUTBOX_BACK, x, y, w, h, su, sv, 34.f, 34.f);
}

void SEASON3B::CNewUIChatInputBox::RenderButtonProcess(float x, float y, float w, float h, int Msgs, bool active)
{
	float sv = 38.f;
	if (SEASON3B::CheckMouseIn((int)x, (int)y, (int)w, (int)h))
	{
		if (MouseLButton)
		{
			sv -= 38.f;
		}
	}
	if (active)
	{
		sv = 76.f;
	}
	GWidescreen.RenderImageF(IMAGE_INPUTBOX_BACK, x, y, w, h, 2.f + (Msgs * 92.f), sv, 88.5f, 34.f);
}

bool SEASON3B::CNewUIChatInputBox::RenderFrame()
{
	float x = m_WndPos.x;
	float y = m_WndPos.y;
	float width = CHATBOX_WIDTH;
	float height = CHATBOX_HEIGHT;

	x = GetWindowsCX(254.f);

	glColor4f(0.f, 0.f, 0.f, 0.8f);

	RenderColor(x, y, 184.f, 16.f, 0.0, 0);

	RenderColor(x + 188.f, y, 46.f, 16.f, 0.0, 0);

	EndRenderColor();

	glColor4f(1.0, 1.0, 1.0, 1.0);

	EnableAlphaTest(true);

	RenderButtonProcess(x + 238, y, 16.f, 16.f, 646.f);

	if (m_ShowMenuChat)
	{
		int i;

		for (i = 0; i < 7; i++)
		{
			if (i >= 0 && i <= 1 || i > 3)
			{
				if (i >= 4 && i <= 6)
				{
					RenderButtonProcess(x + 256.f, y - ((i - 2) * 18.f) - 16.f, 40.f, 16.f, i, 0);
				}
				else
				{
					RenderButtonProcess(x + 256.f, y - (i * 18.f) - 16.f, 40.f, 16.f, i, 0);
				}
			}

			if (i == 6)
			{
				RenderButtonProcess(x + 256.f, y - ((i - 2) * 18.f) - 16.f, 40.f, 16.f, i, m_pNewUIChatLogWnd->m_ShowGuildMessage == 1);
			}
			else if (i == 5)
			{
				RenderButtonProcess(x + 256.f, y - ((i - 2) * 18.f) - 16.f, 40.f, 16.f, i, m_pNewUIChatLogWnd->m_ShowPartyMessage == 1);
			}
			else
			{
				if (i == 4)
				{
					RenderButtonProcess(x + 256.f, y - ((i - 2) * 18.f) - 16.f, 40.f, 16.f, i, m_pNewUIChatLogWnd->m_ShowWhisperMessage == 1);
				}
				//else if (i == 3)
				//{
				//	RenderButtonProcess(x + 256.f, y - (i * 18.f) - 16.f, 40.f, 16.f, i, m_pNewUIChatLogWnd->GetCurrentMsgType() == TYPE_GM_MESSAGE);
				//}
				else if (i == 1)
				{
					RenderButtonProcess(x + 256.f, y - (i * 18.f) - 16.f, 40.f, 16.f, i, m_pNewUIChatLogWnd->GetCurrentMsgType() == TYPE_SYSTEM_MESSAGE);
				}
				else if (i == 0)
				{
					RenderButtonProcess(x + 256.f, y - (i * 18.f) - 16.f, 40.f, 16.f, i, m_pNewUIChatLogWnd->m_ShowSystemMessage == 1);
				}
				else
				{
					//RenderButtonProcess(x + 256.f, y - (i * 18.f) - 16.f, 40.f, 16.f, i, false);
				}
			}
		}

		RenderButtonProcess(x + 256.f, y - (i * 18.f) + 24.f, 12.f, 12.f, 684.f);
		RenderButtonProcess(x + 270.f, y - (i * 18.f) + 24.f, 12.f, 12.f, 722.f);
		RenderButtonProcess(x + 284.f, y - (i * 18.f) + 24.f, 12.f, 12.f, 812.f);

	}
	return true;
}

float SEASON3B::CNewUIChatInputBox::GetLayerDepth() 
{
	return 6.2f; 
}

float SEASON3B::CNewUIChatInputBox::GetKeyEventOrder() 
{ 
	return 9.0f; 
}

void SEASON3B::CNewUIChatInputBox::OpenningProcess()
{
#if defined(__ANDROID__)
	const AndroidChatBar bar = ComputeAndroidChatBar();
	m_pChatInputBox->SetPosition(bar.input_x + 6, bar.input_y);
	m_pChatInputBox->SetSize(bar.input_w - 12, bar.input_h);
	m_pChatInputBox->SetText("");
	m_pChatInputBox->SetState(UISTATE_NORMAL);
	m_pWhsprIDInputBox->SetState(UISTATE_HIDE);
	m_pChatInputBox->GiveFocus();
#else
	m_pChatInputBox->GiveFocus();
	m_pChatInputBox->SetState(UISTATE_NORMAL);
	m_pChatInputBox->SetText("");

	if(m_bWhisperSend == true)
	{
		m_pWhsprIDInputBox->SetState(UISTATE_NORMAL);
	}
	else
	{
		m_pWhsprIDInputBox->SetState(UISTATE_HIDE);
	}
#endif
}

void SEASON3B::CNewUIChatInputBox::ClosingProcess()
{
	m_pNewUIChatLogWnd->HideFrame();

	m_pChatInputBox->SetState(UISTATE_HIDE);
	m_pWhsprIDInputBox->SetState(UISTATE_HIDE);
#if defined(__ANDROID__)
	platform::NotifyAndroidSoftKeyboard(false);
#endif

	SetFocus(g_hWnd);
}

void SEASON3B::CNewUIChatInputBox::GetChatText(type_string& strText)
{
	unicode::t_char szChatText[256];
	m_pChatInputBox->GetText(szChatText, 256);
	strText = szChatText;
}
void SEASON3B::CNewUIChatInputBox::GetWhsprID(type_string& strWhsprID)
{
	char szWhisperID[32];
	m_pWhsprIDInputBox->GetText(szWhisperID, 32);
	strWhsprID = szWhisperID;
}

void SEASON3B::CNewUIChatInputBox::SetWhsprID(const char* strWhsprID)
{
	m_pWhsprIDInputBox->SetText(strWhsprID);
}

void SEASON3B::CNewUIChatInputBox::SetTextPosition(int x, int y) 
{ 
	m_pChatInputBox->SetPosition(x, y); 
}

void SEASON3B::CNewUIChatInputBox::SetBuddyPosition(int x, int y) 
{ 
	m_pWhsprIDInputBox->SetPosition(x, y); 
}

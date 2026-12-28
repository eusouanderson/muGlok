// NewUICommandWindow.cpp: implementation of the CNewUICommandWindow class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Platform/RenderColorCompat.h"
#include "NewUICommandWindow.h"
#include "NewUISystem.h"
#include "wsclientinline.h"
#include "ZzzInterface.h"
#include "PersonalShopTitleImp.h"
#include "UIGuildInfo.h"
#include "ZzzAI.h"
#include "w_CursedTemple.h"
#include "DuelMgr.h"
#include "MapManager.h"
#include "NewUIPCPoint.h"
#if defined(__ANDROID__)
#include "Platform/RenderBackend.h"
#include "Platform/MobileControls/MobileHudOverlay.h"
#include "ZzzOpenglUtil.h"
#include "WideScreen.h"
#include <cstdio>
extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
namespace
{
	int FindNearbyCommandTargetIndex()
	{
		if (Hero == NULL) return -1;
		auto isValidPlayer = [](int idx) -> bool
		{
			if (idx < 0 || idx >= MAX_CHARACTERS_CLIENT) return false;
			CHARACTER* c = &CharactersClient[idx];
			if (!c->Object.Live || c == Hero || c->Object.Kind != KIND_PLAYER) return false;
			if (!(c->Object.Type == MODEL_PLAYER || c->Change)) return false;
			const int dx = abs(c->PositionX - Hero->PositionX);
			const int dy = abs(c->PositionY - Hero->PositionY);
			return dx <= 4 && dy <= 4;
		};
		if (isValidPlayer(SelectedCharacter))
		{
			return SelectedCharacter;
		}
		int best = -1;
		int bestDist = 999;
		for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
		{
			if (!isValidPlayer(i)) continue;
			const int d = abs(CharactersClient[i].PositionX - Hero->PositionX)
				+ abs(CharactersClient[i].PositionY - Hero->PositionY);
			if (d < bestDist)
			{
				bestDist = d;
				best = i;
			}
		}
		return best;
	}
}
#endif

using namespace SEASON3B;

SEASON3B::CNewUICommandWindow::CNewUICommandWindow()
{
	m_pNewUIMng = NULL;
	m_Pos.x = m_Pos.y = 0;
	m_iCurSelectCommand = COMMAND_NONE;
	m_iCurMouseCursor = CURSOR_NORMAL;
	m_bSelectedChar = false;
	m_bCanCommand = false;
}

SEASON3B::CNewUICommandWindow::~CNewUICommandWindow()
{
	Release();
}

bool SEASON3B::CNewUICommandWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
	if( NULL == pNewUIMng )
		return false;
	
	m_pNewUIMng = pNewUIMng;
	m_pNewUIMng->AddUIObj( SEASON3B::INTERFACE_COMMAND, this );	
	
	SetPos(x, y);
	
	LoadImages();
	
	InitButtons();
	
	Show( false );
	
	return true;
}

void SEASON3B::CNewUICommandWindow::Release()
{
	UnloadImages();
	
	if(m_pNewUIMng)
	{
		m_pNewUIMng->RemoveUIObj( this );
		m_pNewUIMng = NULL;
	}
}

void SEASON3B::CNewUICommandWindow::InitButtons( )
{
	unicode::t_char szText[256] = {NULL, };
	unicode::_sprintf( szText, GlobalText[927], "D");
	
	m_BtnExit.ChangeButtonImgState( true, IMAGE_COMMAND_BASE_WINDOW_BTN_EXIT );
	m_BtnExit.ChangeButtonInfo( m_Pos.x+13, m_Pos.y+392, 36, 29 );		
	m_BtnExit.ChangeToolTipText( szText, true );
	
	for(int i=COMMAND_TRADE ; i<COMMAND_END ; i++)
	{
		m_BtnCommand[i].ChangeButtonImgState( true, IMAGE_COMMAND_BTN, true );
		m_BtnCommand[i].ChangeButtonInfo( m_Pos.x+(COMMAND_WINDOW_WIDTH/2-108/2), (m_Pos.y+33)+((i-1)*(29+COMMAND_BTN_INTERVAL_SIZE)), 108, 29 );
	}

	m_BtnCommand[COMMAND_TRADE].ChangeText( GlobalText[943] );
	m_BtnCommand[COMMAND_PURCHASE].ChangeText(GlobalText[1124] );
	m_BtnCommand[COMMAND_PARTY].ChangeText( GlobalText[944] );
	m_BtnCommand[COMMAND_WHISPER].ChangeText( GlobalText[945] );
	m_BtnCommand[COMMAND_GUILD].ChangeText( GlobalText[946] );
	m_BtnCommand[COMMAND_GUILDUNION].ChangeText( GlobalText[1352] );
	m_BtnCommand[COMMAND_RIVAL].ChangeText( GlobalText[1321] );
	m_BtnCommand[COMMAND_RIVALOFF].ChangeText( GlobalText[1322] );
	m_BtnCommand[COMMAND_ADD_FRIEND].ChangeText( GlobalText[947] );
	m_BtnCommand[COMMAND_FOLLOW].ChangeText( GlobalText[948] );
	m_BtnCommand[COMMAND_BATTLE].ChangeText( GlobalText[949] );
#ifdef PC_POINT
	m_BtnCommand[COMMAND_PCBANG].ChangeText(GlobalText[2325]);
	m_BtnCommand[COMMAND_PCBANG].ChangeTextColor(RGBA(255, 128, 255, 255));
#endif
}

void SEASON3B::CNewUICommandWindow::OpenningProcess()
{	
	if( m_iCurSelectCommand != COMMAND_NONE )
		SetBtnState( m_iCurSelectCommand, false );
	
	m_iCurSelectCommand = COMMAND_NONE;
	m_iCurMouseCursor = CURSOR_NORMAL;
}

void SEASON3B::CNewUICommandWindow::ClosingProcess()
{
	if( m_iCurSelectCommand != COMMAND_NONE )
		SetBtnState( m_iCurSelectCommand, false );
	
	m_iCurSelectCommand = COMMAND_NONE;
	m_iCurMouseCursor = CURSOR_NORMAL;
}

bool SEASON3B::CNewUICommandWindow::BtnProcess()
{
	POINT ptExitBtn1 = { m_Pos.x+169, m_Pos.y+7 };
	
	if(SEASON3B::IsPress(VK_LBUTTON) && CheckMouseIn(ptExitBtn1.x, ptExitBtn1.y, 13, 12))
	{
		g_pNewUISystem->Hide(SEASON3B::INTERFACE_COMMAND);
		PlayBuffer(SOUND_CLICK01);
		return true;
	}
	
	if(m_BtnExit.UpdateMouseEvent() == true)
	{
		g_pNewUISystem->Hide(SEASON3B::INTERFACE_COMMAND);
		PlayBuffer(SOUND_CLICK01);
		return true;
	}
	
	for(int i=COMMAND_TRADE ; i<COMMAND_END ; i++)
	{
		if( m_BtnCommand[i].UpdateMouseEvent() == true )
		{
#ifdef PC_POINT
			if (i == COMMAND_PCBANG) { return CommandPCBangPoint(); }
#endif

			if( m_iCurSelectCommand != COMMAND_NONE )
				SetBtnState( m_iCurSelectCommand, false );

			if( g_CursedTemple->GetInterfaceState( static_cast<int>(SEASON3B::INTERFACE_COMMAND), i ) )
			{
				m_iCurSelectCommand = i;
				SetBtnState( m_iCurSelectCommand, true );
			}
		}
	}
	
	return false;
}

bool SEASON3B::CNewUICommandWindow::UpdateMouseEvent()
{
#if defined(__ANDROID__)
	{
		const float sw = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
		const float sh = static_cast<float>(GetWindowsY > 100.0f ? GetWindowsY : 480.0f);
		const float mw = (sw - 40.0f < 310.0f) ? (sw - 40.0f) : 310.0f;
		const float mh = 296.0f;
		const float mx0 = (sw - mw) * 0.5f;
		const float my0 = (sh - mh) * 0.5f;

		if (SEASON3B::IsPress(VK_LBUTTON) || MouseLButtonPush)
		{
			// Close X or bottom FECHAR
			if (CheckMouseIn(static_cast<int>(mx0 + mw - 38), static_cast<int>(my0 + 6), 30, 26)
				|| CheckMouseIn(static_cast<int>(mx0 + (mw - 110.0f) * 0.5f), static_cast<int>(my0 + mh - 36), 110, 28))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				g_pNewUISystem->Hide(SEASON3B::INTERFACE_COMMAND);
				return false;
			}

			// 2-column command grid
			const int totalCmds = COMMAND_END - COMMAND_TRADE;
			const float gap = 8.0f;
			const float col_w = (mw - 28.0f - gap) * 0.5f;
			const float btn_h = 28.0f;
			const float start_y = my0 + 58.0f;
			for (int idx = 0; idx < totalCmds; ++idx)
			{
				const int cmdId = COMMAND_TRADE + idx;
				const int col = idx % 2;
				const int row = idx / 2;
				const float bx = mx0 + 14.0f + static_cast<float>(col) * (col_w + gap);
				const float by = start_y + static_cast<float>(row) * (btn_h + 6.0f);
				if (CheckMouseIn(static_cast<int>(bx), static_cast<int>(by), static_cast<int>(col_w), static_cast<int>(btn_h)))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					const int targetIdx = FindNearbyCommandTargetIndex();
					if (targetIdx >= 0)
					{
						CHARACTER* targetCha = &CharactersClient[targetIdx];
						switch (cmdId)
						{
						case COMMAND_TRADE: CommandTrade(targetCha); break;
						case COMMAND_PURCHASE: CommandPurchase(targetCha); break;
						case COMMAND_PARTY: CommandParty(targetCha->Key); break;
						case COMMAND_WHISPER: CommandWhisper(targetCha); break;
						case COMMAND_GUILD: CommandGuild(targetCha); break;
						case COMMAND_GUILDUNION: CommandGuildUnion(targetCha); break;
						case COMMAND_RIVAL: CommandGuildRival(targetCha); break;
						case COMMAND_RIVALOFF: CommandCancelGuildRival(targetCha); break;
						case COMMAND_ADD_FRIEND: CommandAddFriend(targetCha); break;
						case COMMAND_FOLLOW: CommandFollow(targetIdx); break;
						case COMMAND_BATTLE: CommandDual(targetCha); break;
						default: break;
						}
						m_iCurSelectCommand = COMMAND_NONE;
						g_pNewUISystem->Hide(SEASON3B::INTERFACE_COMMAND);
					}
					else
					{
						m_iCurSelectCommand = cmdId;
						g_pChatListBox->AddText("", "Aproxime-se de um jogador para usar este comando.", SEASON3B::TYPE_SYSTEM_MESSAGE);
					}
					return false;
				}
			}

			if (!CheckMouseIn(static_cast<int>(mx0), static_cast<int>(my0), static_cast<int>(mw), static_cast<int>(mh)))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				g_pNewUISystem->Hide(SEASON3B::INTERFACE_COMMAND);
				return false;
			}
		}
		return false;
	}
#endif
	if( true == BtnProcess() )
		return false;
	
	if( CheckMouseIn(m_Pos.x, m_Pos.y, COMMAND_WINDOW_WIDTH, COMMAND_WINDOW_HEIGHT) )
	{
		SetMouseCursor( CURSOR_NORMAL );
		return false;
	}
	else
	{
		if( m_iCurSelectCommand != COMMAND_NONE )
			SetMouseCursor( CURSOR_IDSELECT );
	}
	
	return true;
}

bool SEASON3B::CNewUICommandWindow::UpdateKeyEvent()
{
	if(g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_COMMAND) == true)
	{
		if(SEASON3B::IsPress(VK_ESCAPE) == true)
		{
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_COMMAND);
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
	}
	return true;
}

bool SEASON3B::CNewUICommandWindow::Update()
{
	if( IsVisible() )
	{	
		SelectCommand( );
		RunCommand( );
	}	
	
	return true;
}

bool SEASON3B::CNewUICommandWindow::Render()
{
#if defined(__ANDROID__)
	{
		const float sw = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
		const float sh = static_cast<float>(GetWindowsY > 100.0f ? GetWindowsY : 480.0f);
		const float mw = (sw - 40.0f < 310.0f) ? (sw - 40.0f) : 310.0f;
		const float mh = 296.0f;
		const float mx0 = (sw - mw) * 0.5f;
		const float my0 = (sh - mh) * 0.5f;

		auto drawBox = [](float x, float y, float w, float h,
			float fr, float fg, float fb, float fa,
			float br, float bg, float bb, float ba, float r)
		{
			const float rx = (g_fScreenRate_x > 0.01f) ? g_fScreenRate_x : 1.0f;
			const float ry = (g_fScreenRate_y > 0.01f) ? g_fScreenRate_y : 1.0f;
			const float px_r = r * ((rx < ry) ? rx : ry);
			platform::GetRenderBackend().SetCurrentColor(br, bg, bb, ba);
			RenderColorRadius(x - 1.4f, y - 1.4f, w + 2.8f, h + 2.8f, 0.0f, 0, px_r + 1.4f);
			platform::GetRenderBackend().SetCurrentColor(fr, fg, fb, fa);
			RenderColorRadius(x, y, w, h, 0.0f, 0, px_r);
		};

		const int targetIdx = FindNearbyCommandTargetIndex();
		const int totalCmds = COMMAND_END - COMMAND_TRADE;
		const float gap = 8.0f;
		const float col_w = (mw - 28.0f - gap) * 0.5f;
		const float btn_h = 28.0f;
		const float start_y = my0 + 58.0f;

		EnableAlphaTest();
		platform::GetRenderBackend().SetCurrentColor(0.0f, 0.0f, 0.0f, 0.48f);
		RenderColorRadius(0.0f, 0.0f, sw, sh, 0.0f, 0, 0.0f);
		drawBox(mx0, my0, mw, mh, 0.06f, 0.07f, 0.11f, 0.96f, 0.84f, 0.66f, 0.25f, 0.98f, 10.0f);
		drawBox(mx0 + mw - 38.0f, my0 + 6.0f, 30.0f, 26.0f, 0.72f, 0.15f, 0.17f, 0.96f, 1.0f, 0.86f, 0.46f, 0.96f, 6.0f);

		for (int idx = 0; idx < totalCmds; ++idx)
		{
			const int cmdId = COMMAND_TRADE + idx;
			const int col = idx % 2;
			const int row = idx / 2;
			const float bx = mx0 + 14.0f + static_cast<float>(col) * (col_w + gap);
			const float by = start_y + static_cast<float>(row) * (btn_h + 6.0f);
			const bool sel = (m_iCurSelectCommand == cmdId);
			drawBox(bx, by, col_w, btn_h,
				sel ? 0.28f : 0.11f, sel ? 0.22f : 0.14f, sel ? 0.08f : 0.20f, 0.95f,
				sel ? 0.98f : 0.66f, sel ? 0.82f : 0.52f, sel ? 0.34f : 0.24f, 0.88f, 6.0f);
		}
		drawBox(mx0 + (mw - 110.0f) * 0.5f, my0 + mh - 36.0f, 110.0f, 28.0f, 0.72f, 0.15f, 0.17f, 0.96f, 1.0f, 0.86f, 0.46f, 0.96f, 6.0f);
		EndRenderColor();

		if (g_pRenderText != NULL)
		{
			float title_vh = 11.0f;
			float body_vh = 10.0f;
			HFONT title_font = platform::mobile::GetScaledMobileFont(1.02f, &title_vh);
			HFONT body_font = platform::mobile::GetScaledMobileFont(0.92f, &body_vh);
			g_pRenderText->SetBgColor(0);

			g_pRenderText->SetFont(title_font);
			g_pRenderText->SetTextColor(246, 206, 110, 255);
			g_pRenderText->RenderText(static_cast<int>(mx0 + 14), static_cast<int>(my0 + 10), "COMANDOS (CMD)", static_cast<int>(mw - 60), 0, RT3_SORT_LEFT);
			g_pRenderText->SetTextColor(255, 245, 230, 255);
			g_pRenderText->RenderText(static_cast<int>(mx0 + mw - 38), static_cast<int>(my0 + 12), "X", 30, 0, RT3_SORT_CENTER);

			g_pRenderText->SetFont(body_font);
			char target_buf[96];
			if (targetIdx >= 0)
			{
				std::snprintf(target_buf, sizeof(target_buf), "Alvo proximo: %s", CharactersClient[targetIdx].ID);
				g_pRenderText->SetTextColor(145, 240, 165, 255);
			}
			else
			{
				std::snprintf(target_buf, sizeof(target_buf), "Nenhum jogador proximo (aproxime-se)");
				g_pRenderText->SetTextColor(220, 175, 130, 255);
			}
			g_pRenderText->RenderText(static_cast<int>(mx0 + 14), static_cast<int>(my0 + 36), target_buf, static_cast<int>(mw - 28), 0, RT3_SORT_LEFT);

			const char* kCmdNames[] = {
				"Trade", "Comprar", "Party", "Whisper",
				"Guild", "Alianca", "Rival", "Cancelar Rival",
				"Add Amigo", "Seguir", "Duelo", "PC Point"
			};
			for (int idx = 0; idx < totalCmds; ++idx)
			{
				const int col = idx % 2;
				const int row = idx / 2;
				const float bx = mx0 + 14.0f + static_cast<float>(col) * (col_w + gap);
				const float by = start_y + static_cast<float>(row) * (btn_h + 6.0f);
				const char* lbl = (idx < static_cast<int>(sizeof(kCmdNames) / sizeof(kCmdNames[0]))) ? kCmdNames[idx] : "CMD";
				g_pRenderText->SetTextColor(245, 242, 232, 255);
				g_pRenderText->RenderText(static_cast<int>(bx), static_cast<int>(by + (btn_h - body_vh) * 0.5f), lbl, static_cast<int>(col_w), 0, RT3_SORT_CENTER);
			}

			g_pRenderText->SetTextColor(255, 245, 230, 255);
			g_pRenderText->RenderText(static_cast<int>(mx0 + (mw - 110.0f) * 0.5f), static_cast<int>(my0 + mh - 36.0f + (28.0f - body_vh) * 0.5f), "FECHAR", 110, 0, RT3_SORT_CENTER);
			g_pRenderText->SetFont(g_hFont);
		}
		DisableAlphaBlend();
		return true;
	}
#endif
	EnableAlphaTest();
	glColor4f(1.f, 1.f, 1.f, 1.f);
	
	g_pRenderText->SetFont( g_hFont );
	g_pRenderText->SetTextColor( 255, 255, 255, 255 );
	g_pRenderText->SetBgColor( 0, 0, 0, 0 );	
	
	// Base Window
	RenderBaseWindow( );

#ifdef PC_POINT
	if (!Hero->SafeZone)
	{
		m_BtnCommand[COMMAND_PCBANG].Lock();
		m_BtnCommand[COMMAND_PCBANG].ChangeTextColor(RGBA(128, 64, 128, 255));
	}
	else
	{
		m_BtnCommand[COMMAND_PCBANG].UnLock();
		m_BtnCommand[COMMAND_PCBANG].ChangeTextColor(RGBA(255, 128, 255, 255));
	}
#endif

	for(int i=COMMAND_TRADE ; i<COMMAND_END ; i++)
	{	
		m_BtnCommand[i].SetFont( g_hFont );	
		if( m_iCurSelectCommand != COMMAND_NONE )
			m_BtnCommand[m_iCurSelectCommand].SetFont( g_hFontBold );
		
		m_BtnCommand[i].Render( );
	}
	
	g_pRenderText->SetFont( g_hFontBold );
	g_pRenderText->RenderText(m_Pos.x+60, m_Pos.y+12, GlobalText[938], 72, 0, RT3_SORT_CENTER);
	
	if( (m_iCurMouseCursor == CURSOR_IDSELECT) && (m_bSelectedChar == true) )

    {
        CHARACTER* c = &CharactersClient[SelectedCharacter];
        if ( c!=NULL && c->Object.Kind==KIND_PLAYER && c!=Hero && (c->Object.Type==MODEL_PLAYER || c->Change ) )
        {
            int Width=128;int Height=32;int x=(float)MouseX+5;int y=(float)MouseY+5;
			RenderBitmap( BITMAP_COMMAND_WINDOW_BEGIN, x, y, Width, Height);
			
			g_pRenderText->SetFont( g_hFontBig );

			if( m_bCanCommand )
			{
				g_pRenderText->SetTextColor(255, 255, 255, 255);
			}
			else
			{
				g_pRenderText->SetTextColor(255, 0, 0, 255);
			}
			g_pRenderText->SetBgColor(20, 20, 20, 0);
			g_pRenderText->RenderText(MouseX+5+64, MouseY+12, c->ID, 0, 0, RT3_WRITE_CENTER);
			
			g_pRenderText->SetFont( g_hFont );
        }
	}

	m_BtnExit.Render( );
	DisableAlphaBlend();
	return true;
}

void SEASON3B::CNewUICommandWindow::RenderBaseWindow( )
{
	RenderImage(IMAGE_COMMAND_BASE_WINDOW_BACK, m_Pos.x, m_Pos.y, float(COMMAND_WINDOW_WIDTH), float(COMMAND_WINDOW_HEIGHT));
	RenderImage(IMAGE_COMMAND_BASE_WINDOW_TOP, m_Pos.x, m_Pos.y, float(COMMAND_WINDOW_WIDTH), 64.f);
	RenderImage(IMAGE_COMMAND_BASE_WINDOW_LEFT, m_Pos.x, m_Pos.y+64.f, 21.f, float(COMMAND_WINDOW_HEIGHT)-64.f-45.f);
	RenderImage(IMAGE_COMMAND_BASE_WINDOW_RIGHT, m_Pos.x+float(COMMAND_WINDOW_WIDTH)-21.f, m_Pos.y+64.f, 21.f, float(COMMAND_WINDOW_HEIGHT)-64.f-45.f);
	RenderImage(IMAGE_COMMAND_BASE_WINDOW_BOTTOM, m_Pos.x, m_Pos.y+float(COMMAND_WINDOW_HEIGHT)-45.f, float(COMMAND_WINDOW_WIDTH), 45.f);
}

void SEASON3B::CNewUICommandWindow::SetPos(int x, int y)
{
	m_Pos.x = x;
	m_Pos.y = y;
	
	m_BtnExit.ChangeButtonInfo( m_Pos.x+13, m_Pos.y+392, 36, 29 );	
	for(int i=COMMAND_TRADE ; i<COMMAND_END ; i++)
	{
		m_BtnCommand[i].ChangeButtonInfo( m_Pos.x+(COMMAND_WINDOW_WIDTH/2-108/2), (m_Pos.y+33)+((i-1)*(29+COMMAND_BTN_INTERVAL_SIZE)), 108, 29 );
	}
}

float SEASON3B::CNewUICommandWindow::GetLayerDepth()
{
	return 4.6f;
}

void SEASON3B::CNewUICommandWindow::RunCommand()
{ 
	if( MouseLButtonPush && m_iCurMouseCursor != CURSOR_IDSELECT )
		SetMouseCursor( CURSOR_PUSH );
	
	if ( m_iCurSelectCommand == COMMAND_NONE)
		return;

	int Selectindex = -1;
	CHARACTER* pSelectedCha = NULL;
	int distX, distY;
	m_bSelectedChar = false;
	m_bCanCommand = false;
	
	if( SelectedCharacter >= 0)
	{
		pSelectedCha = &CharactersClient[SelectedCharacter];
		m_bSelectedChar = true;
		if( pSelectedCha!=NULL ) 
		{
			distX = abs((pSelectedCha->PositionX) - (Hero->PositionX));
			distY = abs((pSelectedCha->PositionY) - (Hero->PositionY));
			if ( pSelectedCha->Object.Kind==KIND_PLAYER && pSelectedCha!=Hero && (pSelectedCha->Object.Type==MODEL_PLAYER||pSelectedCha->Change) && ( distX<=MAX_DISTANCE_TILE && distY<=MAX_DISTANCE_TILE ) )
			{
				if( (pSelectedCha->Object.SubType != MODEL_XMAS_EVENT_CHA_DEER)	&& (pSelectedCha->Object.SubType != MODEL_XMAS_EVENT_CHA_SNOWMAN) && (pSelectedCha->Object.SubType != MODEL_XMAS_EVENT_CHA_SSANTA))
				{
					Selectindex = SelectedCharacter;
					m_bCanCommand = true;
				}
			}
		}
	}
	
	if ( MouseRButtonPush )
    {		
		MouseRButtonPush = false;
        MouseRButton     = false; 
		
		SetMouseCursor( CURSOR_NORMAL );	
		
		if( Selectindex >= 0 )
		{	
			switch( m_iCurSelectCommand )
			{
				
			case COMMAND_TRADE:
				{
					CommandTrade( pSelectedCha );
				}break;
				
			case COMMAND_PURCHASE:
				{
					CommandPurchase( pSelectedCha );
				}break;
					
			case COMMAND_PARTY:
				{
					CommandParty( pSelectedCha->Key );	
				}break;
				
			case COMMAND_WHISPER:
				{
					CommandWhisper( pSelectedCha );
				}break;
				
			case COMMAND_GUILD:
				{
					CommandGuild( pSelectedCha );
				}break;

			case COMMAND_GUILDUNION:
				{
					CommandGuildUnion( pSelectedCha );
				}break;
				
			case COMMAND_RIVAL:
				{
					CommandGuildRival( pSelectedCha );
				}break;
				
			case COMMAND_RIVALOFF:
				{
					CommandCancelGuildRival( pSelectedCha );
				}break;
				
			case COMMAND_ADD_FRIEND:
				{
					CommandAddFriend( pSelectedCha );
				}break;
				
			case COMMAND_FOLLOW:
				{	
					CommandFollow(Selectindex);
				}break;
				
			case COMMAND_BATTLE:
				{	
					CommandDual( pSelectedCha );
				}break;	

#ifdef PC_POINT
			case COMMAND_PCBANG:
				{
					CommandPCBangPoint();
				}break;
#endif
			}
		}
		if( m_iCurSelectCommand != COMMAND_NONE )
			SetBtnState( m_iCurSelectCommand, false );
		m_iCurSelectCommand = COMMAND_NONE;
		
	}
}

void SEASON3B::CNewUICommandWindow::SetBtnState(int iBtnType, bool bStateDown)
{
	if(bStateDown)
	{
		m_BtnCommand[iBtnType].UnRegisterButtonState();
		m_BtnCommand[iBtnType].RegisterButtonState(BUTTON_STATE_UP, IMAGE_COMMAND_BTN, 2);
		m_BtnCommand[iBtnType].RegisterButtonState(BUTTON_STATE_OVER, IMAGE_COMMAND_BTN, 2);
		m_BtnCommand[iBtnType].RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_COMMAND_BTN, 2);
		m_BtnCommand[iBtnType].ChangeImgIndex(IMAGE_COMMAND_BTN, 2);	
	}
	else
	{
		m_BtnCommand[iBtnType].UnRegisterButtonState();
		m_BtnCommand[iBtnType].RegisterButtonState(BUTTON_STATE_UP, IMAGE_COMMAND_BTN, 0);
		m_BtnCommand[iBtnType].RegisterButtonState(BUTTON_STATE_OVER, IMAGE_COMMAND_BTN, 1);
		m_BtnCommand[iBtnType].RegisterButtonState(BUTTON_STATE_DOWN, IMAGE_COMMAND_BTN, 2);
		m_BtnCommand[iBtnType].ChangeImgIndex(IMAGE_COMMAND_BTN, 0);
	}	
}

void SEASON3B::CNewUICommandWindow::SelectCommand()
{
	
}

int SEASON3B::CNewUICommandWindow::GetCurCommandType()
{
	return m_iCurSelectCommand;
}

void SEASON3B::CNewUICommandWindow::SetMouseCursor( int iCursorType )
{
	m_iCurMouseCursor = iCursorType;
}

int SEASON3B::CNewUICommandWindow::GetMouseCursor()
{
	return m_iCurMouseCursor;
}

void SEASON3B::CNewUICommandWindow::LoadImages()
{
	LoadBitmap( "Interface\\newui_msgbox_back.jpg", IMAGE_COMMAND_BASE_WINDOW_BACK, GL_LINEAR );
	LoadBitmap( "Interface\\newui_item_back01.tga", IMAGE_COMMAND_BASE_WINDOW_TOP, GL_LINEAR );
	LoadBitmap( "Interface\\newui_item_back02-L.tga", IMAGE_COMMAND_BASE_WINDOW_LEFT, GL_LINEAR );
	LoadBitmap( "Interface\\newui_item_back02-R.tga", IMAGE_COMMAND_BASE_WINDOW_RIGHT, GL_LINEAR );
	LoadBitmap( "Interface\\newui_item_back03.tga", IMAGE_COMMAND_BASE_WINDOW_BOTTOM, GL_LINEAR );
	LoadBitmap( "Interface\\newui_exit_00.tga", IMAGE_COMMAND_BASE_WINDOW_BTN_EXIT, GL_LINEAR );
	LoadBitmap( "Interface\\newui_btn_empty.tga", IMAGE_COMMAND_BTN, GL_LINEAR );
	LoadBitmap( "Interface\\newui_cursorid_wnd.jpg", IMAGE_COMMAND_SELECTID_BG, GL_LINEAR );
}

void SEASON3B::CNewUICommandWindow::UnloadImages()
{
	DeleteBitmap( IMAGE_COMMAND_BASE_WINDOW_BACK );
	DeleteBitmap( IMAGE_COMMAND_BASE_WINDOW_TOP );
	DeleteBitmap( IMAGE_COMMAND_BASE_WINDOW_LEFT );
	DeleteBitmap( IMAGE_COMMAND_BASE_WINDOW_RIGHT );
	DeleteBitmap( IMAGE_COMMAND_BASE_WINDOW_BOTTOM );
	DeleteBitmap( IMAGE_COMMAND_BASE_WINDOW_BTN_EXIT );
	DeleteBitmap( IMAGE_COMMAND_BTN );
	DeleteBitmap( IMAGE_COMMAND_SELECTID_BG );
}

bool SEASON3B::CNewUICommandWindow::CommandTrade(CHARACTER* pSelectedCha)
{
	if(pSelectedCha == NULL)
		return false;

	int level = CharacterAttribute->Level;
	
	if( level < TRADELIMITLEVEL )
	{
		g_pChatListBox->AddText("", GlobalText[478], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	if(IsShopInViewport(pSelectedCha)) 
	{
		g_pChatListBox->AddText("", GlobalText[493], SEASON3B::TYPE_ERROR_MESSAGE);
		return false;
	}
		
	SendRequestTrade ( pSelectedCha->Key , 0);

	return true;
}

bool SEASON3B::CNewUICommandWindow::CommandTradeX(CHARACTER* pSelectedCha)
{
	if (pSelectedCha == NULL)
		return false;

	int level = CharacterAttribute->Level;

	if (level < TRADELIMITLEVEL)
	{
		g_pChatListBox->AddText("", GlobalText[478], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	if (IsShopInViewport(pSelectedCha))
	{
		g_pChatListBox->AddText("", GlobalText[493], SEASON3B::TYPE_ERROR_MESSAGE);
		return false;
	}

	SendRequestTrade(pSelectedCha->Key, 0);

	return true;
}

bool SEASON3B::CNewUICommandWindow::CommandPurchase(CHARACTER* pSelectedCha)
{
	if(pSelectedCha == NULL)
		return false;

	SendRequestOpenPersonalShop(pSelectedCha->Key, pSelectedCha->ID);

	return true;
}

bool SEASON3B::CNewUICommandWindow::CommandParty(SHORT iChaKey)
{
	if( PartyNumber>0 && strcmp( Party[0].Name, Hero->ID )!=NULL )
	{
		g_pChatListBox->AddText("", GlobalText[257], SEASON3B::TYPE_ERROR_MESSAGE);
		return false;
	}
	
	SendRequestParty(iChaKey);
	
	return true;
}

bool SEASON3B::CNewUICommandWindow::CommandWhisper(CHARACTER* pSelectedCha)
{
	g_pChatInputBox->SetWhsprID(pSelectedCha->ID);

	return true;
}

bool SEASON3B::CNewUICommandWindow::CommandGuild(CHARACTER* pSelectedChar)
{
	if( Hero->GuildStatus != G_NONE )
	{
		g_pChatListBox->AddText("", GlobalText[255], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	if( (pSelectedChar->GuildMarkIndex < 0) || (pSelectedChar->GuildStatus != G_MASTER && pSelectedChar->GuildStatus != G_SUB_MASTER) )
	{
		g_pChatListBox->AddText("", GlobalText[507], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	
	SendRequestGuild( pSelectedChar->Key );

	return true;
}

bool SEASON3B::CNewUICommandWindow::CommandGuildUnion(CHARACTER* pSelectedCha)
{
	if( Hero->GuildStatus != G_MASTER )
	{
		g_pChatListBox->AddText("", GlobalText[1320], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	if( pSelectedCha->GuildStatus == G_NONE )
	{
		g_pChatListBox->AddText("", GlobalText[1385], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	if( pSelectedCha->GuildStatus != G_MASTER && pSelectedCha->GuildStatus != G_SUB_MASTER)
	{
		g_pChatListBox->AddText("", GlobalText[507], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}	
	if( pSelectedCha->GuildStatus == G_MASTER )
	{
		SendRequestGuildRelationShip( 0x01, 0x01, HIBYTE(pSelectedCha->Key), LOBYTE(pSelectedCha->Key) );
		return true;
	}

	return false;
}

bool SEASON3B::CNewUICommandWindow::CommandGuildRival(CHARACTER* pSelectedCha)
{
	if( Hero->GuildStatus != G_MASTER )
	{
		g_pChatListBox->AddText("", GlobalText[1320], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	
	if( pSelectedCha->GuildStatus != G_MASTER && pSelectedCha->GuildStatus != G_SUB_MASTER)
	{
		g_pChatListBox->AddText("", GlobalText[507], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	
	SendRequestGuildRelationShip( 0x02, 0x01, HIBYTE(pSelectedCha->Key), LOBYTE(pSelectedCha->Key) );
	
	return true;
}

bool SEASON3B::CNewUICommandWindow::CommandCancelGuildRival(CHARACTER* pSelectedCha)
{
	if( Hero->GuildStatus != G_MASTER )
	{
		g_pChatListBox->AddText("", GlobalText[1320], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}
	if( pSelectedCha->GuildStatus != G_MASTER && pSelectedCha->GuildStatus != G_SUB_MASTER)
	{
		g_pChatListBox->AddText("", GlobalText[507], SEASON3B::TYPE_SYSTEM_MESSAGE);
		return false;
	}

	SetAction( &Hero->Object, PLAYER_RESPECT1 );
	SendRequestAction( AT_RESPECT1, ((BYTE)((Hero->Object.Angle[2]+22.5f)/360.f*8.f+1.f)%8) );
	SendRequestGuildRelationShip( 0x02, 0x02, HIBYTE(pSelectedCha->Key), LOBYTE(pSelectedCha->Key) );
	
	return true;
}

bool SEASON3B::CNewUICommandWindow::CommandAddFriend(CHARACTER* pSelectedCha)
{
	if ( g_pWindowMgr->IsServerEnable() == TRUE )
	{
		SendRequestAddFriend(pSelectedCha->ID);
		return true;
	}

	return false;
}

bool SEASON3B::CNewUICommandWindow::CommandFollow(int iSelectedChaIndex)
{
	if(iSelectedChaIndex < 0)
	{
		return false;
	}

	g_iFollowCharacter = iSelectedChaIndex;
	
	return true;
}

int SEASON3B::CNewUICommandWindow::CommandDual(CHARACTER* pSelectedCha)
{
	int iLevel = CharacterAttribute->Level;
	if(iLevel < 30)
	{
		char szError[48] = "";
		sprintf(szError, GlobalText[2704], 30);
		g_pChatListBox->AddText("", szError, SEASON3B::TYPE_ERROR_MESSAGE);				
		return 3;
	}
	else if (gMapManager.WorldActive >= WD_65DOPPLEGANGER1 && gMapManager.WorldActive <= WD_68DOPPLEGANGER4)
	{
		g_pChatListBox->AddText("", GlobalText[2866], SEASON3B::TYPE_ERROR_MESSAGE);
		return 3;
	}
	else if (gMapManager.WorldActive == WD_79UNITEDMARKETPLACE)
	{
		g_pChatListBox->AddText("", GlobalText[3063], SEASON3B::TYPE_ERROR_MESSAGE);
		return 3;
	}
	else if ( !g_DuelMgr.IsDuelEnabled() )
	{
		SendRequestDuelStart ( pSelectedCha->Key, pSelectedCha->ID );
		return 1;
	}
	else if ( g_DuelMgr.IsDuelEnabled() && g_DuelMgr.IsDuelPlayer(pSelectedCha, DUEL_ENEMY))
	{
		SendRequestDuelEnd ();
		return 2;
	}
	else
	{
		g_pChatListBox->AddText("", GlobalText[915], SEASON3B::TYPE_ERROR_MESSAGE);
		return 3;
	}
	return 0;
}

bool SEASON3B::CNewUICommandWindow::CommandPCBangPoint()
{
	PlayBuffer(SOUND_CLICK01);
	PlayBuffer(SOUND_INTERFACE01);
	MouseUpdateTime = 0;
	MouseUpdateTimeMax = 6;

	SendRequestPCRoomPointShopOpen();
	return true;
}

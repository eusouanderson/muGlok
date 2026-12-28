//////////////////////////////////////////////////////////////////////
// NewUIMoveCommandWindow.cpp: implementation of the CNewUIMoveCommandWindow class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "NewUIMoveCommandWindow.h"
#include "NewUISystem.h"
#include "ZzzInterface.h"
#include "wsclientinline.h"
#include "ChangeRingManager.h"
#include "KeyGenerater.h"
#include "Local.h"
#include "ServerListManager.h"
#include "ZzzOpenData.h"
#include "MapManager.h"
#include "CharacterManager.h"
#include "CustomWing.h"
#include "Platform/RenderColorCompat.h"
#if defined(__ANDROID__)
#include "Platform/RenderBackend.h"
#include "Platform/MobileControls/MobileHudOverlay.h"
#include "ZzzOpenglUtil.h"
#include "WideScreen.h"
#include <cstdio>
extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
#endif

using namespace SEASON3B;

namespace 
{
	const int MapNameCount = 6;

	const std::string MapName[MapNameCount] = 
	{
		"Lorencia",
		"Noria",
		"Elbeland",
		"Dungeon",
		"Devias",
		"LostTower",
	};

	const bool IsLuckySeal( const std::string& name )
	{
		if( name.size() != 0 ) {
			for( int i = 0; i < MapNameCount; ++i)  {
				if( name == MapName[i]) 
				{
					return true;
				}
			}
		}
		return false;
	}

#if defined(__ANDROID__)
	constexpr int kAndroidMoveRowsPerPage = 10;

	struct AndroidMoveModal
	{
		int x, y, w, h;
		int header_h;
		int col_header_y;
		int list_y;
		int row_h;
		int close_x, close_y, close_w, close_h;
		int footer_y;
		int prev_x, prev_w, prev_h;
		int next_x, next_w, next_h;
		int foot_close_x, foot_close_w, foot_close_h;
	};

	AndroidMoveModal ComputeAndroidMoveModal()
	{
		const int win_w = (GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX;
		int panel_w = win_w - 180;
		if (panel_w < 300) panel_w = 300;
		if (panel_w > 380) panel_w = 380;
		const int panel_h = 376;

		AndroidMoveModal m;
		m.w = panel_w;
		m.h = panel_h;
		m.x = (win_w - panel_w) / 2;
		m.y = 26;
		m.header_h = 36;
		m.col_header_y = m.y + 40;
		m.list_y = m.y + 58;
		m.row_h = 26;
		m.close_w = 32;
		m.close_h = 26;
		m.close_x = m.x + m.w - m.close_w - 8;
		m.close_y = m.y + 5;
		m.footer_y = m.y + m.h - 38;
		m.prev_w = 86;
		m.prev_h = 28;
		m.prev_x = m.x + 12;
		m.next_w = 86;
		m.next_h = 28;
		m.next_x = m.x + m.w - m.next_w - 12;
		m.foot_close_w = 86;
		m.foot_close_h = 28;
		m.foot_close_x = m.x + (m.w - m.foot_close_w) / 2;
		return m;
	}

	void DrawAndroidMovePanel(float x, float y, float w, float h, float r, float g, float b, float a, float virtual_radius)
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

	void DrawAndroidMoveBordered(
		float x, float y, float w, float h,
		float fr, float fg, float fb, float fa,
		float br, float bg, float bb, float ba,
		float radius, float pad = 1.4f)
	{
		DrawAndroidMovePanel(x - pad, y - pad, w + pad * 2.0f, h + pad * 2.0f, br, bg, bb, ba, radius + pad);
		DrawAndroidMovePanel(x, y, w, h, fr, fg, fb, fa, radius);
	}
#endif
};

CNewUIMoveCommandWindow::CNewUIMoveCommandWindow()
{
	m_pNewUIMng = NULL;
	m_Pos.x = m_Pos.y = 0;

	memset( &m_StartUISubjectName, 0, sizeof(POINT) );
	memset( &m_StartMapNamePos, 0, sizeof(POINT) );
	memset( &m_MapNameUISize, 0, sizeof(POINT) );
	memset(&m_StrifePos, 0, sizeof(POINT));
	memset( &m_MapNamePos, 0, sizeof(POINT) );
	memset( &m_ReqLevelPos, 0, sizeof(POINT) );
	memset( &m_ReqZenPos, 0, sizeof(POINT) );
	m_iSelectedMapName = -1;

	memset( &m_ScrollBarPos, 0, sizeof(POINT) );
	memset( &m_ScrollBtnStartPos, 0, sizeof(POINT) );
	memset( &m_ScrollBtnPos, 0, sizeof(POINT) );
	m_iScrollBarHeightPixel = 0;
	m_iRenderStartTextIndex = 0;
	m_iSelectedTextIndex = -1;
	m_iScrollBtnInterval = 0;
	m_iScrollBarMiddleNum = 0;
	m_iScrollBarMiddleRemainderPixel = 0;
	m_iNumPage = 0;
	m_iCurPage = 0;
	m_iMousePosY = 0;
	m_bScrollBtnActive = false;
	m_iScrollBtnMouseEvent = MOVECOMMAND_MOUSEBTN_NORMAL;
}

CNewUIMoveCommandWindow::~CNewUIMoveCommandWindow()
{
	Release();
}

bool SEASON3B::CNewUIMoveCommandWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
	if( NULL == pNewUIMng )
		return false;

	m_pNewUIMng = pNewUIMng;
	m_pNewUIMng->AddUIObj( SEASON3B::INTERFACE_MOVEMAP, this );

	SetPos(x, y);
	
	LoadImages();
	
	Show( false );
	
	return true;
}

void SEASON3B::CNewUIMoveCommandWindow::Release()
{
	UnloadImages();
	
	if(m_pNewUIMng)
	{
		m_pNewUIMng->RemoveUIObj( this );
		m_pNewUIMng = NULL;
	}
}

void SEASON3B::CNewUIMoveCommandWindow::SetPos(int x, int y)
{
	m_Pos.x = x;
	m_Pos.y = y;

	m_StrifePos.x = m_Pos.x + 20;
	switch( WindowWidth )
	{
	case 800:
		m_MapNameUISize.x = 200; m_MapNamePos.x = m_Pos.x + 69; m_ReqLevelPos.x = m_Pos.x + 129; m_ReqZenPos.x = m_Pos.x + 174;
		break;
	case 1024:
		m_MapNameUISize.x = 180; m_MapNamePos.x = m_Pos.x + 64; m_ReqLevelPos.x = m_Pos.x + 119; m_ReqZenPos.x = m_Pos.x + 159;
		break;
	case 1280:
		m_MapNameUISize.x = 160; m_MapNamePos.x = m_Pos.x + 59; m_ReqLevelPos.x = m_Pos.x + 104; m_ReqZenPos.x = m_Pos.x + 139;
		break;
	default:
		m_MapNameUISize.x = 160; m_MapNamePos.x = m_Pos.x + 59; m_ReqLevelPos.x = m_Pos.x + 104; m_ReqZenPos.x = m_Pos.x + 139;
		break;
	}

	m_MapNameUISize.x += 10;

	m_listMoveInfoData = CMoveCommandData::GetInstance()->GetMoveCommandDatalist();
	m_iRealFontHeight = FontHeight * GetWindowsX / WindowWidth + 2;

	m_MapNameUISize.y = 60 + (m_iRealFontHeight * MOVECOMMAND_MAX_RENDER_TEXTLINE);
	
	m_StartUISubjectName.x = m_Pos.x + m_MapNameUISize.x / 2;
	m_StartUISubjectName.y = m_Pos.y + 4;

	m_StartMapNamePos.x = m_Pos.x + 2;
	m_StartMapNamePos.y = m_Pos.y + 38;
	
	m_StrifePos.y = m_StartMapNamePos.y;

	m_MapNamePos.y = m_StartMapNamePos.y;
	m_ReqLevelPos.y = m_StartMapNamePos.y;
	m_ReqZenPos.y = m_StartMapNamePos.y;
	m_ScrollBarPos.x = m_Pos.x + m_MapNameUISize.x - 14;
	m_ScrollBarPos.y = m_Pos.y + m_StartMapNamePos.y - MOVECOMMAND_SCROLLBAR_TOP_HEIGHT;
	
	m_ScrollBtnStartPos.x = m_ScrollBarPos.x - (MOVECOMMAND_SCROLLBTN_WIDTH/2 - MOVECOMMAND_SCROLLBAR_TOP_WIDTH/2);
	m_ScrollBtnStartPos.y = m_ScrollBarPos.y;
	m_ScrollBtnPos.x = m_ScrollBtnStartPos.x;
	m_ScrollBtnPos.y = m_ScrollBtnStartPos.y;

	m_iScrollBarHeightPixel = MOVECOMMAND_MAX_RENDER_TEXTLINE * m_iRealFontHeight;
	
	m_iScrollBarMiddleNum = (m_iScrollBarHeightPixel-(MOVECOMMAND_SCROLLBAR_TOP_HEIGHT*2))/MOVECOMMAND_SCROLLBAR_MIDDLE_HEIGHT;
	m_iScrollBarMiddleRemainderPixel = (m_iScrollBarHeightPixel-(MOVECOMMAND_SCROLLBAR_TOP_HEIGHT*2))%MOVECOMMAND_SCROLLBAR_MIDDLE_HEIGHT;

	m_iNumPage = 1+(m_listMoveInfoData.size()/MOVECOMMAND_MAX_RENDER_TEXTLINE);
	
	m_iCurPage = 1;
	
	m_iTotalMoveScrBtnperStep = m_listMoveInfoData.size() - MOVECOMMAND_MAX_RENDER_TEXTLINE;
	m_iRemainMoveScrBtnperStep		= m_iTotalMoveScrBtnperStep;
	m_iTotalMoveScrBtnPixel			= m_iScrollBarHeightPixel-MOVECOMMAND_SCROLLBTN_HEIGHT;	
	m_iRemainMoveScrBtnPixel		= m_iTotalMoveScrBtnPixel;								
	m_iMinMoveScrBtnPixelperStep	= m_iTotalMoveScrBtnPixel/m_iTotalMoveScrBtnperStep;	
	m_iMaxMoveScrBtnPixelperStep	= m_iMinMoveScrBtnPixelperStep+1;						
	m_iTotalNumMaxMoveScrBtnperStep		= m_iTotalMoveScrBtnPixel-(m_iTotalMoveScrBtnperStep*m_iMinMoveScrBtnPixelperStep);		
	m_iTotalNumMinMoveScrBtnperStep		= m_iTotalMoveScrBtnperStep - m_iTotalNumMaxMoveScrBtnperStep;
	m_icurMoveScrBtnPixelperStep	= m_iMaxMoveScrBtnPixelperStep;
	m_iAcumMoveMouseScrollPixel = 0;

	if( m_iNumPage > 1 )
	{
		m_bScrollBtnActive = true;
	}

	m_iRenderStartTextIndex = 0;
	m_iRenderEndTextIndex = m_iRenderStartTextIndex+MOVECOMMAND_MAX_RENDER_TEXTLINE;

	if( m_iRenderEndTextIndex > (int)m_listMoveInfoData.size() )
	{
		m_iRenderEndTextIndex -= (m_iRenderEndTextIndex-m_listMoveInfoData.size());
	}
}

bool SEASON3B::CNewUIMoveCommandWindow::IsLuckySealBuff()
{
	if( g_isCharacterBuff((&Hero->Object), eBuff_Seal1)  
		|| g_isCharacterBuff((&Hero->Object), eBuff_Seal2)   
		|| g_isCharacterBuff((&Hero->Object), eBuff_Seal3)
		|| g_isCharacterBuff((&Hero->Object), eBuff_Seal4) 
		|| g_isCharacterBuff((&Hero->Object), eBuff_Seal_HpRecovery)
		|| g_isCharacterBuff((&Hero->Object), eBuff_Seal_MpRecovery)
		|| g_isCharacterBuff((&Hero->Object), eBuff_AscensionSealMaster)
		|| g_isCharacterBuff((&Hero->Object), eBuff_WealthSealMaster)
		|| g_isCharacterBuff((&Hero->Object), eBuff_NewWealthSeal)
		|| g_isCharacterBuff((&Hero->Object), eBuff_PartyExpBonus)
		)
	{
		return true;
	}
	return false;
}

bool SEASON3B::CNewUIMoveCommandWindow::IsMapMove( const std::string& src )
{
	if( Hero->Object.Kind == KIND_PLAYER 
		&& Hero->Object.Type == MODEL_PLAYER 
		&& Hero->Object.SubType == MODEL_GM_CHARACTER )
	{
		return true;
	}

	if( g_isCharacterBuff((&Hero->Object), eBuff_GMEffect) )
	{
		return true;
	}

	if( IsLuckySealBuff() == false ) {
		char lpszStr1[1024]; char* lpszStr2 = NULL;
		if(src.find( GlobalText[260] ) != std::string::npos) {
			std::string temp = GlobalText[260];
			temp += ' ';
			wsprintf( lpszStr1, src.c_str() );	
			lpszStr2 = strtok( lpszStr1, temp.c_str() );
			if( lpszStr2 == NULL ) return false;

			SettingCanMoveMap();
			std::list<CMoveCommandData::MOVEINFODATA*>::iterator li = m_listMoveInfoData.begin();
			for( int i=0; i<m_iRenderEndTextIndex ; i++, li++ ) {
				if(!strcmp( lpszStr2, (*li)->_ReqInfo.szMainMapName )) {
					if((*li)->_bCanMove == true ){
						return IsLuckySeal( (*li)->_ReqInfo.szSubMapName );
					}
				}
			}
			return false;
		}
		else if(src.find( "/move" ) != std::string::npos) {
			std::string temp = "/move";
			temp += ' ';
			wsprintf( lpszStr1, src.c_str() );	
			lpszStr2 = strtok( lpszStr1, temp.c_str() );
			if( lpszStr2 == NULL ) return false;
			
			SettingCanMoveMap();
			std::list<CMoveCommandData::MOVEINFODATA*>::iterator li = m_listMoveInfoData.begin();
			for( int i=0; i<m_iRenderEndTextIndex ; i++, li++ ) {
				if(!stricmp( lpszStr2, (*li)->_ReqInfo.szMainMapName )) {
					if((*li)->_bCanMove == true ){
						return IsLuckySeal( (*li)->_ReqInfo.szSubMapName );
					}
				}
			}
			return false;
		}
		else {
			return IsLuckySeal( src );
		}
	}
	return true;
}

void SEASON3B::CNewUIMoveCommandWindow::SetMoveCommandKey(DWORD dwKey)
{
	m_dwMoveCommandKey = dwKey;
}

DWORD SEASON3B::CNewUIMoveCommandWindow::GetMoveCommandKey()
{
	m_dwMoveCommandKey = g_KeyGenerater.GenerateKeyValue(m_dwMoveCommandKey);
	
	return m_dwMoveCommandKey;
}

void SEASON3B::CNewUIMoveCommandWindow::SetStrifeMap()
{
	std::list<CMoveCommandData::MOVEINFODATA*>::iterator li;

	if (!g_ServerListManager->IsNonPvP())
	{
		int anStrifeIndex[1] = { 42 };
		int i;
		for (li = m_listMoveInfoData.begin(); li != m_listMoveInfoData.end(); advance(li, 1))
		{
			(*li)->_bStrife = false;
			for (i = 0; i < 1; ++i)
			{
				if ((*li)->_ReqInfo.index == anStrifeIndex[i])
				{
					(*li)->_bStrife = true;
					break;
				}
			}
		}
	}
	else
	{
		for (li = m_listMoveInfoData.begin(); li != m_listMoveInfoData.end(); advance(li, 1))
			(*li)->_bStrife = false;
	}
}

void SEASON3B::CNewUIMoveCommandWindow::SettingCanMoveMap()
{
	int a = gMapManager.WorldActive;

	DWORD iZen;
	int iLevel, iReqLevel, iReqZen;

	std::list<CMoveCommandData::MOVEINFODATA*>::iterator li = m_listMoveInfoData.begin();
	for( int i=0 ; i<m_iRenderEndTextIndex ; i++, li++ )
	{
		if( li == m_listMoveInfoData.end() )
		{
			break;
		}
		if( i<m_iRenderStartTextIndex )
		{
			continue;
		}

		(*li)->_bCanMove = false;
		(*li)->_bSelected = false;

	//	if( i < m_iRenderEndTextIndex-1 )	continue;

		iLevel = CharacterAttribute->Level;
		iZen = CharacterMachine->Gold;
		iReqLevel = (*li)->_ReqInfo.iReqLevel;
		iReqZen = (*li)->_ReqInfo.iReqZen;

		if( ( gCharacterManager.GetBaseClass(CharacterAttribute->Class)==CLASS_DARK || gCharacterManager.GetBaseClass(CharacterAttribute->Class)==CLASS_DARK_LORD 
#ifdef PBG_ADD_NEWCHAR_MONK
				|| gCharacterManager.GetBaseClass(CharacterAttribute->Class)==CLASS_RAGEFIGHTER
#endif //PBG_ADD_NEWCHAR_MONK
			)
			&& (iReqLevel != 400) )
		{
			iReqLevel = int(float(iReqLevel)*2.f/3.f);
		}
		
		if( iLevel >= iReqLevel && (int)iZen >= iReqZen && (int)Hero->PK<PVP_MURDERER1)
		{
			ITEM* pEquipedRightRing = &CharacterMachine->Equipment[EQUIPMENT_RING_RIGHT];
			ITEM* pEquipedLeftRing = &CharacterMachine->Equipment[EQUIPMENT_RING_LEFT];
			ITEM* pEquipedHelper = &CharacterMachine->Equipment[EQUIPMENT_HELPER];
			ITEM* pEquipedWing = &CharacterMachine->Equipment[EQUIPMENT_WING];
			
			if(strcmp((*li)->_ReqInfo.szMainMapName,GlobalText[55])==0)
			{
				if ((pEquipedHelper->Type == ITEM_HELPER + 37
					|| pEquipedHelper->Type == ITEM_HELPER + 3
					|| pEquipedHelper->Type == ITEM_HELPER + 4
					|| pEquipedWing->Type == ITEM_HELPER + 30
					|| (pEquipedWing->Type >= ITEM_WING + 36 && pEquipedWing->Type <= ITEM_WING + 43 || gCustomWing.CheckCustomWingByItem(pEquipedWing->Type))
					|| (pEquipedWing->Type >= ITEM_WING && pEquipedWing->Type <= ITEM_WING + 6)
					|| (ITEM_WING + 130 <= pEquipedWing->Type && pEquipedWing->Type <= ITEM_WING + 134))
					&& !(pEquipedHelper->Type == ITEM_HELPER + 2)
					&& (g_ChangeRingMgr->CheckBanMoveIcarusMap(pEquipedRightRing->Type, pEquipedLeftRing->Type) == false))
				{
					(*li)->_bCanMove = true;
				}
				else
				{
					(*li)->_bCanMove = false;
				}
			}
			else if(strncmp((*li)->_ReqInfo.szMainMapName, GlobalText[37], 8)==0)
			{
				if(pEquipedHelper->Type == ITEM_HELPER+2 || pEquipedHelper->Type == ITEM_HELPER+3)
				{
					(*li)->_bCanMove = false;
				}
				else
				{
					(*li)->_bCanMove = true;
				}
			}
			else if( ( g_ServerListManager->IsNonPvP() == true ) && (strcmp((*li)->_ReqInfo.szMainMapName, GlobalText[2686]) == 0) )
			{
				(*li)->_bCanMove = false;
			}
			else
			{
				(*li)->_bCanMove = true;
			}	
		}

		if ((*li)->_bCanMove && (*li)->_bStrife && 0 == Hero->m_byGensInfluence)
			(*li)->_bCanMove = false;
	}
}

bool SEASON3B::CNewUIMoveCommandWindow::BtnProcess()
{
#if defined(__ANDROID__)
	SettingCanMoveMap();
	const AndroidMoveModal m = ComputeAndroidMoveModal();
	const int total_maps = static_cast<int>(m_listMoveInfoData.size());
	m_iNumPage = (total_maps + kAndroidMoveRowsPerPage - 1) / kAndroidMoveRowsPerPage;
	if (m_iNumPage < 1) m_iNumPage = 1;
	if (m_iCurPage < 1) m_iCurPage = 1;
	if (m_iCurPage > m_iNumPage) m_iCurPage = m_iNumPage;

	const bool tap_now = (MouseLButtonPush || SEASON3B::IsPress(VK_LBUTTON));
	if (!tap_now)
	{
		return false;
	}

	// Top-right X or footer FECHAR
	if (CheckMouseIn(m.close_x, m.close_y, m.close_w, m.close_h)
		|| CheckMouseIn(m.foot_close_x, m.footer_y, m.foot_close_w, m.foot_close_h))
	{
		MouseLButtonPush = false;
		MouseLButtonPop = false;
		g_pNewUISystem->Hide(SEASON3B::INTERFACE_MOVEMAP);
		PlayBuffer(SOUND_CLICK01);
		return true;
	}

	// Previous page
	if (CheckMouseIn(m.prev_x, m.footer_y, m.prev_w, m.prev_h))
	{
		MouseLButtonPush = false;
		MouseLButtonPop = false;
		if (m_iCurPage > 1)
		{
			--m_iCurPage;
			PlayBuffer(SOUND_CLICK01);
		}
		return true;
	}

	// Next page
	if (CheckMouseIn(m.next_x, m.footer_y, m.next_w, m.next_h))
	{
		MouseLButtonPush = false;
		MouseLButtonPop = false;
		if (m_iCurPage < m_iNumPage)
		{
			++m_iCurPage;
			PlayBuffer(SOUND_CLICK01);
		}
		return true;
	}

	// 1-tap map rows
	const int start_idx = (m_iCurPage - 1) * kAndroidMoveRowsPerPage;
	std::list<CMoveCommandData::MOVEINFODATA*>::iterator li = m_listMoveInfoData.begin();
	int idx = 0;
	int row = 0;
	for (; li != m_listMoveInfoData.end() && row < kAndroidMoveRowsPerPage; ++li, ++idx)
	{
		if (idx < start_idx)
		{
			continue;
		}
		const int row_y = m.list_y + row * m.row_h;
		if (CheckMouseIn(m.x + 12, row_y, m.w - 24, m.row_h - 3))
		{
			MouseLButtonPush = false;
			MouseLButtonPop = false;
			if ((*li)->_bCanMove)
			{
				if (IsTheMapInDifferentServer(gMapManager.WorldActive, (*li)->_ReqInfo.index))
				{
					SaveOptions();
				}
				SendRequestMoveMap(g_pMoveCommandWindow->GetMoveCommandKey(), (*li)->_ReqInfo.index);
				g_pNewUISystem->Hide(SEASON3B::INTERFACE_MOVEMAP);
				PlayBuffer(SOUND_CLICK01);
			}
			return true;
		}
		++row;
	}

	// Swallow taps inside modal so world click doesn't trigger
	if (CheckMouseIn(m.x, m.y, m.w, m.h))
	{
		MouseLButtonPush = false;
		MouseLButtonPop = false;
		return true;
	}
	return false;
#else
	int iX, iY;

	if( CheckMouseIn( m_ScrollBtnPos.x, m_ScrollBtnPos.y, MOVECOMMAND_SCROLLBTN_WIDTH, MOVECOMMAND_SCROLLBTN_HEIGHT ))
	{	
		if(IsPress(VK_LBUTTON))
		{
			m_iScrollBtnMouseEvent = MOVECOMMAND_MOUSEBTN_CLICKED;
			m_iMousePosY = MouseY;
			m_iAcumMoveMouseScrollPixel = 0;
		}	
	}

	if(IsRelease(VK_LBUTTON))
	{
 		m_iScrollBtnMouseEvent = MOVECOMMAND_MOUSEBTN_NORMAL;
		m_iAcumMoveMouseScrollPixel = 0;
	}
	
//	if( CheckMouseIn( 0, m_ScrollBarPos.y, 640, m_iTotalMoveScrBtnPixel) )
//	{
		if( m_iScrollBtnMouseEvent == MOVECOMMAND_MOUSEBTN_CLICKED && m_icurMoveScrBtnPixelperStep > 0 )
		{
			//MoveScrollBtn(MouseY-m_iMousePosY);
			int iMoveValue = MouseY-m_iMousePosY;
				
			if( iMoveValue < 0 )
			{
				if( MouseY <= m_ScrollBtnPos.y+(MOVECOMMAND_SCROLLBTN_HEIGHT/2))
				{
					if( -(iMoveValue) > (m_iTotalMoveScrBtnPixel-m_iRemainMoveScrBtnPixel) )
					{
						iMoveValue = -(m_iTotalMoveScrBtnPixel-m_iRemainMoveScrBtnPixel);
					}
					ScrollUp(-iMoveValue);
				}
			}
			else if( iMoveValue > 0 )
			{
				if( MouseY >= m_ScrollBtnPos.y+(MOVECOMMAND_SCROLLBTN_HEIGHT/2))
				{
					if( iMoveValue > m_iRemainMoveScrBtnPixel )
					{
						iMoveValue = m_iRemainMoveScrBtnPixel;
					}
					ScrollDown(iMoveValue);
				}
			}
			m_iMousePosY = MouseY;	
			//UpdateScrolling();
		}
//	}
// 	else
// 	{
// 		m_iScrollBtnMouseEvent = MOVECOMMAND_MOUSEBTN_NORMAL;
// 		m_iAcumMoveMouseScrollPixel = 0;
// 	}
	if( CheckMouseIn( m_Pos.x, m_Pos.y, m_MapNameUISize.x, m_MapNameUISize.y ) && IsPress(VK_LBUTTON))
	{
		SEASON3B::CNewUIInventoryCtrl::BackupPickedItem();
	}

	SettingCanMoveMap();

	if( CheckMouseIn( m_Pos.x, m_Pos.y, m_MapNameUISize.x, m_MapNameUISize.y ) )
	{
		if( m_icurMoveScrBtnPixelperStep > 0 )
		{
			if( MouseWheel > 0 )
			{
				ScrollUp(m_icurMoveScrBtnPixelperStep);
			}
			else if( MouseWheel < 0 )
			{
				ScrollDown(m_icurMoveScrBtnPixelperStep);
			}
		}
		MouseWheel = 0;

		std::list<CMoveCommandData::MOVEINFODATA*>::iterator li = m_listMoveInfoData.begin();
		int iCurRenderTextIndex = 0;
		for( int i=0; i<m_iRenderEndTextIndex ; i++, li++ )
		{
			if( li == m_listMoveInfoData.end() )
			{
				break;
			}

			if( i<m_iRenderStartTextIndex )
			{
				continue;
			}
			iX = m_StartMapNamePos.x;
			iY = m_StartMapNamePos.y + ( m_iRealFontHeight * iCurRenderTextIndex );
			if( CheckMouseIn( iX, iY, m_MapNameUISize.x-22, m_iRealFontHeight ) )
			{
				if( (*li)->_bCanMove == true )
				{
					(*li)->_bSelected = true;
					
					if( SEASON3B::IsRelease(VK_LBUTTON) )
					{
						if (IsTheMapInDifferentServer(gMapManager.WorldActive, (*li)->_ReqInfo.index))
						{
							SaveOptions();
						}
						SendRequestMoveMap(g_pMoveCommandWindow->GetMoveCommandKey(), (*li)->_ReqInfo.index);

						g_pNewUISystem->Hide( SEASON3B::INTERFACE_MOVEMAP );
						return true;	
					}
				}	
			}

			iCurRenderTextIndex++;
			
			if( SEASON3B::IsRelease(VK_LBUTTON)  && CheckMouseIn( 3, m_MapNameUISize.y-m_iRealFontHeight-6, m_MapNameUISize.x-5, m_iRealFontHeight ))
			{
				g_pNewUISystem->Hide( SEASON3B::INTERFACE_MOVEMAP );
				return true;
			}
		}
	}
	return false;
#endif
}

bool SEASON3B::CNewUIMoveCommandWindow::UpdateMouseEvent()
{
	if( true == BtnProcess() )
		return false;

#if defined(__ANDROID__)
	return false;
#else
	if( m_iScrollBtnMouseEvent == MOVECOMMAND_MOUSEBTN_CLICKED )
		return false;
	
	if( CheckMouseIn( m_Pos.x, m_Pos.y, m_MapNameUISize.x, m_MapNameUISize.y ) )
		return false;

	return true;
#endif
}

bool SEASON3B::CNewUIMoveCommandWindow::UpdateKeyEvent()
{
	if( IsVisible() )
	{
		if(SEASON3B::IsPress(VK_ESCAPE) == true)
		{
			Show( false );
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
	}
	return true;
}

bool SEASON3B::CNewUIMoveCommandWindow::Update()
{
	if( !IsVisible() )
	{
		return true;
	}

	UpdateScrolling();

 	return true;
}

void SEASON3B::CNewUIMoveCommandWindow::ScrollUp(int iMoveValue)
{
	if( m_iRemainMoveScrBtnperStep < m_iTotalMoveScrBtnperStep )
	{
		int iMovePixel = 0;
		m_iAcumMoveMouseScrollPixel -= iMoveValue;
		if( (-m_iAcumMoveMouseScrollPixel) < m_icurMoveScrBtnPixelperStep )
		{
			return;
		}
		else
		{
			//m_iAcumMoveMouseScrollPixel = 0;
			RecursiveCalcScroll(m_iAcumMoveMouseScrollPixel, &iMovePixel, false);

			g_ConsoleDebug->Write(MCD_NORMAL, "m_ScrollBtnPos.y : (%d)", m_ScrollBtnPos.y);
			
			m_ScrollBtnPos.y += iMovePixel;
			m_iAcumMoveMouseScrollPixel -= iMovePixel;

			g_ConsoleDebug->Write(MCD_NORMAL, "m_ScrollBtnPos.y : (%d)", m_ScrollBtnPos.y);	
			g_ConsoleDebug->Write(MCD_NORMAL, "iMoveValue : (%d)", -iMoveValue);
			g_ConsoleDebug->Write(MCD_NORMAL, "m_iRemainMoveScrBtnPixel : (%d)", m_iRemainMoveScrBtnPixel);
			g_ConsoleDebug->Write(MCD_NORMAL, "m_icurMoveScrBtnPixelperStep : (%d)", m_icurMoveScrBtnPixelperStep);
			g_ConsoleDebug->Write(MCD_NORMAL, "m_iRemainMoveScrBtnperStep : (%d)", m_iRemainMoveScrBtnperStep);
			g_ConsoleDebug->Write(MCD_NORMAL, "m_iAcumMoveMouseScrollPixel : (%d)", m_iAcumMoveMouseScrollPixel);		
		}
	}
}

void SEASON3B::CNewUIMoveCommandWindow::ScrollDown(int iMoveValue)
{
	if( m_iRemainMoveScrBtnperStep > 0 )
	{
		int iMovePixel = 0;
		m_iAcumMoveMouseScrollPixel += iMoveValue;
		if( m_iAcumMoveMouseScrollPixel < m_icurMoveScrBtnPixelperStep )
		{
			return;
		}
		else
		{	
			RecursiveCalcScroll(m_iAcumMoveMouseScrollPixel, &iMovePixel, true);

			g_ConsoleDebug->Write(MCD_NORMAL, "m_ScrollBtnPos.y : (%d)", m_ScrollBtnPos.y);	

			m_iAcumMoveMouseScrollPixel -= iMovePixel;
			m_ScrollBtnPos.y += iMovePixel;

			g_ConsoleDebug->Write(MCD_NORMAL, "m_ScrollBtnPos.y : (%d)", m_ScrollBtnPos.y);	
			g_ConsoleDebug->Write(MCD_NORMAL, "iMoveValue : (%d)", iMoveValue);
			g_ConsoleDebug->Write(MCD_NORMAL, "m_iRemainMoveScrBtnPixel : (%d)", m_iRemainMoveScrBtnPixel);
			g_ConsoleDebug->Write(MCD_NORMAL, "m_icurMoveScrBtnPixelperStep : (%d)", m_icurMoveScrBtnPixelperStep);
			g_ConsoleDebug->Write(MCD_NORMAL, "m_iRemainMoveScrBtnperStep : (%d)", m_iRemainMoveScrBtnperStep);
			g_ConsoleDebug->Write(MCD_NORMAL, "m_iAcumMoveMouseScrollPixel : (%d)", m_iAcumMoveMouseScrollPixel);
			
		}
	}
}

void SEASON3B::CNewUIMoveCommandWindow::RecursiveCalcScroll(IN int piScrollValue, OUT int* piMovePixel, bool bSign /* = true */)
{
	if( bSign == true )
	{ // DownScroll
		if( m_iRemainMoveScrBtnperStep > 0)
		{	

			m_iRemainMoveScrBtnperStep--;
			m_iRemainMoveScrBtnPixel -= m_icurMoveScrBtnPixelperStep;
			piScrollValue -= m_icurMoveScrBtnPixelperStep;
			(*piMovePixel) += m_icurMoveScrBtnPixelperStep;

			if( m_iRemainMoveScrBtnperStep > m_iTotalNumMinMoveScrBtnperStep )
			{
				m_icurMoveScrBtnPixelperStep = m_iMaxMoveScrBtnPixelperStep;
			}
			else 
			{
				m_icurMoveScrBtnPixelperStep = m_iMinMoveScrBtnPixelperStep;
			}

			if( piScrollValue >= m_icurMoveScrBtnPixelperStep )
			{
				RecursiveCalcScroll(piScrollValue, piMovePixel, bSign);
			}
		}
		else
		{
			(*piMovePixel) = piScrollValue;
		}
	}
	else
	{ // UpScroll
		if( m_iRemainMoveScrBtnperStep < m_iTotalMoveScrBtnperStep )
		{		
			m_iRemainMoveScrBtnperStep++;
			m_iRemainMoveScrBtnPixel += m_icurMoveScrBtnPixelperStep;
			piScrollValue += m_icurMoveScrBtnPixelperStep;
			(*piMovePixel) -= m_icurMoveScrBtnPixelperStep;

			if( m_iRemainMoveScrBtnperStep >= m_iTotalNumMinMoveScrBtnperStep)
			{
				m_icurMoveScrBtnPixelperStep = m_iMaxMoveScrBtnPixelperStep;
			}
			else 
			{
				m_icurMoveScrBtnPixelperStep = m_iMinMoveScrBtnPixelperStep;
			}

			if( (-piScrollValue) >= m_icurMoveScrBtnPixelperStep )
			{
				RecursiveCalcScroll(piScrollValue, piMovePixel, bSign);
			}
		}
		else
		{
			(*piMovePixel) = piScrollValue;
		}
	}

	return;
}


void SEASON3B::CNewUIMoveCommandWindow::UpdateScrolling()
{
	m_iRenderStartTextIndex = m_iTotalMoveScrBtnperStep - m_iRemainMoveScrBtnperStep;

	m_iRenderEndTextIndex = m_iRenderStartTextIndex + MOVECOMMAND_MAX_RENDER_TEXTLINE;
	
	if( m_iRenderEndTextIndex > (int)m_listMoveInfoData.size() )
	{
		m_iRenderEndTextIndex -= (m_iRenderEndTextIndex-m_listMoveInfoData.size());
	}
}

void SEASON3B::CNewUIMoveCommandWindow::RenderFrame()
{
	glColor4f(0.0f, 0.0f, 0.0f, 0.8f);
	
	RenderColor((float)m_Pos.x, (float)m_Pos.y, (float)m_MapNameUISize.x, (float)m_MapNameUISize.y);

	glColor4f ( 0.6f, 0.f, 0.f, 1.f );

	RenderColor( m_StartMapNamePos.x, m_MapNameUISize.y-m_iRealFontHeight-6, m_MapNameUISize.x-5, m_iRealFontHeight );

	glColor4f ( 1.f, 1.f, 1.f, 1.f );
	EnableAlphaTest();

	RenderImage(IMAGE_MOVECOMMAND_SCROLL_TOP, m_ScrollBarPos.x, m_ScrollBarPos.y, MOVECOMMAND_SCROLLBAR_TOP_WIDTH, MOVECOMMAND_SCROLLBAR_TOP_HEIGHT );		// TOP
	
	int icntText = 0;
	for( int i=0 ; i<m_iScrollBarMiddleNum ; i++ )
	{
		icntText = i;
		RenderImage(IMAGE_MOVECOMMAND_SCROLL_MIDDLE, m_ScrollBarPos.x, 
			m_ScrollBarPos.y+MOVECOMMAND_SCROLLBAR_TOP_HEIGHT+(i*MOVECOMMAND_SCROLLBAR_MIDDLE_HEIGHT),
			MOVECOMMAND_SCROLLBAR_TOP_WIDTH, MOVECOMMAND_SCROLLBAR_MIDDLE_HEIGHT );	// MIDDLE
	}
	if( m_iScrollBarMiddleRemainderPixel > 0 )
	{
		RenderImage(IMAGE_MOVECOMMAND_SCROLL_MIDDLE, m_ScrollBarPos.x, 
			m_ScrollBarPos.y+MOVECOMMAND_SCROLLBAR_TOP_HEIGHT+(icntText*MOVECOMMAND_SCROLLBAR_MIDDLE_HEIGHT),
			MOVECOMMAND_SCROLLBAR_TOP_WIDTH, m_iScrollBarMiddleRemainderPixel );	// MIDDLE ³ª¸ÓÁö
	}

	RenderImage(IMAGE_MOVECOMMAND_SCROLL_BOTTOM, m_ScrollBarPos.x, m_ScrollBarPos.y+m_iScrollBarHeightPixel-MOVECOMMAND_SCROLLBAR_TOP_HEIGHT,
					MOVECOMMAND_SCROLLBAR_TOP_WIDTH, MOVECOMMAND_SCROLLBAR_TOP_HEIGHT );		// BOTTOM

	if( m_bScrollBtnActive == true )
	{
		if (m_iScrollBtnMouseEvent == MOVECOMMAND_MOUSEBTN_CLICKED) 
		{
			glColor4f(0.7f, 0.7f, 0.7f, 1.0f);
		}
		RenderImage(IMAGE_MOVECOMMAND_SCROLLBAR_ON, m_ScrollBtnPos.x, m_ScrollBtnPos.y, 
			MOVECOMMAND_SCROLLBTN_WIDTH, MOVECOMMAND_SCROLLBTN_HEIGHT);
	}
	else
	{
		RenderImage(IMAGE_MOVECOMMAND_SCROLLBAR_OFF, m_ScrollBtnPos.x, m_ScrollBtnPos.y, 
			MOVECOMMAND_SCROLLBTN_WIDTH, MOVECOMMAND_SCROLLBTN_HEIGHT);
	}

	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);


	g_pRenderText->SetFont(g_hFontBold);
	g_pRenderText->SetBgColor(0);
	g_pRenderText->SetTextColor(255, 204, 26, 255);
	g_pRenderText->RenderText(m_StartUISubjectName.x, m_StartUISubjectName.y, GlobalText[933], 0 ,0, RT3_WRITE_CENTER);
	g_pRenderText->SetFont(g_hFont);
	g_pRenderText->SetTextColor(127, 178, 255, 255);
	g_pRenderText->RenderText(m_StrifePos.x, m_StartUISubjectName.y+20, GlobalText[2988], 0 ,0, RT3_WRITE_CENTER);
	g_pRenderText->RenderText(m_MapNamePos.x, m_StartUISubjectName.y+20, GlobalText[934], 0 ,0, RT3_WRITE_CENTER);
	g_pRenderText->RenderText(m_ReqLevelPos.x, m_StartUISubjectName.y+20, GlobalText[935], 0 ,0, RT3_WRITE_CENTER);
	g_pRenderText->RenderText(m_ReqZenPos.x, m_StartUISubjectName.y+20, GlobalText[936], 0 ,0, RT3_WRITE_CENTER);
}

bool SEASON3B::CNewUIMoveCommandWindow::Render()
{
#if defined(__ANDROID__)
	SettingCanMoveMap();
	const AndroidMoveModal m = ComputeAndroidMoveModal();
	const int total_maps = static_cast<int>(m_listMoveInfoData.size());
	m_iNumPage = (total_maps + kAndroidMoveRowsPerPage - 1) / kAndroidMoveRowsPerPage;
	if (m_iNumPage < 1) m_iNumPage = 1;
	if (m_iCurPage < 1) m_iCurPage = 1;
	if (m_iCurPage > m_iNumPage) m_iCurPage = m_iNumPage;

	EnableAlphaTest();

	// Subtle dim backdrop + Obsidian & Antique Gold modal frame
	const float full_w = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
	const float full_h = static_cast<float>(GetWindowsY > 100.0f ? GetWindowsY : 480.0f);
	DrawAndroidMovePanel(0.0f, 0.0f, full_w, full_h, 0.0f, 0.0f, 0.0f, 0.45f, 0.0f);
	DrawAndroidMoveBordered(
		static_cast<float>(m.x), static_cast<float>(m.y),
		static_cast<float>(m.w), static_cast<float>(m.h),
		0.06f, 0.07f, 0.11f, 0.96f,
		0.84f, 0.66f, 0.25f, 0.98f,
		10.0f, 1.8f);

	// Header divider
	DrawAndroidMovePanel(
		static_cast<float>(m.x + 12), static_cast<float>(m.y + m.header_h),
		static_cast<float>(m.w - 24), 1.0f,
		0.84f, 0.66f, 0.25f, 0.55f, 0.0f);

	// Top-right X button
	DrawAndroidMoveBordered(
		static_cast<float>(m.close_x), static_cast<float>(m.close_y),
		static_cast<float>(m.close_w), static_cast<float>(m.close_h),
		0.72f, 0.15f, 0.17f, 0.96f,
		1.00f, 0.86f, 0.46f, 0.96f,
		6.0f, 1.2f);

	// Map rows background cards
	const int start_idx = (m_iCurPage - 1) * kAndroidMoveRowsPerPage;
	std::list<CMoveCommandData::MOVEINFODATA*>::iterator li = m_listMoveInfoData.begin();
	int idx = 0;
	int row = 0;
	for (; li != m_listMoveInfoData.end() && row < kAndroidMoveRowsPerPage; ++li, ++idx)
	{
		if (idx < start_idx)
		{
			continue;
		}
		const float row_y = static_cast<float>(m.list_y + row * m.row_h);
		const bool can_move = (*li)->_bCanMove;
		if (can_move)
		{
			DrawAndroidMoveBordered(
				static_cast<float>(m.x + 12), row_y,
				static_cast<float>(m.w - 24), static_cast<float>(m.row_h - 3),
				0.11f, 0.14f, 0.20f, 0.92f,
				0.62f, 0.50f, 0.22f, 0.72f,
				5.0f, 1.0f);
		}
		else
		{
			DrawAndroidMoveBordered(
				static_cast<float>(m.x + 12), row_y,
				static_cast<float>(m.w - 24), static_cast<float>(m.row_h - 3),
				0.15f, 0.08f, 0.09f, 0.78f,
				0.42f, 0.18f, 0.18f, 0.55f,
				5.0f, 1.0f);
		}
		++row;
	}

	// Footer buttons: < ANT | FECHAR | PROX >
	const bool has_prev = (m_iCurPage > 1);
	const bool has_next = (m_iCurPage < m_iNumPage);
	DrawAndroidMoveBordered(
		static_cast<float>(m.prev_x), static_cast<float>(m.footer_y),
		static_cast<float>(m.prev_w), static_cast<float>(m.prev_h),
		has_prev ? 0.14f : 0.09f, has_prev ? 0.17f : 0.10f, has_prev ? 0.24f : 0.13f, has_prev ? 0.96f : 0.55f,
		has_prev ? 0.84f : 0.40f, has_prev ? 0.66f : 0.35f, has_prev ? 0.25f : 0.20f, 0.90f,
		6.0f, 1.2f);
	DrawAndroidMoveBordered(
		static_cast<float>(m.foot_close_x), static_cast<float>(m.footer_y),
		static_cast<float>(m.foot_close_w), static_cast<float>(m.foot_close_h),
		0.72f, 0.15f, 0.17f, 0.96f,
		1.00f, 0.86f, 0.46f, 0.98f,
		6.0f, 1.2f);
	DrawAndroidMoveBordered(
		static_cast<float>(m.next_x), static_cast<float>(m.footer_y),
		static_cast<float>(m.next_w), static_cast<float>(m.next_h),
		has_next ? 0.14f : 0.09f, has_next ? 0.17f : 0.10f, has_next ? 0.24f : 0.13f, has_next ? 0.96f : 0.55f,
		has_next ? 0.84f : 0.40f, has_next ? 0.66f : 0.35f, has_next ? 0.25f : 0.20f, 0.90f,
		6.0f, 1.2f);

	EndRenderColor();

	if (g_pRenderText != NULL)
	{
		g_pRenderText->SetBgColor(0);

		float title_vh = 11.0f;
		float body_vh = 10.0f;
		HFONT title_font = platform::mobile::GetScaledMobileFont(1.05f, &title_vh);
		HFONT body_font = platform::mobile::GetScaledMobileFont(0.95f, &body_vh);

		// Title + page indicator
		char title_buf[64];
		std::snprintf(title_buf, sizeof(title_buf), "MOVER MAPA  (%d/%d)", m_iCurPage, m_iNumPage);
		g_pRenderText->SetFont(title_font);
		g_pRenderText->SetTextColor(246, 206, 110, 255);
		g_pRenderText->RenderText(m.x + 12, m.y + 11, title_buf, m.w - 60, 0, RT3_SORT_LEFT);
		g_pRenderText->SetTextColor(255, 245, 230, 255);
		g_pRenderText->RenderText(m.close_x, m.close_y + 6, "X", m.close_w, 0, RT3_SORT_CENTER);

		// Column headers
		const int name_x = m.x + 20;
		const int name_w = m.w - 150;
		const int lvl_x = m.x + m.w - 128;
		const int lvl_w = 50;
		const int zen_x = m.x + m.w - 76;
		const int zen_w = 60;
		g_pRenderText->SetFont(body_font);
		g_pRenderText->SetTextColor(135, 185, 255, 255);
		g_pRenderText->RenderText(name_x, m.col_header_y, "MAPA", name_w, 0, RT3_SORT_LEFT);
		g_pRenderText->RenderText(lvl_x, m.col_header_y, "LVL", lvl_w, 0, RT3_SORT_CENTER);
		g_pRenderText->RenderText(zen_x, m.col_header_y, "ZEN", zen_w, 0, RT3_SORT_RIGHT);

		const int iLevel = CharacterAttribute->Level;
		const DWORD iZen = CharacterMachine->Gold;
		const int base_class = gCharacterManager.GetBaseClass(CharacterAttribute->Class);
		const bool reduced_lvl = (base_class == CLASS_DARK || base_class == CLASS_DARK_LORD
#ifdef PBG_ADD_NEWCHAR_MONK
			|| base_class == CLASS_RAGEFIGHTER
#endif
		);

		g_pRenderText->SetFont(body_font);
		li = m_listMoveInfoData.begin();
		idx = 0;
		row = 0;
		for (; li != m_listMoveInfoData.end() && row < kAndroidMoveRowsPerPage; ++li, ++idx)
		{
			if (idx < start_idx)
			{
				continue;
			}
			const int row_y = m.list_y + row * m.row_h;
			const int text_y = row_y + 6;
			int iReqLevel = (*li)->_ReqInfo.iReqLevel;
			if (reduced_lvl && iReqLevel != 400)
			{
				iReqLevel = static_cast<int>(static_cast<float>(iReqLevel) * 2.f / 3.f);
			}
			char szLvl[24];
			char szZen[24];
			std::snprintf(szLvl, sizeof(szLvl), "%d", iReqLevel);
			std::snprintf(szZen, sizeof(szZen), "%d", (*li)->_ReqInfo.iReqZen);

			if ((*li)->_bCanMove)
			{
				g_pRenderText->SetTextColor(246, 248, 255, 255);
				g_pRenderText->RenderText(name_x, text_y, (*li)->_ReqInfo.szMainMapName, name_w, 0, RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 224, 130, 255);
				g_pRenderText->RenderText(lvl_x, text_y, szLvl, lvl_w, 0, RT3_SORT_CENTER);
				g_pRenderText->SetTextColor(170, 232, 185, 255);
				g_pRenderText->RenderText(zen_x, text_y, szZen, zen_w, 0, RT3_SORT_RIGHT);
			}
			else
			{
				g_pRenderText->SetTextColor(185, 90, 82, 255);
				g_pRenderText->RenderText(name_x, text_y, (*li)->_ReqInfo.szMainMapName, name_w, 0, RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(iReqLevel > iLevel ? 255 : 175, iReqLevel > iLevel ? 75 : 70, 62, 255);
				g_pRenderText->RenderText(lvl_x, text_y, szLvl, lvl_w, 0, RT3_SORT_CENTER);
				g_pRenderText->SetTextColor((*li)->_ReqInfo.iReqZen > static_cast<int>(iZen) ? 255 : 175, (*li)->_ReqInfo.iReqZen > static_cast<int>(iZen) ? 75 : 70, 62, 255);
				g_pRenderText->RenderText(zen_x, text_y, szZen, zen_w, 0, RT3_SORT_RIGHT);
			}
			++row;
		}

		// Footer labels
		g_pRenderText->SetTextColor(has_prev ? 245 : 130, has_prev ? 245 : 135, has_prev ? 250 : 145, 255);
		g_pRenderText->RenderText(m.prev_x, m.footer_y + 8, "< ANT", m.prev_w, 0, RT3_SORT_CENTER);
		g_pRenderText->SetTextColor(255, 248, 232, 255);
		g_pRenderText->RenderText(m.foot_close_x, m.footer_y + 8, "FECHAR", m.foot_close_w, 0, RT3_SORT_CENTER);
		g_pRenderText->SetTextColor(has_next ? 245 : 130, has_next ? 245 : 135, has_next ? 250 : 145, 255);
		g_pRenderText->RenderText(m.next_x, m.footer_y + 8, "PROX >", m.next_w, 0, RT3_SORT_CENTER);
		g_pRenderText->SetFont(g_hFont);
	}

	DisableAlphaBlend();
	return true;
#else
	EnableAlphaTest();
	glColor4f(1.f, 1.f, 1.f, 1.f);
	
	g_pRenderText->SetFont( g_hFont );
	g_pRenderText->SetTextColor( 255, 255, 255, 255 );

	RenderFrame();	

	std::list<CMoveCommandData::MOVEINFODATA*>::iterator li = m_listMoveInfoData.begin();
	int iX, iY;

	int iLevel = CharacterAttribute->Level;
	DWORD iZen = CharacterMachine->Gold;
	int iReqLevel;
	char szText[24];

	int iCurRenderTextIndex = 0;
	for ( int i=0 ; i<m_iRenderEndTextIndex ; i++, li++ )
    {
		if( li == m_listMoveInfoData.end())
		{
			break;
		}

		if( i < m_iRenderStartTextIndex )
		{
			continue;
		}

		iX = m_StartMapNamePos.x;
		iY = m_StartMapNamePos.y + ( m_iRealFontHeight * iCurRenderTextIndex );

		iReqLevel = (*li)->_ReqInfo.iReqLevel;
		if ( (gCharacterManager.GetBaseClass(CharacterAttribute->Class)==CLASS_DARK || gCharacterManager.GetBaseClass(CharacterAttribute->Class)==CLASS_DARK_LORD
#ifdef PBG_ADD_NEWCHAR_MONK
				|| gCharacterManager.GetBaseClass(CharacterAttribute->Class)==CLASS_RAGEFIGHTER
#endif //PBG_ADD_NEWCHAR_MONK
				) 
			&& (iReqLevel != 400) )
		{
			iReqLevel = int(float(iReqLevel)*2.f/3.f);
		}
		
		if( (*li)->_bCanMove == true )
		{
			g_pRenderText->SetTextColor(255, 255, 255, 255);

			if ((*li)->_bStrife)
				g_pRenderText->RenderText(m_StrifePos.x, iY, GlobalText[2987], 0 ,0, RT3_WRITE_CENTER);
			g_pRenderText->RenderText(m_MapNamePos.x, iY, (*li)->_ReqInfo.szMainMapName, 0 ,0, RT3_WRITE_CENTER);
			itoa(iReqLevel, szText, 10);
			g_pRenderText->RenderText(m_ReqLevelPos.x, iY, szText, 0 ,0, RT3_WRITE_CENTER);
				itoa((*li)->_ReqInfo.iReqZen, szText, 10);
			g_pRenderText->RenderText(m_ReqZenPos.x, iY, szText, 0 ,0, RT3_WRITE_CENTER);
			
			if( (*li)->_bSelected == true )
			{
				glColor4f ( 0.8f, 0.8f, 0.1f, 0.6f );
				RenderColor( iX, iY-1, m_MapNameUISize.x-22, m_iRealFontHeight );
				glColor4f ( 1.f, 1.f, 1.f, 1.f );
				EnableAlphaTest();
			}
		}
		else
		{
			g_pRenderText->SetTextColor(164, 39, 17, 255);

			if ((*li)->_bStrife)
				g_pRenderText->RenderText(m_StrifePos.x, iY, GlobalText[2987], 0 ,0, RT3_WRITE_CENTER);

			g_pRenderText->RenderText(m_MapNamePos.x, iY, (*li)->_ReqInfo.szMainMapName, 0 ,0, RT3_WRITE_CENTER);

			itoa(iReqLevel, szText, 10);
			if( iReqLevel > iLevel )
			{
				g_pRenderText->SetTextColor(255, 51, 26, 255);

			}
			else
			{
				g_pRenderText->SetTextColor(164, 39, 17, 255);
			}
			g_pRenderText->RenderText(m_ReqLevelPos.x, iY, szText, 0 ,0, RT3_WRITE_CENTER);

			itoa((*li)->_ReqInfo.iReqZen, szText, 10);
			if( (*li)->_ReqInfo.iReqZen > (int)iZen )
			{
				g_pRenderText->SetTextColor(255, 51, 26, 255);
			}
			else
			{
				g_pRenderText->SetTextColor(164, 39, 17, 255);
			}
			g_pRenderText->RenderText(m_ReqZenPos.x, iY, szText, 0 ,0, RT3_WRITE_CENTER);
		}

		iCurRenderTextIndex++;
	}

	g_pRenderText->SetTextColor(255, 255, 255, 255);
	g_pRenderText->RenderText(m_MapNameUISize.x/2, m_MapNameUISize.y-m_iRealFontHeight-5, GlobalText[1002], 0 ,0, RT3_WRITE_CENTER);
	DisableAlphaBlend();
	return true;
#endif
}

void SEASON3B::CNewUIMoveCommandWindow::OpenningProcess()
{
	SetPos(m_Pos.x, m_Pos.y);
	SetStrifeMap();
	SettingCanMoveMap();
#if defined(__ANDROID__)
	m_iCurPage = 1;
	const int total_maps = static_cast<int>(m_listMoveInfoData.size());
	m_iNumPage = (total_maps + kAndroidMoveRowsPerPage - 1) / kAndroidMoveRowsPerPage;
	if (m_iNumPage < 1) m_iNumPage = 1;
#endif

	m_iScrollBtnMouseEvent = MOVECOMMAND_MOUSEBTN_NORMAL;
	m_ScrollBtnPos.y = m_ScrollBtnStartPos.y;
	m_iRenderStartTextIndex = 0;

	m_iRenderEndTextIndex = m_iRenderStartTextIndex + MOVECOMMAND_MAX_RENDER_TEXTLINE;

	if( m_iRenderEndTextIndex > (int)m_listMoveInfoData.size() )
	{
		m_iRenderEndTextIndex -= (m_iRenderEndTextIndex-m_listMoveInfoData.size());
	}
}

void SEASON3B::CNewUIMoveCommandWindow::ClosingProcess()
{

}

float SEASON3B::CNewUIMoveCommandWindow::GetLayerDepth()
{
	return 8.3f;
}

void SEASON3B::CNewUIMoveCommandWindow::LoadImages()
{
	LoadBitmap("Interface\\newui_scrollbar_up.tga", IMAGE_MOVECOMMAND_SCROLL_TOP);
	LoadBitmap("Interface\\newui_scrollbar_m.tga", IMAGE_MOVECOMMAND_SCROLL_MIDDLE, GL_LINEAR);
	LoadBitmap("Interface\\newui_scrollbar_down.tga", IMAGE_MOVECOMMAND_SCROLL_BOTTOM);
	LoadBitmap("Interface\\newui_scroll_on.tga", IMAGE_MOVECOMMAND_SCROLLBAR_ON, GL_LINEAR);
	LoadBitmap("Interface\\newui_scroll_off.tga", IMAGE_MOVECOMMAND_SCROLLBAR_OFF, GL_LINEAR);
}

void CNewUIMoveCommandWindow::UnloadImages()
{
	DeleteBitmap(IMAGE_MOVECOMMAND_SCROLL_TOP);
	DeleteBitmap(IMAGE_MOVECOMMAND_SCROLL_MIDDLE);
	DeleteBitmap(IMAGE_MOVECOMMAND_SCROLL_BOTTOM);
	DeleteBitmap(IMAGE_MOVECOMMAND_SCROLLBAR_ON);
	DeleteBitmap(IMAGE_MOVECOMMAND_SCROLLBAR_OFF);
}

BOOL CNewUIMoveCommandWindow::IsTheMapInDifferentServer(const int iFromMapIndex, const int iToMapIndex) const
{
	BOOL bInOtherServer = FALSE;
	
	switch(iFromMapIndex) 
	{
	case WD_30BATTLECASTLE:
	case WD_79UNITEDMARKETPLACE:
		bInOtherServer = TRUE;
		break;
	default:
		break;
	}
	
	switch(iToMapIndex)
	{
	case 24:
	case 44:
		bInOtherServer = TRUE;
		break;
	default:
		break;
	}
	
	return bInOtherServer;
}

int CNewUIMoveCommandWindow::GetMapIndexFromMovereq(const char *pszMapName)
{
	if (pszMapName == NULL)
		return -1;

	int iMapIndex = -1;
	std::list<CMoveCommandData::MOVEINFODATA*>::iterator li;
	for (li = m_listMoveInfoData.begin(); li != m_listMoveInfoData.end(); li++)
	{
		if (stricmp((*li)->_ReqInfo.szMainMapName, pszMapName) == 0 || stricmp((*li)->_ReqInfo.szSubMapName, pszMapName) == 0)
		{
			iMapIndex = (*li)->_ReqInfo.index;
			break;
		}
	}
	
	return iMapIndex;
}

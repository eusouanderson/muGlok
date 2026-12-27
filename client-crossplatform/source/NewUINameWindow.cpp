// NewUINameWindow.cpp: implementation of the CNewUINameWindow class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Platform/RenderColorCompat.h"
#include "Platform/MonsterHealthBarStore.h"
#include "Platform/RenderBackend.h"
#if defined(__ANDROID__)
#include "Platform/MobileControls/MobileControlsBridge.h"
#endif
#include "NewUINameWindow.h"
#include "ZzzBmd.h"
#include "ZzzObject.h"
#include "ZzzCharacter.h"
#include "ZzzInterface.h"
#include "ZzzInventory.h"
#include "UIControls.h"
#include "CSChaosCastle.h"
#include "PersonalShopTitleImp.h"
#include "MatchEvent.h"
#include "MapManager.h"
#include "Interfaces.h"
#include "ZzzOpenglUtil.h"
#include "Widescreen.h"
#include <cstdio>

using namespace SEASON3B;

namespace
{
	void SetMonsterBarColor(float r, float g, float b, float a)
	{
#if defined(__ANDROID__)
		platform::GetRenderBackend().SetCurrentColor(r, g, b, a);
#else
		glColor4f(r, g, b, a);
#endif
	}

	void DrawMonsterRect(float x, float y, float w, float h, float r, float g, float b, float a)
	{
		if (w <= 0.0f || h <= 0.0f)
		{
			return;
		}
		SetMonsterBarColor(r, g, b, a);
		RenderColor(x, y, w, h, 0.0f, 0);
	}

	void RenderTargetMonsterHud(CHARACTER* c)
	{
		if (c == NULL || !c->Object.Live || c->Dead > 0)
		{
			return;
		}

		platform::MonsterHealthEntry hp;
		const bool hasHp = platform::GetMonsterHealthBarStore().Find(static_cast<uint16_t>(c->Key & 0x7FFF), &hp);
		const float ratio = hasHp ? platform::MonsterHealthBarStore::ComputeRatio(hp.current_hp, hp.max_hp) : 0.0f;

		char titleBuf[64];
		platform::MonsterHealthBarStore::FormatTargetTitle(c->ID, hasHp ? hp.level : 0, titleBuf, sizeof(titleBuf));

		char hpBuf[64];
		if (hasHp)
		{
			platform::MonsterHealthBarStore::FormatHpText(hp.current_hp, hp.max_hp, hpBuf, sizeof(hpBuf));
		}
		else
		{
			std::snprintf(hpBuf, sizeof(hpBuf), "HP: --");
		}

		const float panelW = 224.0f;
		const float panelH = 36.0f;
		const float panelX = setPosCenterX(panelW);
#if defined(__ANDROID__)
		const float panelY = 38.0f;
#else
		const float panelY = 8.0f;
#endif
		const float barX = panelX + 10.0f;
		const float barY = panelY + 19.0f;
		const float barW = panelW - 20.0f;
		const float barH = 11.0f;

		EnableAlphaTest();
		// Antique gold border + obsidian frame
		DrawMonsterRect(panelX - 1.2f, panelY - 1.2f, panelW + 2.4f, panelH + 2.4f, 0.84f, 0.66f, 0.25f, 0.92f);
		DrawMonsterRect(panelX, panelY, panelW, panelH, 0.06f, 0.07f, 0.11f, 0.90f);
		// HP track + crimson fill
		DrawMonsterRect(barX - 1.0f, barY - 1.0f, barW + 2.0f, barH + 2.0f, 0.35f, 0.12f, 0.12f, 0.90f);
		DrawMonsterRect(barX, barY, barW, barH, 0.16f, 0.04f, 0.05f, 0.95f);
		if (hasHp && ratio > 0.0f)
		{
			DrawMonsterRect(barX, barY, barW * ratio, barH, 0.80f, 0.15f, 0.17f, 0.96f);
			DrawMonsterRect(barX, barY, barW * ratio, 3.0f, 0.96f, 0.34f, 0.30f, 0.55f);
		}
		EndRenderColor();

		if (g_pRenderText != NULL)
		{
			g_pRenderText->SetBgColor(0);
			g_pRenderText->SetFont(g_hFontBold);
			g_pRenderText->SetTextColor(255, 224, 150, 255);
			g_pRenderText->RenderText(
				static_cast<int>(panelX + 6.0f),
				static_cast<int>(panelY + 4.0f),
				titleBuf,
				static_cast<int>(panelW - 12.0f),
				0,
				RT3_SORT_CENTER);

			g_pRenderText->SetFont(g_hFont);
			g_pRenderText->SetTextColor(255, 248, 240, 255);
			g_pRenderText->RenderText(
				static_cast<int>(barX),
				static_cast<int>(barY + 0.5f),
				hpBuf,
				static_cast<int>(barW),
				0,
				RT3_SORT_CENTER);
		}
	}

	void RenderFloatingMonsterBar(CHARACTER* c, bool showName)
	{
		if (c == NULL || !c->Object.Live || !c->Object.Visible || c->Dead > 0)
		{
			return;
		}
		OBJECT* o = &c->Object;
		vec3_t pos;
		VectorCopy(o->Position, pos);
		pos[2] += o->BoundingBoxMax[2] + 35.0f;

		int sx = 0;
		int sy = 0;
		Projection(pos, &sx, &sy);
		const int winW = GetWindowsX;
		if (sx < 0 || sx > winW || sy < 16 || sy > 460)
		{
			return;
		}

		platform::MonsterHealthEntry hp;
		const bool hasHp = platform::GetMonsterHealthBarStore().Find(static_cast<uint16_t>(c->Key & 0x7FFF), &hp);
		const float barW = 68.0f;
		const float barH = 6.0f;
		const float barX = static_cast<float>(sx) - barW * 0.5f;
		const float barY = static_cast<float>(sy);

		if (hasHp)
		{
			const float ratio = platform::MonsterHealthBarStore::ComputeRatio(hp.current_hp, hp.max_hp);
			EnableAlphaTest();
			DrawMonsterRect(barX - 1.0f, barY - 1.0f, barW + 2.0f, barH + 2.0f, 0.0f, 0.0f, 0.0f, 0.85f);
			DrawMonsterRect(barX, barY, barW, barH, 0.20f, 0.04f, 0.05f, 0.90f);
			if (ratio > 0.0f)
			{
				DrawMonsterRect(barX, barY, barW * ratio, barH, 0.86f, 0.16f, 0.18f, 0.95f);
			}
			EndRenderColor();
		}

		if (showName && g_pRenderText != NULL)
		{
			char titleBuf[64];
			platform::MonsterHealthBarStore::FormatTargetTitle(c->ID, hasHp ? hp.level : 0, titleBuf, sizeof(titleBuf));
			g_pRenderText->SetFont(g_hFont);
			g_pRenderText->SetBgColor(0, 0, 0, 160);
			g_pRenderText->SetTextColor(255, 226, 170, 255);
			g_pRenderText->RenderText(
				sx - 70,
				sy - 13,
				titleBuf,
				140,
				0,
				RT3_SORT_CENTER);
			g_pRenderText->SetBgColor(0);
		}
	}
} // namespace

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

SEASON3B::CNewUINameWindow::CNewUINameWindow()
{
	m_pNewUIMng = NULL;
	m_Pos.x = m_Pos.y = 0;

	m_bShowItemName = false;
}

SEASON3B::CNewUINameWindow::~CNewUINameWindow()
{
	Release();
}

bool SEASON3B::CNewUINameWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
	if (NULL == pNewUIMng)
		return false;

	m_pNewUIMng = pNewUIMng;
	m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_NAME_WINDOW, this);

	SetPos(x, y);

	Show(true);

	return true;
}

void SEASON3B::CNewUINameWindow::Release()
{
	if(m_pNewUIMng)
	{
		m_pNewUIMng->RemoveUIObj( this );
		m_pNewUIMng = NULL;
	}
}
		
void SEASON3B::CNewUINameWindow::SetPos(int x, int y)
{
	m_Pos.x = x;
	m_Pos.y = y;
}

bool SEASON3B::CNewUINameWindow::UpdateMouseEvent()
{
	return true;
}

bool SEASON3B::CNewUINameWindow::UpdateKeyEvent()
{
	if(SEASON3B::IsPress(VK_MENU) == true)
	{
		m_bShowItemName = !m_bShowItemName;
	}

	return true;
}

bool SEASON3B::CNewUINameWindow::Update()
{
	return true;
}

bool SEASON3B::CNewUINameWindow::Render()
{
	EnableAlphaTest();
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	RenderName();
    RenderTimes();
    matchEvent::RenderMatchTimes ();
    RenderBooleans();
	DrawPersonalShopTitleImp();
	DisableAlphaBlend();

	if (SceneFlag == MAIN_SCENE)
	{
		gInterface.m_Lua.Generic_Call("BeforeMainProc", ">");
	}
	return true;
}

void SEASON3B::CNewUINameWindow::RenderName()
{
	if(g_bGMObservation == true)
	{
		for(int i=0; i<MAX_CHARACTERS_CLIENT; i++)
		{
			CHARACTER *c = &CharactersClient[i];
			OBJECT *o = &c->Object;
			if(o->Live && o->Kind == KIND_PLAYER)
			{
				if(IsShopTitleVisible(c) == false)
				{
					CreateChat(c->ID,"",c);
				}
			}
		}
	}
	
#ifndef GUILD_WAR_EVENT
    if(gMapManager.InChaosCastle() == true)
    {
        if(FindText(Hero->ID, "webzen") == false)
        {
            if(SelectedNpc != -1 || SelectedCharacter != -1 )
			{
				return;
			}
        }
    }
#endif//GUILD_WAR_EVENT

	const bool showAlt = m_bShowItemName || SEASON3B::IsRepeat(VK_MENU)
#if defined(__ANDROID__)
		|| platform::mobile::IsMobileAltModifierActive()
#endif
		;

	if(SelectedItem != -1 || SelectedNpc != -1 || SelectedCharacter != -1)
	{
		if(SelectedNpc != -1)
		{
			CHARACTER *c = &CharactersClient[SelectedNpc];
			OBJECT *o = &c->Object;
			CreateChat(c->ID,"",c);
		}
		else if(SelectedCharacter != -1)
		{
			CHARACTER *c = &CharactersClient[SelectedCharacter];

				OBJECT *o = &c->Object;
				if(o->Kind == KIND_MONSTER)
				{
					RenderTargetMonsterHud(c);
				}
				else
#ifdef ASG_ADD_GENS_SYSTEM
#ifndef PBG_MOD_STRIFE_GENSMARKRENDER
				if (!::IsStrifeMap(World) || Hero->m_byGensInfluence == c->m_byGensInfluence)
#endif //PBG_MOD_STRIFE_GENSMARKRENDER
#endif	// ASG_ADD_GENS_SYSTEM
				{
					if(IsShopTitleVisible(c) == false)
					{
						CreateChat(c->ID,"",c);
					}
				}
		}
		else if(SelectedItem != -1)
		{
			RenderItemName(SelectedItem,&Items[SelectedItem].Object,Items[SelectedItem].Item.Level,Items[SelectedItem].Item.Option1,Items[SelectedItem].Item.ExtOption,false);
		}
	}

	// Render floating HP bars + optional monster names (on ALT, when selected, or when damaged)
	for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
	{
		CHARACTER* mc = &CharactersClient[i];
		OBJECT* mo = &mc->Object;
		if (!mo->Live || !mo->Visible || mc->Dead > 0 || mo->Kind != KIND_MONSTER)
		{
			continue;
		}
		const bool isSelected = (i == SelectedCharacter);
		platform::MonsterHealthEntry hp;
		const bool isDamaged = platform::GetMonsterHealthBarStore().Find(static_cast<uint16_t>(mc->Key & 0x7FFF), &hp)
			&& hp.current_hp < hp.max_hp;
		if (showAlt || isSelected || isDamaged)
		{
			RenderFloatingMonsterBar(mc, showAlt || isSelected);
		}
	}

	if(showAlt)
	{
		for(int i=0;i<MAX_ITEMS;i++)
		{
			OBJECT *o = &Items[i].Object;
			if(o->Live)
			{
				if(o->Visible && i!=SelectedItem)
				{
					RenderItemName(i,o,Items[i].Item.Level,Items[i].Item.Option1,Items[i].Item.ExtOption,true);
				}
			}
		}
	}	
}

float SEASON3B::CNewUINameWindow::GetLayerDepth()
{
	return 1.0f;
}

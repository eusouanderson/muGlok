#include "stdafx.h"

#if !defined(__ANDROID__)

#include "Platform/Win32AutoHelperUi.h"
#include "Platform/RenderBackend.h"
#include "Platform/RenderColorCompat.h"
#include "ZzzOpenglUtil.h"
#include "ZzzInterface.h"
#include "ZzzInventory.h"
#include "ZzzInfomation.h"
#include "ZzzCharacter.h"
#include "ZzzAI.h"
#include "NewUISystem.h"
#include "NewUIMainFrameWindow.h"
#include "NewUIMyInventory.h"
#include "PartyManager.h"
#include "SkillManager.h"
#include "MapManager.h"
#include "DSPlaySound.h"
#include "Widescreen.h"
#include "wsclientinline.h"

#include <cmath>
#include <cstdio>
#include <cstring>

extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
extern HFONT g_hFont;
extern HFONT g_hFontBold;
extern int SelectedCharacter;
extern int Attacking;
extern float RButtonPopTime;
extern float LButtonPopTime;
extern int MouseUpdateTime;
extern int MouseUpdateTimeMax;

namespace platform
{
namespace win32_helper
{
	namespace
	{
		const char* kConfigPath = ".\\auto_helper.ini";

		bool g_initialized = false;
		Win32AutoHelperConfig g_cfg;
		bool g_modal_open = false;
		int g_active_tab = 0; // 0 = AUTO ATAQUE, 1 = AUTO LOOT
		bool g_name_input_focused = false;
		std::string g_name_input_buf;

		DWORD g_last_loot_ms = 0;
		DWORD g_last_hp_pot_ms = 0;
		DWORD g_last_mp_pot_ms = 0;

		struct ModalRect
		{
			float x, y, w, h;
		};

		ModalRect ComputeModalRect()
		{
			const float sw = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
			const float sh = static_cast<float>(GetWindowsY > 100.0f ? GetWindowsY : 480.0f);
			const float mw = 376.0f;
			const float mh = 356.0f;
			return ModalRect{ (sw - mw) * 0.5f, (sh - mh) * 0.5f, mw, mh };
		}

		bool InRect(float x, float y, float w, float h)
		{
			return MouseX >= static_cast<int>(x)
				&& MouseX <= static_cast<int>(x + w)
				&& MouseY >= static_cast<int>(y)
				&& MouseY <= static_cast<int>(y + h);
		}

		void DrawBox(
			float x, float y, float w, float h,
			float fr, float fg, float fb, float fa,
			float br, float bg, float bb, float ba)
		{
			platform::GetRenderBackend().SetCurrentColor(br, bg, bb, ba);
			RenderColor(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, 0.0f, 0);
			platform::GetRenderBackend().SetCurrentColor(fr, fg, fb, fa);
			RenderColor(x, y, w, h, 0.0f, 0);
		}

		void SyncOptionAutoAttack()
		{
			if (g_pOption != NULL)
			{
				g_pOption->SetAutoAttack(g_cfg.auto_attack_enabled);
			}
		}

		void CommitNameInput()
		{
			if (!g_name_input_buf.empty())
			{
				if (AddCustomLootName(&g_cfg, g_name_input_buf.c_str()))
				{
					SaveWin32AutoHelper();
				}
				g_name_input_buf.clear();
			}
		}
	} // namespace

	void InitializeWin32AutoHelper()
	{
		if (g_initialized) return;
		g_initialized = true;
		LoadConfigFromFile(kConfigPath, &g_cfg);
		if (g_pOption != NULL && g_pOption->IsAutoAttack())
		{
			g_cfg.auto_attack_enabled = true;
		}
	}

	Win32AutoHelperConfig& GetWin32AutoHelperConfig()
	{
		if (!g_initialized) InitializeWin32AutoHelper();
		return g_cfg;
	}

	void SaveWin32AutoHelper()
	{
		SaveConfigToFile(kConfigPath, g_cfg);
	}

	bool IsWin32AutoHelperModalOpen()
	{
		return g_modal_open;
	}

	bool IsWin32AutoHelperTextFocused()
	{
		return g_modal_open && g_active_tab == 1 && g_name_input_focused;
	}

	bool HandleWin32AutoHelperChar(unsigned int ch)
	{
		if (!IsWin32AutoHelperTextFocused())
		{
			return false;
		}
		if (ch == VK_RETURN)
		{
			CommitNameInput();
			return true;
		}
		if (ch == VK_ESCAPE)
		{
			g_name_input_focused = false;
			return true;
		}
		if (ch == VK_BACK)
		{
			if (!g_name_input_buf.empty())
			{
				g_name_input_buf.pop_back();
			}
			return true;
		}
		if (ch >= 32 && ch <= 126 && ch != '|' && g_name_input_buf.size() < 32)
		{
			g_name_input_buf.push_back(static_cast<char>(ch));
			return true;
		}
		return true;
	}

	bool UpdateWin32AutoHelperMouse()
	{
		if (SceneFlag != MAIN_SCENE) return false;
		if (!g_initialized) InitializeWin32AutoHelper();

		// Discreet compact pill at top-left (below hero coords)
		const float pill_x = 12.0f;
		const float pill_y = 46.0f;
		const float pill_auto_w = 54.0f;
		const float pill_cfg_w = 34.0f;
		const float pill_h = 20.0f;

		if (MouseLButtonPush)
		{
			if (InRect(pill_x, pill_y, pill_auto_w, pill_h))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				const bool nextState = !(g_cfg.auto_attack_enabled || g_cfg.auto_loot_enabled);
				g_cfg.auto_attack_enabled = nextState;
				g_cfg.auto_loot_enabled = nextState;
				SyncOptionAutoAttack();
				SaveWin32AutoHelper();
				return true;
			}
			if (InRect(pill_x + pill_auto_w + 3.0f, pill_y, pill_cfg_w, pill_h))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				g_modal_open = !g_modal_open;
				g_name_input_focused = false;
				return true;
			}
		}

		if (!g_modal_open)
		{
			return InRect(pill_x, pill_y, pill_auto_w + 3.0f + pill_cfg_w, pill_h);
		}

		const ModalRect m = ComputeModalRect();
		if (MouseLButtonPush)
		{
			// Close X or bottom SALVAR E FECHAR
			if (InRect(m.x + m.w - 30.0f, m.y + 6.0f, 24.0f, 22.0f)
				|| InRect(m.x + (m.w - 130.0f) * 0.5f, m.y + m.h - 32.0f, 130.0f, 24.0f))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				g_name_input_focused = false;
				g_modal_open = false;
				SyncOptionAutoAttack();
				SaveWin32AutoHelper();
				return true;
			}

			// Tabs: 0 = AUTO ATAQUE, 1 = AUTO LOOT
			const float tab_w = (m.w - 32.0f) * 0.5f;
			if (InRect(m.x + 12.0f, m.y + 34.0f, tab_w, 24.0f))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				g_active_tab = 0;
				g_name_input_focused = false;
				return true;
			}
			if (InRect(m.x + 20.0f + tab_w, m.y + 34.0f, tab_w, 24.0f))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				g_active_tab = 1;
				return true;
			}

			if (g_active_tab == 0)
			{
				const float rx = m.x + 14.0f;
				const float rw = m.w - 28.0f;
				const float plus_x = m.x + m.w - 16.0f - 28.0f;
				const float minus_x = plus_x - 52.0f - 28.0f;

				// Row 0: Auto Attack toggle
				if (InRect(rx, m.y + 68.0f, rw, 26.0f))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					g_cfg.auto_attack_enabled = !g_cfg.auto_attack_enabled;
					SyncOptionAutoAttack();
					SaveWin32AutoHelper();
					return true;
				}
				// Row 1: Attack range (- / +)
				if (InRect(minus_x, m.y + 100.0f, 28.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.attack_range_tiles = ClampInt(g_cfg.attack_range_tiles - 1, 3, 12);
					SaveWin32AutoHelper(); return true;
				}
				if (InRect(plus_x, m.y + 100.0f, 28.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.attack_range_tiles = ClampInt(g_cfg.attack_range_tiles + 1, 3, 12);
					SaveWin32AutoHelper(); return true;
				}
				// Row 2: Use Selected Skill
				if (InRect(rx, m.y + 132.0f, rw, 26.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.use_selected_skill = !g_cfg.use_selected_skill;
					SaveWin32AutoHelper(); return true;
				}
				// Row 3: PvP Attack Players
				if (InRect(rx, m.y + 164.0f, rw, 26.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.pvp_attack_players = !g_cfg.pvp_attack_players;
					SaveWin32AutoHelper(); return true;
				}
				// Row 4: Auto Potion HP toggle & threshold
				if (InRect(rx, m.y + 198.0f, 196.0f, 26.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.auto_potion_hp = !g_cfg.auto_potion_hp;
					SaveWin32AutoHelper(); return true;
				}
				if (InRect(minus_x, m.y + 199.0f, 28.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.auto_potion_hp_pct = ClampInt(g_cfg.auto_potion_hp_pct - 5, 20, 90);
					SaveWin32AutoHelper(); return true;
				}
				if (InRect(plus_x, m.y + 199.0f, 28.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.auto_potion_hp_pct = ClampInt(g_cfg.auto_potion_hp_pct + 5, 20, 90);
					SaveWin32AutoHelper(); return true;
				}
				// Row 5: Auto Potion MP toggle & threshold
				if (InRect(rx, m.y + 232.0f, 196.0f, 26.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.auto_potion_mp = !g_cfg.auto_potion_mp;
					SaveWin32AutoHelper(); return true;
				}
				if (InRect(minus_x, m.y + 233.0f, 28.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.auto_potion_mp_pct = ClampInt(g_cfg.auto_potion_mp_pct - 5, 15, 85);
					SaveWin32AutoHelper(); return true;
				}
				if (InRect(plus_x, m.y + 233.0f, 28.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.auto_potion_mp_pct = ClampInt(g_cfg.auto_potion_mp_pct + 5, 15, 85);
					SaveWin32AutoHelper(); return true;
				}
			}
			else
			{
				const float rx = m.x + 14.0f;
				const float rw = m.w - 28.0f;
				const float plus_x = m.x + m.w - 16.0f - 28.0f;
				const float minus_x = plus_x - 52.0f - 28.0f;

				// Auto Loot Master toggle + range
				if (InRect(rx, m.y + 66.0f, 188.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.auto_loot_enabled = !g_cfg.auto_loot_enabled;
					SaveWin32AutoHelper(); return true;
				}
				if (InRect(minus_x, m.y + 66.0f, 28.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.loot_range_tiles = ClampInt(g_cfg.loot_range_tiles - 1, 2, 10);
					SaveWin32AutoHelper(); return true;
				}
				if (InRect(plus_x, m.y + 66.0f, 28.0f, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_cfg.loot_range_tiles = ClampInt(g_cfg.loot_range_tiles + 1, 2, 10);
					SaveWin32AutoHelper(); return true;
				}

				// 9 category checkboxes in 3 columns x 3 rows
				const float cat_gap = 5.0f;
				const float cat_w = (rw - 2.0f * cat_gap) / 3.0f;
				const float cat_h = 20.0f;
				const float cat_y0 = m.y + 96.0f;
				for (int c = 0; c < platform::mobile::kAutoLootCategoryCount; ++c)
				{
					const int col = c % 3;
					const int row = c / 3;
					const float cx = rx + static_cast<float>(col) * (cat_w + cat_gap);
					const float cy = cat_y0 + static_cast<float>(row) * (cat_h + 4.0f);
					if (InRect(cx, cy, cat_w, cat_h))
					{
						MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
						g_cfg.loot_mask ^= platform::mobile::GetAutoLootCategoryBit(c);
						SaveWin32AutoHelper(); return true;
					}
				}

				// Custom Item Name Input & +ADD button
				const float inp_y = m.y + 186.0f;
				const float add_w = 56.0f;
				const float inp_w = rw - add_w - 6.0f;
				if (InRect(rx, inp_y, inp_w, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					g_name_input_focused = true;
					return true;
				}
				if (InRect(rx + inp_w + 6.0f, inp_y, add_w, 24.0f))
				{
					MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
					CommitNameInput();
					return true;
				}

				// Existing custom item chips (up to 8 visible in 2 cols x 4 rows) with remove click
				const float chip_y0 = m.y + 216.0f;
				const float chip_w = (rw - 6.0f) * 0.5f;
				const float chip_h = 20.0f;
				const size_t shown = g_cfg.custom_item_names.size() < 8 ? g_cfg.custom_item_names.size() : 8;
				for (size_t i = 0; i < shown; ++i)
				{
					const int col = static_cast<int>(i % 2);
					const int row = static_cast<int>(i / 2);
					const float cx = rx + static_cast<float>(col) * (chip_w + 6.0f);
					const float cy = chip_y0 + static_cast<float>(row) * (chip_h + 4.0f);
					if (InRect(cx + chip_w - 20.0f, cy, 20.0f, chip_h))
					{
						MouseLButtonPush = false; PlayBuffer(SOUND_CLICK01);
						RemoveCustomLootName(&g_cfg, i);
						SaveWin32AutoHelper();
						return true;
					}
				}

				g_name_input_focused = false;
			}

			// Consume clicks inside modal
			if (InRect(m.x, m.y, m.w, m.h))
			{
				MouseLButtonPush = false;
				return true;
			}
		}

		return InRect(m.x, m.y, m.w, m.h);
	}

	void TickWin32AutoHelperGameplay()
	{
		if (SceneFlag != MAIN_SCENE || Hero == NULL) return;
		if (!g_initialized) InitializeWin32AutoHelper();

		CHARACTER* c = Hero;
		OBJECT* o = &c->Object;
		if (!o->Live || c->Dead > 0) return;

		const DWORD nowMs = GetTickCount();

		// 1. Auto Potions (HP & MP) - searches inventory directly for best available potion
		if (g_pMyInventory != NULL && CharacterAttribute != NULL)
		{
			auto tryUseAnyPotion = [](const int* types, int count) -> bool
			{
				for (int i = 0; i < count; ++i)
				{
					const int idx = g_pMyInventory->FindItemIndex(types[i], -1);
					if (idx != -1)
					{
						SendRequestUse(idx + MAX_EQUIPMENT_INDEX, 0);
						return true;
					}
				}
				return false;
			};

			if (g_cfg.auto_potion_hp && CharacterAttribute->LifeMax > 0 && (nowMs - g_last_hp_pot_ms) >= 600)
			{
				const int hpPct = static_cast<int>((CharacterAttribute->Life * 100) / CharacterAttribute->LifeMax);
				if (hpPct <= g_cfg.auto_potion_hp_pct)
				{
					const int hpTypes[4] = { ITEM_POTION + 3, ITEM_POTION + 2, ITEM_POTION + 1, ITEM_POTION + 0 };
					if (tryUseAnyPotion(hpTypes, 4))
					{
						g_last_hp_pot_ms = nowMs;
					}
				}
			}
			if (g_cfg.auto_potion_mp && CharacterAttribute->ManaMax > 0 && (nowMs - g_last_mp_pot_ms) >= 600)
			{
				const int mpPct = static_cast<int>((CharacterAttribute->Mana * 100) / CharacterAttribute->ManaMax);
				if (mpPct <= g_cfg.auto_potion_mp_pct)
				{
					const int mpTypes[3] = { ITEM_POTION + 6, ITEM_POTION + 5, ITEM_POTION + 4 };
					if (tryUseAnyPotion(mpTypes, 3))
					{
						g_last_mp_pot_ms = nowMs;
					}
				}
			}
		}

		// 2. Auto Attack (Monsters + optional PvP players outside safezone)
		if (g_cfg.auto_attack_enabled
			&& !c->SafeZone
			&& !MouseLButton && !MouseRButton
			&& !g_modal_open
			&& gMapManager.WorldActive != WD_6STADIUM
			&& !gMapManager.InChaosCastle()
			&& !g_isCharacterBuff(o, eDeBuff_Stun)
			&& !g_isCharacterBuff(o, eDeBuff_Sleep))
		{
			const float maxRange = static_cast<float>(g_cfg.attack_range_tiles) * 100.0f;
			const float maxDistSq = maxRange * maxRange;

			int bestIdx = -1;
			float bestDistSq = maxDistSq + 1.0f;
			for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
			{
				CHARACTER* tc = &CharactersClient[i];
				OBJECT* to = &tc->Object;
				if (tc == c || !to->Live || !to->Visible || tc->Dead > 0) continue;
				const bool isMonster = (to->Kind == KIND_MONSTER);
				const bool isValidPvp = (g_cfg.pvp_attack_players
					&& to->Kind == KIND_PLAYER
					&& !tc->SafeZone
					&& (g_pPartyManager == NULL || !g_pPartyManager->IsPartyMember(i)));
				if (!isMonster && !isValidPvp) continue;
				if (g_isCharacterBuff(to, eBuff_CrywolfNPCHide)) continue;
				const float dx = to->Position[0] - o->Position[0];
				const float dy = to->Position[1] - o->Position[1];
				const float dsq = dx * dx + dy * dy;
				if (dsq <= maxDistSq && dsq < bestDistSq)
				{
					bestDistSq = dsq;
					bestIdx = i;
				}
			}

			if (bestIdx >= 0)
			{
				SelectedCharacter = bestIdx;
				CHARACTER* tc = &CharactersClient[bestIdx];
				VectorCopy(tc->Object.Position, c->TargetPosition);
				o->Angle[2] = CreateAngle(o->Position[0], o->Position[1], tc->Object.Position[0], tc->Object.Position[1]);

				int curSkill = (CharacterAttribute != NULL && Hero->CurrentSkill >= 0 && Hero->CurrentSkill < MAX_MAGIC)
					? CharacterAttribute->Skill[Hero->CurrentSkill]
					: 0;
				const bool canSkill = g_cfg.use_selected_skill && curSkill > 0
					&& !IsCorrectSkillType_Buff(curSkill)
					&& !IsCorrectSkillType_FrendlySkill(curSkill)
					&& gSkillManager.DemendConditionCheckSkill(curSkill)
					&& CheckSkillUseCondition(o, curSkill);

				Attacking = canSkill ? 2 : 1;
				RButtonPopTime = WorldTime;
				LButtonPopTime = WorldTime;
				if (!canSkill && !c->Movement)
				{
					MouseUpdateTime = MouseUpdateTimeMax;
				}
			}
		}

		// 3. Auto Loot (categories + level-independent custom item names)
		if (g_cfg.auto_loot_enabled
			&& !c->SafeZone
			&& (g_cfg.loot_mask != 0u || !g_cfg.custom_item_names.empty())
			&& (nowMs - g_last_loot_ms) >= 350)
		{
			const float lootRange = static_cast<float>(g_cfg.loot_range_tiles) * 100.0f;
			const float lootDistSq = lootRange * lootRange;
			platform::mobile::AutoLootDropCandidate drops[32];
			int dropCount = 0;

			for (int ii = 0; ii < MAX_ITEMS && dropCount < 32; ++ii)
			{
				OBJECT* pItemObj = &Items[ii].Object;
				if (!pItemObj->Live || !pItemObj->Visible) continue;
				const float dx = pItemObj->Position[0] - o->Position[0];
				const float dy = pItemObj->Position[1] - o->Position[1];
				const float dsq = dx * dx + dy * dy;
				if (dsq > lootDistSq) continue;

				const int itemType = Items[ii].Item.Type;
				const bool hasSpace = platform::mobile::IsAutoLootZen(itemType)
					|| (g_pMyInventory != NULL && g_pMyInventory->FindEmptySlot(&Items[ii].Item) != -1);
				const char* itemName = (itemType >= 0 && itemType < MAX_ITEM && ItemAttribute != NULL)
					? ItemAttribute[itemType].Name
					: "";

				drops[dropCount].item_key = ii;
				drops[dropCount].item_type = itemType;
				drops[dropCount].option1 = Items[ii].Item.Option1;
				drops[dropCount].ext_option = Items[ii].Item.ExtOption;
				drops[dropCount].item_name = itemName;
				drops[dropCount].dist_sq = dsq;
				drops[dropCount].has_inventory_space = hasSpace;
				++dropCount;
			}

			const int bestKey = platform::mobile::PickBestAutoLootKey(
				g_cfg.loot_mask, drops, dropCount, lootDistSq, &g_cfg.custom_item_names);
			if (bestKey >= 0)
			{
				g_last_loot_ms = nowMs;
				SendRequestGetItem(bestKey);
			}
		}
	}

	void RenderWin32AutoHelperHud()
	{
		if (SceneFlag != MAIN_SCENE) return;
		if (!g_initialized) InitializeWin32AutoHelper();

		const float pill_x = 12.0f;
		const float pill_y = 46.0f;
		const float pill_auto_w = 54.0f;
		const float pill_cfg_w = 34.0f;
		const float pill_h = 20.0f;
		const bool active = (g_cfg.auto_attack_enabled || g_cfg.auto_loot_enabled);

		EnableAlphaTest();
		DrawBox(pill_x, pill_y, pill_auto_w, pill_h,
			active ? 0.10f : 0.07f, active ? 0.42f : 0.08f, active ? 0.18f : 0.13f, 0.88f,
			active ? 0.56f : 0.78f, active ? 0.94f : 0.62f, active ? 0.62f : 0.24f, 0.92f);
		DrawBox(pill_x + pill_auto_w + 3.0f, pill_y, pill_cfg_w, pill_h,
			g_modal_open ? 0.26f : 0.08f, g_modal_open ? 0.20f : 0.09f, g_modal_open ? 0.08f : 0.15f, 0.90f,
			0.84f, 0.66f, 0.25f, 0.92f);

		if (g_modal_open)
		{
			const ModalRect m = ComputeModalRect();
			const float rx = m.x + 14.0f;
			const float rw = m.w - 28.0f;
			const float tab_w = (m.w - 32.0f) * 0.5f;

			DrawBox(m.x, m.y, m.w, m.h, 0.06f, 0.07f, 0.11f, 0.95f, 0.84f, 0.66f, 0.25f, 0.98f);
			DrawBox(m.x + m.w - 30.0f, m.y + 6.0f, 24.0f, 22.0f, 0.70f, 0.15f, 0.17f, 0.95f, 1.0f, 0.86f, 0.46f, 0.96f);

			DrawBox(m.x + 12.0f, m.y + 34.0f, tab_w, 24.0f,
				g_active_tab == 0 ? 0.26f : 0.10f, g_active_tab == 0 ? 0.20f : 0.12f, g_active_tab == 0 ? 0.08f : 0.18f, 0.95f,
				g_active_tab == 0 ? 0.96f : 0.50f, g_active_tab == 0 ? 0.78f : 0.42f, g_active_tab == 0 ? 0.30f : 0.22f, 0.92f);
			DrawBox(m.x + 20.0f + tab_w, m.y + 34.0f, tab_w, 24.0f,
				g_active_tab == 1 ? 0.26f : 0.10f, g_active_tab == 1 ? 0.20f : 0.12f, g_active_tab == 1 ? 0.08f : 0.18f, 0.95f,
				g_active_tab == 1 ? 0.96f : 0.50f, g_active_tab == 1 ? 0.78f : 0.42f, g_active_tab == 1 ? 0.30f : 0.22f, 0.92f);

			const float plus_x = m.x + m.w - 16.0f - 28.0f;
			const float minus_x = plus_x - 52.0f - 28.0f;

			if (g_active_tab == 0)
			{
				const float rowYs[6] = { 68.0f, 100.0f, 132.0f, 164.0f, 198.0f, 232.0f };
				for (int i = 0; i < 6; ++i)
				{
					DrawBox(rx, m.y + rowYs[i], rw, 26.0f, 0.10f, 0.12f, 0.18f, 0.92f, 0.55f, 0.44f, 0.20f, 0.75f);
				}
				const float pmYs[3] = { 100.0f, 199.0f, 233.0f };
				for (int i = 0; i < 3; ++i)
				{
					DrawBox(minus_x, m.y + pmYs[i], 28.0f, 24.0f, 0.16f, 0.20f, 0.28f, 0.95f, 0.84f, 0.66f, 0.25f, 0.90f);
					DrawBox(plus_x, m.y + pmYs[i], 28.0f, 24.0f, 0.16f, 0.20f, 0.28f, 0.95f, 0.84f, 0.66f, 0.25f, 0.90f);
				}
			}
			else
			{
				DrawBox(rx, m.y + 66.0f, 188.0f, 24.0f,
					g_cfg.auto_loot_enabled ? 0.12f : 0.24f, g_cfg.auto_loot_enabled ? 0.44f : 0.10f, g_cfg.auto_loot_enabled ? 0.20f : 0.12f, 0.94f,
					0.84f, 0.66f, 0.25f, 0.92f);
				DrawBox(minus_x, m.y + 66.0f, 28.0f, 24.0f, 0.16f, 0.20f, 0.28f, 0.95f, 0.84f, 0.66f, 0.25f, 0.90f);
				DrawBox(plus_x, m.y + 66.0f, 28.0f, 24.0f, 0.16f, 0.20f, 0.28f, 0.95f, 0.84f, 0.66f, 0.25f, 0.90f);

				const float cat_gap = 5.0f;
				const float cat_w = (rw - 2.0f * cat_gap) / 3.0f;
				const float cat_h = 20.0f;
				const float cat_y0 = m.y + 96.0f;
				for (int c = 0; c < platform::mobile::kAutoLootCategoryCount; ++c)
				{
					const int col = c % 3;
					const int row = c / 3;
					const float cx = rx + static_cast<float>(col) * (cat_w + cat_gap);
					const float cy = cat_y0 + static_cast<float>(row) * (cat_h + 4.0f);
					const bool on = (g_cfg.loot_mask & platform::mobile::GetAutoLootCategoryBit(c)) != 0u;
					DrawBox(cx, cy, cat_w, cat_h,
						on ? 0.14f : 0.09f, on ? 0.36f : 0.11f, on ? 0.20f : 0.16f, 0.94f,
						on ? 0.72f : 0.45f, on ? 0.90f : 0.38f, on ? 0.56f : 0.20f, 0.88f);
				}

				const float inp_y = m.y + 186.0f;
				const float add_w = 56.0f;
				const float inp_w = rw - add_w - 6.0f;
				DrawBox(rx, inp_y, inp_w, 24.0f,
					0.02f, 0.03f, 0.06f, 0.96f,
					g_name_input_focused ? 1.0f : 0.55f, g_name_input_focused ? 0.84f : 0.46f, g_name_input_focused ? 0.34f : 0.22f, 0.95f);
				DrawBox(rx + inp_w + 6.0f, inp_y, add_w, 24.0f,
					0.14f, 0.46f, 0.24f, 0.95f, 0.68f, 0.94f, 0.70f, 0.95f);

				const float chip_y0 = m.y + 216.0f;
				const float chip_w = (rw - 6.0f) * 0.5f;
				const float chip_h = 20.0f;
				const size_t shown = g_cfg.custom_item_names.size() < 8 ? g_cfg.custom_item_names.size() : 8;
				for (size_t i = 0; i < shown; ++i)
				{
					const int col = static_cast<int>(i % 2);
					const int row = static_cast<int>(i / 2);
					const float cx = rx + static_cast<float>(col) * (chip_w + 6.0f);
					const float cy = chip_y0 + static_cast<float>(row) * (chip_h + 4.0f);
					DrawBox(cx, cy, chip_w, chip_h, 0.12f, 0.14f, 0.20f, 0.94f, 0.66f, 0.54f, 0.24f, 0.85f);
					DrawBox(cx + chip_w - 20.0f, cy, 20.0f, chip_h, 0.64f, 0.14f, 0.16f, 0.94f, 0.96f, 0.78f, 0.42f, 0.90f);
				}
			}

			DrawBox(m.x + (m.w - 130.0f) * 0.5f, m.y + m.h - 32.0f, 130.0f, 24.0f, 0.14f, 0.44f, 0.22f, 0.95f, 0.86f, 0.72f, 0.34f, 0.96f);
		}
		EndRenderColor();

		if (g_pRenderText != NULL)
		{
			g_pRenderText->SetBgColor(0);
			g_pRenderText->SetFont(g_hFontBold);
			g_pRenderText->SetTextColor(active ? 225 : 230, active ? 255 : 210, active ? 230 : 150, 255);
			g_pRenderText->RenderText(static_cast<int>(pill_x), static_cast<int>(pill_y + 4.0f), active ? "AUTO ON" : "AUTO", static_cast<int>(pill_auto_w), 0, RT3_SORT_CENTER);
			g_pRenderText->SetTextColor(246, 206, 110, 255);
			g_pRenderText->RenderText(static_cast<int>(pill_x + pill_auto_w + 3.0f), static_cast<int>(pill_y + 4.0f), "CFG", static_cast<int>(pill_cfg_w), 0, RT3_SORT_CENTER);

			if (g_modal_open)
			{
				const ModalRect m = ComputeModalRect();
				const float rx = m.x + 14.0f;
				const float rw = m.w - 28.0f;
				const float tab_w = (m.w - 32.0f) * 0.5f;
				const float plus_x = m.x + m.w - 16.0f - 28.0f;
				const float minus_x = plus_x - 52.0f - 28.0f;

				g_pRenderText->SetFont(g_hFontBold);
				g_pRenderText->SetTextColor(246, 206, 110, 255);
				g_pRenderText->RenderText(static_cast<int>(rx), static_cast<int>(m.y + 10.0f), "AUTO ATAQUE & AUTO LOOT", static_cast<int>(rw - 30.0f), 0, RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 245, 230, 255);
				g_pRenderText->RenderText(static_cast<int>(m.x + m.w - 30.0f), static_cast<int>(m.y + 10.0f), "X", 24, 0, RT3_SORT_CENTER);

				g_pRenderText->SetTextColor(g_active_tab == 0 ? 255 : 190, g_active_tab == 0 ? 232 : 196, g_active_tab == 0 ? 148 : 210, 255);
				g_pRenderText->RenderText(static_cast<int>(m.x + 12.0f), static_cast<int>(m.y + 40.0f), "AUTO ATAQUE", static_cast<int>(tab_w), 0, RT3_SORT_CENTER);
				g_pRenderText->SetTextColor(g_active_tab == 1 ? 255 : 190, g_active_tab == 1 ? 232 : 196, g_active_tab == 1 ? 148 : 210, 255);
				g_pRenderText->RenderText(static_cast<int>(m.x + 20.0f + tab_w), static_cast<int>(m.y + 40.0f), "AUTO LOOT", static_cast<int>(tab_w), 0, RT3_SORT_CENTER);

				g_pRenderText->SetFont(g_hFont);
				if (g_active_tab == 0)
				{
					char buf[64];
					g_pRenderText->SetTextColor(235, 240, 248, 255);
					g_pRenderText->RenderText(static_cast<int>(rx + 8), static_cast<int>(m.y + 75), "Auto Attack", 180, 0, RT3_SORT_LEFT);
					g_pRenderText->SetTextColor(g_cfg.auto_attack_enabled ? 130 : 255, g_cfg.auto_attack_enabled ? 245 : 130, 140, 255);
					g_pRenderText->RenderText(static_cast<int>(m.x + m.w - 92), static_cast<int>(m.y + 75), g_cfg.auto_attack_enabled ? "LIGADO" : "DESLIGADO", 70, 0, RT3_SORT_RIGHT);

					std::snprintf(buf, sizeof(buf), "%d tiles", g_cfg.attack_range_tiles);
					g_pRenderText->SetTextColor(235, 240, 248, 255);
					g_pRenderText->RenderText(static_cast<int>(rx + 8), static_cast<int>(m.y + 107), "Alcance de Ataque", 180, 0, RT3_SORT_LEFT);
					g_pRenderText->SetTextColor(255, 224, 130, 255);
					g_pRenderText->RenderText(static_cast<int>(minus_x), static_cast<int>(m.y + 106), "-", 28, 0, RT3_SORT_CENTER);
					g_pRenderText->RenderText(static_cast<int>(minus_x + 28), static_cast<int>(m.y + 106), buf, 52, 0, RT3_SORT_CENTER);
					g_pRenderText->RenderText(static_cast<int>(plus_x), static_cast<int>(m.y + 106), "+", 28, 0, RT3_SORT_CENTER);

					g_pRenderText->SetTextColor(235, 240, 248, 255);
					g_pRenderText->RenderText(static_cast<int>(rx + 8), static_cast<int>(m.y + 139), "Usar Skill Selecionada", 180, 0, RT3_SORT_LEFT);
					g_pRenderText->SetTextColor(g_cfg.use_selected_skill ? 130 : 255, g_cfg.use_selected_skill ? 245 : 130, 140, 255);
					g_pRenderText->RenderText(static_cast<int>(m.x + m.w - 92), static_cast<int>(m.y + 139), g_cfg.use_selected_skill ? "SIM" : "BASICO", 70, 0, RT3_SORT_RIGHT);

					g_pRenderText->SetTextColor(235, 240, 248, 255);
					g_pRenderText->RenderText(static_cast<int>(rx + 8), static_cast<int>(m.y + 171), "Modo PvP (Atacar Players)", 190, 0, RT3_SORT_LEFT);
					g_pRenderText->SetTextColor(g_cfg.pvp_attack_players ? 255 : 185, g_cfg.pvp_attack_players ? 135 : 190, g_cfg.pvp_attack_players ? 115 : 205, 255);
					g_pRenderText->RenderText(static_cast<int>(m.x + m.w - 92), static_cast<int>(m.y + 171), g_cfg.pvp_attack_players ? "ATIVO" : "OFF", 70, 0, RT3_SORT_RIGHT);

					std::snprintf(buf, sizeof(buf), "%d%%", g_cfg.auto_potion_hp_pct);
					g_pRenderText->SetTextColor(235, 240, 248, 255);
					g_pRenderText->RenderText(static_cast<int>(rx + 8), static_cast<int>(m.y + 205), g_cfg.auto_potion_hp ? "[X] Auto HP (Q)" : "[ ] Auto HP (Q)", 180, 0, RT3_SORT_LEFT);
					g_pRenderText->SetTextColor(255, 224, 130, 255);
					g_pRenderText->RenderText(static_cast<int>(minus_x), static_cast<int>(m.y + 205), "-", 28, 0, RT3_SORT_CENTER);
					g_pRenderText->RenderText(static_cast<int>(minus_x + 28), static_cast<int>(m.y + 205), buf, 52, 0, RT3_SORT_CENTER);
					g_pRenderText->RenderText(static_cast<int>(plus_x), static_cast<int>(m.y + 205), "+", 28, 0, RT3_SORT_CENTER);

					std::snprintf(buf, sizeof(buf), "%d%%", g_cfg.auto_potion_mp_pct);
					g_pRenderText->SetTextColor(235, 240, 248, 255);
					g_pRenderText->RenderText(static_cast<int>(rx + 8), static_cast<int>(m.y + 239), g_cfg.auto_potion_mp ? "[X] Auto MP (W)" : "[ ] Auto MP (W)", 180, 0, RT3_SORT_LEFT);
					g_pRenderText->SetTextColor(255, 224, 130, 255);
					g_pRenderText->RenderText(static_cast<int>(minus_x), static_cast<int>(m.y + 239), "-", 28, 0, RT3_SORT_CENTER);
					g_pRenderText->RenderText(static_cast<int>(minus_x + 28), static_cast<int>(m.y + 239), buf, 52, 0, RT3_SORT_CENTER);
					g_pRenderText->RenderText(static_cast<int>(plus_x), static_cast<int>(m.y + 239), "+", 28, 0, RT3_SORT_CENTER);
				}
				else
				{
					char buf[64];
					g_pRenderText->SetTextColor(255, 250, 238, 255);
					g_pRenderText->RenderText(static_cast<int>(rx), static_cast<int>(m.y + 72), g_cfg.auto_loot_enabled ? "AUTO LOOT: LIGADO" : "AUTO LOOT: DESLIGADO", 188, 0, RT3_SORT_CENTER);

					std::snprintf(buf, sizeof(buf), "%d tiles", g_cfg.loot_range_tiles);
					g_pRenderText->SetTextColor(255, 224, 130, 255);
					g_pRenderText->RenderText(static_cast<int>(minus_x), static_cast<int>(m.y + 72), "-", 28, 0, RT3_SORT_CENTER);
					g_pRenderText->RenderText(static_cast<int>(minus_x + 28), static_cast<int>(m.y + 72), buf, 52, 0, RT3_SORT_CENTER);
					g_pRenderText->RenderText(static_cast<int>(plus_x), static_cast<int>(m.y + 72), "+", 28, 0, RT3_SORT_CENTER);

					const float cat_gap = 5.0f;
					const float cat_w = (rw - 2.0f * cat_gap) / 3.0f;
					const float cat_h = 20.0f;
					const float cat_y0 = m.y + 96.0f;
					for (int c = 0; c < platform::mobile::kAutoLootCategoryCount; ++c)
					{
						const int col = c % 3;
						const int row = c / 3;
						const float cx = rx + static_cast<float>(col) * (cat_w + cat_gap);
						const float cy = cat_y0 + static_cast<float>(row) * (cat_h + 4.0f);
						const bool on = (g_cfg.loot_mask & platform::mobile::GetAutoLootCategoryBit(c)) != 0u;
						std::snprintf(buf, sizeof(buf), "%s %s", on ? "[X]" : "[ ]", platform::mobile::GetAutoLootCategoryLabel(c));
						g_pRenderText->SetTextColor(on ? 230 : 185, on ? 255 : 192, on ? 235 : 206, 255);
						g_pRenderText->RenderText(static_cast<int>(cx + 4), static_cast<int>(cy + 4), buf, static_cast<int>(cat_w - 6), 0, RT3_SORT_LEFT);
					}

					g_pRenderText->SetTextColor(246, 206, 110, 255);
					g_pRenderText->RenderText(static_cast<int>(rx), static_cast<int>(m.y + 170), "Coletar por Nome (qualquer nivel +0..+15):", static_cast<int>(rw), 0, RT3_SORT_LEFT);

					const float inp_y = m.y + 186.0f;
					const float add_w = 56.0f;
					const float inp_w = rw - add_w - 6.0f;
					if (g_name_input_buf.empty())
					{
						g_pRenderText->SetTextColor(145, 154, 172, 230);
						g_pRenderText->RenderText(static_cast<int>(rx + 6), static_cast<int>(inp_y + 6),
							g_name_input_focused ? "Digite o nome do item e Enter..." : "Clique para digitar nome do item...",
							static_cast<int>(inp_w - 12), 0, RT3_SORT_LEFT);
					}
					else
					{
						std::string disp = g_name_input_buf + (g_name_input_focused ? "_" : "");
						g_pRenderText->SetTextColor(255, 248, 224, 255);
						g_pRenderText->RenderText(static_cast<int>(rx + 6), static_cast<int>(inp_y + 6), disp.c_str(), static_cast<int>(inp_w - 12), 0, RT3_SORT_LEFT);
					}
					g_pRenderText->SetTextColor(245, 255, 246, 255);
					g_pRenderText->RenderText(static_cast<int>(rx + inp_w + 6.0f), static_cast<int>(inp_y + 6), "+ ADD", static_cast<int>(add_w), 0, RT3_SORT_CENTER);

					const float chip_y0 = m.y + 216.0f;
					const float chip_w = (rw - 6.0f) * 0.5f;
					const float chip_h = 20.0f;
					const size_t shown = g_cfg.custom_item_names.size() < 8 ? g_cfg.custom_item_names.size() : 8;
					for (size_t i = 0; i < shown; ++i)
					{
						const int col = static_cast<int>(i % 2);
						const int row = static_cast<int>(i / 2);
						const float cx = rx + static_cast<float>(col) * (chip_w + 6.0f);
						const float cy = chip_y0 + static_cast<float>(row) * (chip_h + 4.0f);
						g_pRenderText->SetTextColor(240, 236, 224, 255);
						g_pRenderText->RenderText(static_cast<int>(cx + 5), static_cast<int>(cy + 4), g_cfg.custom_item_names[i].c_str(), static_cast<int>(chip_w - 26), 0, RT3_SORT_LEFT);
						g_pRenderText->SetTextColor(255, 242, 232, 255);
						g_pRenderText->RenderText(static_cast<int>(cx + chip_w - 20.0f), static_cast<int>(cy + 4), "X", 20, 0, RT3_SORT_CENTER);
					}
				}

				g_pRenderText->SetFont(g_hFontBold);
				g_pRenderText->SetTextColor(245, 255, 246, 255);
				g_pRenderText->RenderText(static_cast<int>(m.x + (m.w - 130.0f) * 0.5f), static_cast<int>(m.y + m.h - 26.0f), "SALVAR E FECHAR", 130, 0, RT3_SORT_CENTER);
				g_pRenderText->SetFont(g_hFont);
			}
		}

		DisableAlphaBlend();
	}
} // namespace win32_helper
} // namespace platform

#endif

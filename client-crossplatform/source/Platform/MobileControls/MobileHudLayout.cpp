#include "Platform/MobileControls/MobileHudLayout.h"

namespace platform
{
namespace mobile
{
	namespace
	{
		constexpr float kClassicBottomBarHeight = 56.0f;

		float ClampFloat(float value, float min_v, float max_v)
		{
			if (value < min_v)
			{
				return min_v;
			}
			if (value > max_v)
			{
				return max_v;
			}
			return value;
		}
	} // namespace

	MobileHudLayout::MobileHudLayout()
		: stored_pressed_{}
		, stored_toggle_{}
		, stored_badge_{}
	{
		for (int i = 0; i < kMaxHudButtons; ++i)
		{
			stored_badge_[i] = -1;
		}
	}

	void MobileHudLayout::SetConfig(const HudLayoutConfig& config)
	{
		config_ = config;
		config_.hud_scale = ClampFloat(config_.hud_scale, 0.70f, 1.35f);
		config_.hud_opacity = ClampFloat(config_.hud_opacity, 0.20f, 1.00f);
		if (config_.safe_area.left < 0.0f) config_.safe_area.left = 0.0f;
		if (config_.safe_area.right < 0.0f) config_.safe_area.right = 0.0f;
		if (config_.safe_area.top < 0.0f) config_.safe_area.top = 0.0f;
		if (config_.safe_area.bottom < 0.0f) config_.safe_area.bottom = 0.0f;
	}

	const HudLayoutConfig& MobileHudLayout::GetConfig() const
	{
		return config_;
	}

	int MobileHudLayout::FindButtonIndex(HudButtonId id) const
	{
		for (int i = 0; i < layout_.button_count; ++i)
		{
			if (layout_.buttons[i].id == id)
			{
				return i;
			}
		}
		return -1;
	}

	void MobileHudLayout::AddButton(HudButtonId id, float x, float y, float w, float h, const char* label)
	{
		if (layout_.button_count >= kMaxHudButtons)
		{
			return;
		}
		const int raw_id = static_cast<int>(id);
		HudButtonSlot& slot = layout_.buttons[layout_.button_count++];
		slot.id = id;
		slot.bounds = TouchRect{ x, y, w, h };
		slot.visible = true;
		slot.enabled = true;
		slot.label = label;
		if (raw_id >= 0 && raw_id < kMaxHudButtons)
		{
			slot.pressed = stored_pressed_[raw_id];
			slot.active_toggle = stored_toggle_[raw_id];
			slot.badge_count = stored_badge_[raw_id];
		}
	}

	void MobileHudLayout::CaptureButtonStates(bool* out_pressed, bool* out_toggle, int* out_badge) const
	{
		for (int i = 0; i < kMaxHudButtons; ++i)
		{
			out_pressed[i] = stored_pressed_[i];
			out_toggle[i] = stored_toggle_[i];
			out_badge[i] = stored_badge_[i];
		}
	}

	void MobileHudLayout::RestoreButtonStates(const bool* pressed, const bool* toggle, const int* badge)
	{
		for (int i = 0; i < kMaxHudButtons; ++i)
		{
			stored_pressed_[i] = pressed[i];
			stored_toggle_[i] = toggle[i];
			stored_badge_[i] = badge[i];
		}
	}

	void MobileHudLayout::UpdateContext(const HudVisibilityContext& ctx)
	{
		const float width = ctx.virtual_width > 320.0f ? ctx.virtual_width : 640.0f;
		const float height = ctx.virtual_height > 240.0f ? ctx.virtual_height : 480.0f;

		bool prev_pressed[kMaxHudButtons];
		bool prev_toggle[kMaxHudButtons];
		int prev_badge[kMaxHudButtons];
		CaptureButtonStates(prev_pressed, prev_toggle, prev_badge);

		layout_ = HudComputedLayout{};
		layout_.opacity = ClampFloat(config_.hud_opacity, 0.20f, 1.00f);
		right_panel_open_ = ctx.in_main_scene && ctx.right_panel_open;

		if (!ctx.in_main_scene || ctx.modal_or_chat_open)
		{
			ClearAllButtonPresses();
			return;
		}

		RestoreButtonStates(prev_pressed, prev_toggle, prev_badge);

		// Auto-shrink on narrow 4:3 viewports so left joystick and right cluster never collide.
		float scale = ClampFloat(config_.hud_scale, 0.70f, 1.35f);
		if (width <= 680.0f && scale > 0.85f)
		{
			scale = 0.85f;
		}

		// Keep generous horizontal clearance on widescreen phones so right-hand controls
		// stay well away from the Android navigation bar / screen edge.
		float safe_left = config_.safe_area.left;
		float safe_right = config_.safe_area.right;
		if (width >= 760.0f)
		{
			if (safe_left < 28.0f) safe_left = 28.0f;
			if (safe_right < 44.0f) safe_right = 44.0f;
		}
		const float safe_top = config_.safe_area.top;
		const float bottom_edge = height - (kClassicBottomBarHeight + config_.safe_area.bottom);
		const float right_edge = width - safe_right;

		layout_.hud_visible = true;
		layout_.joystick_visible = true;

		const float outer_r = 48.0f * scale;
		const float knob_r = 19.0f * scale;
		layout_.joystick.outer_radius = outer_r;
		layout_.joystick.knob_radius = knob_r;
		layout_.joystick.center_x = safe_left + outer_r + 8.0f;
		layout_.joystick.center_y = bottom_edge - outer_r - 8.0f;

		// Move MENU/CHAT to top-left when a right-side MU panel is open so
		// close (X) and equipment slots on the right edge are never blocked.
		const float menu_w = 52.0f * scale;
		const float menu_h = 30.0f * scale;
		const float gap = 6.0f * scale;
		const float chat_w = 52.0f * scale;
		const bool dock_top_left = ctx.right_panel_open && config_.hide_right_cluster_when_panel_open;
		if (dock_top_left)
		{
			AddButton(HudButtonId::MenuToggle, safe_left, safe_top, menu_w, menu_h, "MENU");
			SetButtonToggle(HudButtonId::MenuToggle, menu_expanded_);
			AddButton(HudButtonId::ChatOpen, safe_left + menu_w + gap, safe_top, chat_w, menu_h, "CHAT");
			const float close_w = 62.0f * scale;
			AddButton(HudButtonId::CloseActivePanel, safe_left + menu_w + gap + chat_w + gap, safe_top, close_w, menu_h, "FECHAR");
		}
		else
		{
			AddButton(HudButtonId::MenuToggle, right_edge - menu_w, safe_top, menu_w, menu_h, "MENU");
			SetButtonToggle(HudButtonId::MenuToggle, menu_expanded_);
			AddButton(HudButtonId::ChatOpen, right_edge - menu_w - gap - chat_w, safe_top, chat_w, menu_h, "CHAT");
		}

		const float pot_size = 32.0f * scale;
		if (menu_expanded_ && !dock_top_left)
		{
			const float sc_w = 38.0f * scale;
			const float sc_h = 26.0f * scale;
			const float sc_gap = 4.0f * scale;
			const float sc_right = right_edge - pot_size - gap;
			const float row1_y = safe_top + menu_h + gap;
			const float row2_y = row1_y + sc_h + sc_gap;

			const HudButtonId row1_ids[6] = {
				HudButtonId::ShortcutGuild,
				HudButtonId::ShortcutParty,
				HudButtonId::ShortcutCharacter,
				HudButtonId::ShortcutInventory,
				HudButtonId::ShortcutMinimap,
				HudButtonId::ShortcutMap
			};
			const char* row1_labels[6] = { "GLD", "PTY", "CHAR", "INV", "MINI", "MAP" };
			float rx = sc_right - sc_w;
			for (int i = 0; i < 6; ++i)
			{
				AddButton(row1_ids[i], rx, row1_y, sc_w, sc_h, row1_labels[i]);
				rx -= (sc_w + sc_gap);
			}

			const HudButtonId row2_ids[6] = {
				HudButtonId::ShortcutSystemMenu,
				HudButtonId::ShortcutCamReset,
				HudButtonId::ShortcutCtrlPvp,
				HudButtonId::ShortcutAltNames,
				HudButtonId::ShortcutAutoAttack,
				HudButtonId::ShortcutCommand
			};
			const char* row2_labels[6] = { "ESC", "CAM", "PVP", "ALT", "AUTO", "CMD" };
			rx = sc_right - sc_w;
			for (int i = 0; i < 6; ++i)
			{
				AddButton(row2_ids[i], rx, row2_y, sc_w, sc_h, row2_labels[i]);
				rx -= (sc_w + sc_gap);
			}

			const float row3_y = row2_y + sc_h + sc_gap;
			AddButton(HudButtonId::ShortcutSmartHunt, sc_right - sc_w, row3_y, sc_w, sc_h, "HUNT");
			AddButton(HudButtonId::ShortcutHudStyle, sc_right - 2.0f * sc_w - sc_gap, row3_y, sc_w, sc_h, "HUD");
			AddButton(HudButtonId::ShortcutAutoLoot, sc_right - 3.0f * sc_w - 2.0f * sc_gap, row3_y, sc_w, sc_h, "LOOT");
			AddButton(HudButtonId::ShortcutLegacyTree, sc_right - 4.0f * sc_w - 3.0f * sc_gap, row3_y, sc_w, sc_h, "LEG");
		}

		if (customizer_open_ && !dock_top_left)
		{
			const float panel_w = 256.0f;
			const float panel_h = 204.0f;
			const float panel_x = (width - panel_w) * 0.5f;
			const float panel_y = safe_top + 6.0f;
			layout_.customizer_open = true;
			layout_.customizer_panel_bounds = TouchRect{ panel_x, panel_y, panel_w, panel_h };

			const float pm_w = 28.0f;
			const float pm_h = 22.0f;
			const float plus_x = panel_x + panel_w - 10.0f - pm_w;
			const float minus_x = plus_x - 44.0f - pm_w;

			AddButton(HudButtonId::CustomizerSizeDown, minus_x, panel_y + 24.0f, pm_w, pm_h, "-");
			AddButton(HudButtonId::CustomizerSizeUp, plus_x, panel_y + 24.0f, pm_w, pm_h, "+");
			AddButton(HudButtonId::CustomizerFontDown, minus_x, panel_y + 52.0f, pm_w, pm_h, "-");
			AddButton(HudButtonId::CustomizerFontUp, plus_x, panel_y + 52.0f, pm_w, pm_h, "+");
			AddButton(HudButtonId::CustomizerZoomDown, minus_x, panel_y + 80.0f, pm_w, pm_h, "-");
			AddButton(HudButtonId::CustomizerZoomUp, plus_x, panel_y + 80.0f, pm_w, pm_h, "+");
			AddButton(HudButtonId::CustomizerOpacityDown, minus_x, panel_y + 108.0f, pm_w, pm_h, "-");
			AddButton(HudButtonId::CustomizerOpacityUp, plus_x, panel_y + 108.0f, pm_w, pm_h, "+");

			const float swatch_w = 32.0f;
			const float swatch_h = 24.0f;
			const float swatch_gap = 6.0f;
			const float swatches_total = 6.0f * swatch_w + 5.0f * swatch_gap;
			float sw_x = panel_x + (panel_w - swatches_total) * 0.5f;
			const float sw_y = panel_y + 140.0f;
			const HudButtonId swatch_ids[6] = {
				HudButtonId::CustomizerColor0,
				HudButtonId::CustomizerColor1,
				HudButtonId::CustomizerColor2,
				HudButtonId::CustomizerColor3,
				HudButtonId::CustomizerColor4,
				HudButtonId::CustomizerColor5
			};
			for (int s = 0; s < 6; ++s)
			{
				AddButton(swatch_ids[s], sw_x, sw_y, swatch_w, swatch_h, "");
				sw_x += swatch_w + swatch_gap;
			}

			const float footer_y = panel_y + 172.0f;
			const float footer_h = 24.0f;
			const float footer_gap = 8.0f;
			const float joy_w = 78.0f;
			const float reset_w = 72.0f;
			const float close_w = 68.0f;
			const float footer_x = panel_x + (panel_w - (joy_w + reset_w + close_w + 2.0f * footer_gap)) * 0.5f;
			AddButton(HudButtonId::CustomizerJoyMode, footer_x, footer_y, joy_w, footer_h, "JOY");
			AddButton(HudButtonId::CustomizerReset, footer_x + joy_w + footer_gap, footer_y, reset_w, footer_h, "PADRAO");
			AddButton(HudButtonId::CustomizerClose, footer_x + joy_w + reset_w + 2.0f * footer_gap, footer_y, close_w, footer_h, "OK");
		}

		if (auto_loot_panel_open_ && !dock_top_left)
		{
			const float panel_w = 272.0f;
			const float panel_h = 228.0f;
			const float panel_x = (width - panel_w) * 0.5f;
			const float panel_y = safe_top + 6.0f;
			layout_.auto_loot_panel_open = true;
			layout_.auto_loot_panel_bounds = TouchRect{ panel_x, panel_y, panel_w, panel_h };

			AddButton(HudButtonId::AutoLootMasterToggle, panel_x + 12.0f, panel_y + 24.0f, panel_w - 24.0f, 24.0f, "AUTO LOOT");

			const float cat_gap = 6.0f;
			const float cat_w = (panel_w - 24.0f - cat_gap) * 0.5f;
			const float cat_h = 22.0f;
			const float cat_y0 = panel_y + 54.0f;
			const HudButtonId cat_ids[9] = {
				HudButtonId::AutoLootCat0,
				HudButtonId::AutoLootCat1,
				HudButtonId::AutoLootCat2,
				HudButtonId::AutoLootCat3,
				HudButtonId::AutoLootCat4,
				HudButtonId::AutoLootCat5,
				HudButtonId::AutoLootCat6,
				HudButtonId::AutoLootCat7,
				HudButtonId::AutoLootCat8
			};
			const char* cat_labels[9] = {
				"Zen", "Joias", "Excelentes", "Ancient",
				"Pocoes", "Equipamentos", "Livros/Orbs", "Evento/Box",
				"Pegar Tudo"
			};
			for (int c = 0; c < 9; ++c)
			{
				const int col = c % 2;
				const int row = c / 2;
				const float cx = panel_x + 12.0f + static_cast<float>(col) * (cat_w + cat_gap);
				const float cy = cat_y0 + static_cast<float>(row) * (cat_h + 4.0f);
				const float cw = (c == 8) ? (panel_w - 24.0f) : cat_w;
				AddButton(cat_ids[c], cx, cy, cw, cat_h, cat_labels[c]);
			}

			AddButton(HudButtonId::AutoLootClose, panel_x + (panel_w - 84.0f) * 0.5f, panel_y + panel_h - 30.0f, 84.0f, 24.0f, "OK");
		}

		if (ctx.right_panel_open && config_.hide_right_cluster_when_panel_open)
		{
			return;
		}

		const float atk_size = 60.0f * scale;
		const float sub_size = 38.0f * scale;
		const float skill_size = 34.0f * scale;

		// Primary Attack/Skill button anchored bottom-right above classic bar.
		const float atk_x = right_edge - atk_size;
		const float atk_y = bottom_edge - atk_size;
		AddButton(HudButtonId::AttackSkill, atk_x, atk_y, atk_size, atk_size, "ATK");

		// Target Cycle (left of Attack) and Loot Pickup (above-left of Attack).
		const float tgt_x = atk_x - gap - sub_size;
		const float tgt_y = bottom_edge - sub_size;
		AddButton(HudButtonId::TargetCycle, tgt_x, tgt_y, sub_size, sub_size, "TGT");

		const float loot_x = tgt_x;
		const float loot_y = tgt_y - gap - sub_size;
		AddButton(HudButtonId::LootPickup, loot_x, loot_y, sub_size, sub_size, "LOOT");

		// Potion column Q/W/E/R stacked cleanly above AttackSkill, below MenuToggle.
		const float pot_x = right_edge - pot_size;
		float pot_y = atk_y - gap - pot_size;
		const char* pot_labels[4] = { "R", "E", "W", "Q" };
		const HudButtonId pot_ids[4] = {
			HudButtonId::PotionR,
			HudButtonId::PotionE,
			HudButtonId::PotionW,
			HudButtonId::PotionQ
		};
		for (int i = 0; i < 4; ++i)
		{
			if (pot_y >= (safe_top + menu_h + gap))
			{
				AddButton(pot_ids[i], pot_x, pot_y, pot_size, pot_size, pot_labels[i]);
			}
			pot_y -= (pot_size + gap);
		}

		// Quick Skill slots S1..S4 in a horizontal strip left of the potion column, above Loot/Target.
		const float skills_right = pot_x - gap;
		const float skills_y = loot_y - gap - skill_size;
		const char* skill_labels[4] = { "S4", "S3", "S2", "S1" };
		const HudButtonId skill_ids[4] = {
			HudButtonId::SkillSlot4,
			HudButtonId::SkillSlot3,
			HudButtonId::SkillSlot2,
			HudButtonId::SkillSlot1
		};
		float sx = skills_right - skill_size;
		for (int i = 0; i < 4; ++i)
		{
			AddButton(skill_ids[i], sx, skills_y, skill_size, skill_size, skill_labels[i]);
			sx -= (skill_size + gap);
		}
	}

	const HudComputedLayout& MobileHudLayout::GetLayout() const
	{
		return layout_;
	}

	HudButtonId MobileHudLayout::HitTestButton(float x, float y) const
	{
		if (!layout_.hud_visible)
		{
			return HudButtonId::None;
		}
		for (int i = 0; i < layout_.button_count; ++i)
		{
			const HudButtonSlot& slot = layout_.buttons[i];
			if (slot.visible && slot.enabled && slot.bounds.Contains(x, y))
			{
				return slot.id;
			}
		}
		return HudButtonId::None;
	}

	bool MobileHudLayout::HitTestJoystick(float x, float y) const
	{
		if (!layout_.hud_visible || !layout_.joystick_visible)
		{
			return false;
		}
		const float r = layout_.joystick.outer_radius * 1.15f;
		const float dx = x - layout_.joystick.center_x;
		const float dy = y - layout_.joystick.center_y;
		return (dx * dx + dy * dy) <= (r * r);
	}

	TouchRouteDecision MobileHudLayout::RouteTouch(int32_t pointer_id, float x, float y) const
	{
		(void)pointer_id;
		TouchRouteDecision decision;
		if (!layout_.hud_visible)
		{
			decision.owner = TouchOwner::WorldTap;
			decision.owner_tag = -1;
			decision.consumed = false;
			return decision;
		}

		const HudButtonId hit_btn = HitTestButton(x, y);
		if (hit_btn != HudButtonId::None)
		{
			decision.owner = TouchOwner::HudButton;
			decision.owner_tag = static_cast<int32_t>(hit_btn);
			decision.consumed = true;
			return decision;
		}

		if (HitTestJoystick(x, y))
		{
			decision.owner = TouchOwner::HudJoystick;
			decision.owner_tag = 0;
			decision.consumed = true;
			return decision;
		}

		if (layout_.customizer_open && layout_.customizer_panel_bounds.Contains(x, y))
		{
			decision.owner = TouchOwner::HudButton;
			decision.owner_tag = 0;
			decision.consumed = true;
			return decision;
		}

		if (layout_.auto_loot_panel_open && layout_.auto_loot_panel_bounds.Contains(x, y))
		{
			decision.owner = TouchOwner::HudButton;
			decision.owner_tag = 0;
			decision.consumed = true;
			return decision;
		}

		decision.owner = TouchOwner::WorldTap;
		decision.owner_tag = -1;
		decision.consumed = false;
		return decision;
	}

	void MobileHudLayout::SetButtonPressed(HudButtonId id, bool pressed)
	{
		const int raw = static_cast<int>(id);
		if (raw >= 0 && raw < kMaxHudButtons)
		{
			stored_pressed_[raw] = pressed;
		}
		const int idx = FindButtonIndex(id);
		if (idx >= 0)
		{
			layout_.buttons[idx].pressed = pressed;
		}
	}

	void MobileHudLayout::SetButtonBadge(HudButtonId id, int count)
	{
		const int raw = static_cast<int>(id);
		if (raw >= 0 && raw < kMaxHudButtons)
		{
			stored_badge_[raw] = count;
		}
		const int idx = FindButtonIndex(id);
		if (idx >= 0)
		{
			layout_.buttons[idx].badge_count = count;
		}
	}

	void MobileHudLayout::SetButtonToggle(HudButtonId id, bool active)
	{
		const int raw = static_cast<int>(id);
		if (raw >= 0 && raw < kMaxHudButtons)
		{
			stored_toggle_[raw] = active;
		}
		const int idx = FindButtonIndex(id);
		if (idx >= 0)
		{
			layout_.buttons[idx].active_toggle = active;
		}
	}

	void MobileHudLayout::SetMenuExpanded(bool expanded)
	{
		menu_expanded_ = expanded;
		SetButtonToggle(HudButtonId::MenuToggle, expanded);
	}

	bool MobileHudLayout::IsMenuExpanded() const
	{
		return menu_expanded_;
	}

	void MobileHudLayout::SetHudCustomizerOpen(bool open)
	{
		customizer_open_ = open;
		if (open)
		{
			auto_loot_panel_open_ = false;
		}
		SetButtonToggle(HudButtonId::ShortcutHudStyle, open);
		SetButtonToggle(HudButtonId::ShortcutAutoLoot, auto_loot_panel_open_);
	}

	bool MobileHudLayout::IsHudCustomizerOpen() const
	{
		return customizer_open_;
	}

	void MobileHudLayout::SetAutoLootPanelOpen(bool open)
	{
		auto_loot_panel_open_ = open;
		if (open)
		{
			customizer_open_ = false;
		}
		SetButtonToggle(HudButtonId::ShortcutAutoLoot, open);
		SetButtonToggle(HudButtonId::ShortcutHudStyle, customizer_open_);
	}

	bool MobileHudLayout::IsAutoLootPanelOpen() const
	{
		return auto_loot_panel_open_;
	}

	bool MobileHudLayout::IsRightPanelOpen() const
	{
		return right_panel_open_;
	}

	void MobileHudLayout::ClearAllButtonPresses()
	{
		for (int i = 0; i < kMaxHudButtons; ++i)
		{
			stored_pressed_[i] = false;
		}
		for (int i = 0; i < layout_.button_count; ++i)
		{
			layout_.buttons[i].pressed = false;
		}
	}
} // namespace mobile
} // namespace platform

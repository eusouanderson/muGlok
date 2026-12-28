#include "stdafx.h"
#include "Platform/MobileControls/MobileHudOverlay.h"
#include "Platform/MobileControls/MobileControlsBridge.h"
#include "Platform/MobileControls/MobileHudStyle.h"
#include "Platform/RenderBackend.h"
#include "Platform/RenderColorCompat.h"
#include "ZzzOpenglUtil.h"
#include "UIControls.h"

#include <cmath>
#include <cstdio>

extern float CameraAngle[3];
extern HFONT g_hFont;
extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
extern unsigned int WindowHeight;

namespace platform
{
namespace mobile
{
	namespace
	{
		void DrawFilledPanel(float x, float y, float w, float h, float r, float g, float b, float a, float virtual_radius)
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

		void DrawBorderedPanel(
			float x, float y, float w, float h,
			const HudRgba& fill, const HudRgba& border,
			float alpha_scale, float radius, float border_pad = 1.4f)
		{
			DrawFilledPanel(
				x - border_pad,
				y - border_pad,
				w + border_pad * 2.0f,
				h + border_pad * 2.0f,
				border.r, border.g, border.b, border.a * alpha_scale,
				radius + border_pad);
			DrawFilledPanel(
				x, y, w, h,
				fill.r, fill.g, fill.b, fill.a * alpha_scale,
				radius);
		}

		bool IsColorSwatchButton(HudButtonId id, int* out_index)
		{
			const int raw = static_cast<int>(id);
			const int first = static_cast<int>(HudButtonId::CustomizerColor0);
			if (raw >= first && raw < first + kHudColorThemeCount)
			{
				if (out_index != nullptr) *out_index = raw - first;
				return true;
			}
			return false;
		}

		bool IsCustomizerChromeButton(HudButtonId id)
		{
			return id == HudButtonId::CustomizerSizeDown
				|| id == HudButtonId::CustomizerSizeUp
				|| id == HudButtonId::CustomizerFontDown
				|| id == HudButtonId::CustomizerFontUp
				|| id == HudButtonId::CustomizerZoomDown
				|| id == HudButtonId::CustomizerZoomUp
				|| id == HudButtonId::CustomizerOpacityDown
				|| id == HudButtonId::CustomizerOpacityUp
				|| id == HudButtonId::CustomizerJoyMode
				|| id == HudButtonId::CustomizerReset
				|| id == HudButtonId::CustomizerClose;
		}

#if defined(__ANDROID__)
		struct ScaledFontCacheSlot
		{
			HFONT handle = NULL;
			int pixel_height = 0;
		};

		constexpr int kScaledFontCacheSize = 6;
		ScaledFontCacheSlot g_scaled_font_cache[kScaledFontCacheSize];
		int g_scaled_font_next_evict = 0;

		HFONT GetScaledHudButtonFont(float hud_font_scale, float* out_virtual_height)
		{
			const float wh = (WindowHeight > 0) ? static_cast<float>(WindowHeight) : 720.0f;
			float base_px = wh * 0.022f;
			if (base_px < 12.0f) base_px = 12.0f;
			int target_px = static_cast<int>(std::lround(base_px * hud_font_scale));
			if (target_px < 10) target_px = 10;
			if (target_px > 46) target_px = 46;

			HFONT found = NULL;
			for (int i = 0; i < kScaledFontCacheSize; ++i)
			{
				if (g_scaled_font_cache[i].handle != NULL && g_scaled_font_cache[i].pixel_height == target_px)
				{
					found = g_scaled_font_cache[i].handle;
					break;
				}
			}

			if (found == NULL)
			{
				int slot = -1;
				for (int i = 0; i < kScaledFontCacheSize; ++i)
				{
					if (g_scaled_font_cache[i].handle == NULL)
					{
						slot = i;
						break;
					}
				}
				if (slot < 0)
				{
					slot = g_scaled_font_next_evict;
					g_scaled_font_next_evict = (g_scaled_font_next_evict + 1) % kScaledFontCacheSize;
					DeleteObject(reinterpret_cast<HGDIOBJ>(g_scaled_font_cache[slot].handle));
					g_scaled_font_cache[slot].handle = NULL;
				}
				found = CreateFont(
					target_px, 0, 0, 0, FW_BOLD, 0, 0, 0,
					DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
					DEFAULT_PITCH | FF_DONTCARE, NULL);
				g_scaled_font_cache[slot].handle = found;
				g_scaled_font_cache[slot].pixel_height = target_px;
			}
			const float rate_y = (g_fScreenRate_y > 0.01f) ? g_fScreenRate_y : 1.0f;
			if (out_virtual_height != nullptr)
			{
				*out_virtual_height = static_cast<float>(target_px) / rate_y;
			}
			return (found != NULL) ? found : g_hFont;
		}
#else
		HFONT GetScaledHudButtonFont(float /*hud_font_scale*/, float* out_virtual_height)
		{
			if (out_virtual_height != nullptr)
			{
				*out_virtual_height = 10.0f;
			}
			return g_hFont;
		}
#endif
	} // namespace

	void RenderMobileHudOverlay()
	{
		const HudComputedLayout& layout = GetHudLayout().GetLayout();
		if (!layout.hud_visible)
		{
			return;
		}

		const MobilePreferences& prefs = GetMobilePreferences();
		const HudThemePalette& theme = GetHudThemePalette(prefs.hud_color_theme);
		const float alpha = layout.opacity;
		const platform::combat::CombatHudFormattedView& combat_view = GetCombatHudIndicators().GetView();
		const platform::automation::SmartHuntPanelView& hunt_view = GetSmartHuntPanelModel().GetView();
		const float banner_w = 210.0f;
		const float banner_h = 26.0f;
		const float banner_x = (GetMobileHudVirtualWidth() - banner_w) * 0.5f;
		const float banner_y = 8.0f;
		const float hunt_x = 12.0f;
		const float hunt_y = 10.0f;
		const float hunt_w = 190.0f;
		const float hunt_h = 38.0f;
		EnableAlphaTest();

		// Compact top-center real combat indicator banner (hidden while customizer occupies top-center)
		if (combat_view.has_banner && !layout.customizer_open)
		{
			DrawFilledPanel(banner_x, banner_y, banner_w, banner_h, 0.07f, 0.09f, 0.14f, alpha * 0.80f, 6.0f);
		}
		// Compact collapsible Smart Hunt monitor panel (top-left)
		if (hunt_view.visible)
		{
			DrawFilledPanel(hunt_x, hunt_y, hunt_w, hunt_h, 0.06f, 0.11f, 0.09f, alpha * 0.86f, 6.0f);
		}

		// Compact AUTO ON status pill (top-left when no right panel blocks it)
		const bool show_auto_pill = GetCombatCluster().IsAutoAttackActive()
			&& !(layout.button_count == 3 && layout.buttons[2].id == HudButtonId::CloseActivePanel);
		const float auto_pill_x = 18.0f;
		const float auto_pill_y = hunt_view.visible ? (hunt_y + hunt_h + 6.0f) : 10.0f;
		const float auto_pill_w = 66.0f;
		const float auto_pill_h = 20.0f;
		if (show_auto_pill)
		{
			DrawBorderedPanel(
				auto_pill_x, auto_pill_y, auto_pill_w, auto_pill_h,
				HudRgba{ 0.10f, 0.42f, 0.19f, 0.90f },
				HudRgba{ 0.58f, 0.94f, 0.64f, 0.95f },
				1.0f, 6.0f, 1.2f);
		}

		// Customizer panel backdrop (Obsidian & Antique Gold)
		if (layout.customizer_open)
		{
			const TouchRect& p = layout.customizer_panel_bounds;
			const HudRgba panel_bg{ 0.06f, 0.07f, 0.10f, 0.94f };
			const HudRgba panel_border{ 0.82f, 0.65f, 0.25f, 0.95f };
			DrawBorderedPanel(p.x, p.y, p.width, p.height, panel_bg, panel_border, 1.0f, 8.0f, 1.6f);
		}

		// Auto Loot configuration panel backdrop (Obsidian & Antique Gold)
		if (layout.auto_loot_panel_open)
		{
			const TouchRect& p = layout.auto_loot_panel_bounds;
			const HudRgba panel_bg{ 0.06f, 0.07f, 0.10f, 0.96f };
			const HudRgba panel_border{ 0.84f, 0.66f, 0.25f, 0.98f };
			DrawBorderedPanel(p.x, p.y, p.width, p.height, panel_bg, panel_border, 1.0f, 8.0f, 1.6f);
		}

		// Circular virtual joystick (left)
		if (layout.joystick_visible)
		{
			const JoystickOutput joy = GetVirtualJoystick().GetOutput(CameraAngle[2]);
			const float base_r = layout.joystick.outer_radius;
			const float inner_r = base_r * 0.42f;
			const float knob_r = layout.joystick.knob_radius;

			const float base_alpha = joy.active ? alpha * 0.96f : alpha * 0.72f;
			DrawBorderedPanel(
				joy.anchor_x - base_r,
				joy.anchor_y - base_r,
				base_r * 2.0f,
				base_r * 2.0f,
				theme.joy_base,
				theme.joy_ring,
				base_alpha,
				base_r,
				1.6f);

			DrawFilledPanel(
				joy.anchor_x - inner_r,
				joy.anchor_y - inner_r,
				inner_r * 2.0f,
				inner_r * 2.0f,
				theme.joy_ring.r, theme.joy_ring.g, theme.joy_ring.b,
				(joy.active ? 0.22f : 0.14f) * alpha,
				inner_r);

			const HudRgba& knob_fill = joy.moving ? theme.joy_knob_moving : theme.joy_knob_idle;
			const HudRgba knob_ring{ 0.05f, 0.06f, 0.08f, 0.85f };
			DrawBorderedPanel(
				joy.knob_x - knob_r,
				joy.knob_y - knob_r,
				knob_r * 2.0f,
				knob_r * 2.0f,
				knob_fill,
				knob_ring,
				joy.active ? (alpha * 0.98f > 0.96f ? 0.96f : alpha * 0.98f) : alpha * 0.82f,
				knob_r,
				1.2f);
		}

		// Action / quick / customizer buttons
		for (int i = 0; i < layout.button_count; ++i)
		{
			const HudButtonSlot& btn = layout.buttons[i];
			if (!btn.visible)
			{
				continue;
			}

			int swatch_idx = -1;
			if (IsColorSwatchButton(btn.id, &swatch_idx))
			{
				const HudThemePalette& sw_pal = GetHudThemePalette(static_cast<HudColorTheme>(swatch_idx));
				const bool selected = (prefs.hud_color_theme == sw_pal.id);
				const HudRgba sw_border = selected
					? HudRgba{ 1.00f, 0.94f, 0.64f, 1.00f }
					: HudRgba{ 0.28f, 0.30f, 0.36f, 0.85f };
				DrawBorderedPanel(
					btn.bounds.x, btn.bounds.y, btn.bounds.width, btn.bounds.height,
					sw_pal.swatch, sw_border, 1.0f, 5.0f, selected ? 2.0f : 1.0f);
				continue;
			}

			HudRgba fill = theme.button_bg;
			HudRgba border = theme.button_border;
			float btn_alpha = alpha;

			if (btn.id == HudButtonId::AttackSkill)
			{
				fill = theme.attack_bg;
				border = theme.attack_border;
			}
			else if (btn.id == HudButtonId::CloseActivePanel)
			{
				fill = HudRgba{ 0.74f, 0.14f, 0.16f, 0.96f };
				border = HudRgba{ 1.00f, 0.86f, 0.46f, 1.00f };
				btn_alpha = 1.0f;
			}
			else if (btn.id == HudButtonId::CustomizerClose)
			{
				fill = HudRgba{ 0.20f, 0.48f, 0.24f, 0.94f };
				border = HudRgba{ 0.66f, 0.92f, 0.64f, 0.96f };
				btn_alpha = 1.0f;
			}
			else if (IsCustomizerChromeButton(btn.id))
			{
				fill = HudRgba{ 0.14f, 0.16f, 0.22f, 0.94f };
				border = HudRgba{ 0.78f, 0.62f, 0.24f, 0.90f };
				btn_alpha = 1.0f;
			}
			else if (btn.active_toggle)
			{
				fill = theme.toggle_bg;
			}

			if (btn.pressed)
			{
				fill = theme.pressed_bg;
				btn_alpha = 1.0f;
			}

			const float radius = (btn.bounds.height < btn.bounds.width ? btn.bounds.height : btn.bounds.width) * 0.34f;
			DrawBorderedPanel(
				btn.bounds.x, btn.bounds.y, btn.bounds.width, btn.bounds.height,
				fill, border, btn_alpha, radius, 1.3f);
		}

		EndRenderColor();

		// Crisp labels, real cooldowns, numeric badges & customizer text
		if (g_pRenderText != NULL)
		{
			g_pRenderText->SetFont(g_hFont);
			g_pRenderText->SetBgColor(0);

			if (combat_view.has_banner && !layout.customizer_open)
			{
				if (combat_view.target_line[0] != '\0')
				{
					g_pRenderText->SetTextColor(255, 224, 150, 255);
					g_pRenderText->RenderText(
						static_cast<int>(banner_x + 4.0f),
						static_cast<int>(banner_y + 2.0f),
						combat_view.target_line,
						static_cast<int>(banner_w - 8.0f),
						0,
						RT3_SORT_CENTER);
				}
				if (combat_view.buff_line[0] != '\0')
				{
					g_pRenderText->SetTextColor(140, 232, 165, 255);
					g_pRenderText->RenderText(
						static_cast<int>(banner_x + 6.0f),
						static_cast<int>(banner_y + 13.0f),
						combat_view.buff_line,
						static_cast<int>(banner_w * 0.5f - 6.0f),
						0,
						RT3_SORT_LEFT);
				}
				if (combat_view.status_line[0] != '\0')
				{
					g_pRenderText->SetTextColor(255, 148, 120, 255);
					g_pRenderText->RenderText(
						static_cast<int>(banner_x + banner_w * 0.5f),
						static_cast<int>(banner_y + 13.0f),
						combat_view.status_line,
						static_cast<int>(banner_w * 0.5f - 6.0f),
						0,
						RT3_SORT_RIGHT);
				}
			}

			if (hunt_view.visible)
			{
				g_pRenderText->SetTextColor(150, 240, 175, 255);
				g_pRenderText->RenderText(
					static_cast<int>(hunt_x + 6.0f),
					static_cast<int>(hunt_y + 3.0f),
					hunt_view.header_line,
					static_cast<int>(hunt_w - 12.0f),
					0,
					RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 232, 160, 255);
				g_pRenderText->RenderText(
					static_cast<int>(hunt_x + 6.0f),
					static_cast<int>(hunt_y + 15.0f),
					hunt_view.stats_line,
					static_cast<int>(hunt_w - 12.0f),
					0,
					RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(210, 225, 245, 255);
				g_pRenderText->RenderText(
					static_cast<int>(hunt_x + 6.0f),
					static_cast<int>(hunt_y + 26.0f),
					hunt_view.status_line,
					static_cast<int>(hunt_w - 12.0f),
					0,
					RT3_SORT_LEFT);
			}

			if (show_auto_pill)
			{
				g_pRenderText->SetFont(g_hFont);
				g_pRenderText->SetTextColor(224, 255, 228, 255);
				g_pRenderText->RenderText(
					static_cast<int>(auto_pill_x),
					static_cast<int>(auto_pill_y + 4.0f),
					"AUTO ON",
					static_cast<int>(auto_pill_w),
					0,
					RT3_SORT_CENTER);
			}

			float hud_font_vh = 10.0f;
			HFONT hud_btn_font = GetScaledHudButtonFont(prefs.hud_font_scale, &hud_font_vh);

			if (layout.customizer_open)
			{
				const TouchRect& p = layout.customizer_panel_bounds;
				const int size_pct = static_cast<int>(prefs.hud_scale * 100.0f + 0.5f);
				const int font_pct = static_cast<int>(prefs.hud_font_scale * 100.0f + 0.5f);
				const int zoom_pct = static_cast<int>(prefs.ui_zoom * 100.0f + 0.5f);
				const int opac_pct = static_cast<int>(prefs.hud_opacity * 100.0f + 0.5f);
				char size_buf[24];
				char font_buf[24];
				char zoom_buf[24];
				char opac_buf[24];
				char color_buf[48];
				std::snprintf(size_buf, sizeof(size_buf), "%d%%", size_pct);
				std::snprintf(font_buf, sizeof(font_buf), "%d%%", font_pct);
				std::snprintf(zoom_buf, sizeof(zoom_buf), "%d%%", zoom_pct);
				std::snprintf(opac_buf, sizeof(opac_buf), "%d%%", opac_pct);
				std::snprintf(color_buf, sizeof(color_buf), "COR: %s", theme.display_name);

				g_pRenderText->SetFont(hud_btn_font);
				g_pRenderText->SetTextColor(246, 206, 110, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x),
					static_cast<int>(p.y + 5.0f),
					"PERSONALIZAR HUD",
					static_cast<int>(p.width),
					0,
					RT3_SORT_CENTER);

				g_pRenderText->SetTextColor(235, 238, 245, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + 12.0f),
					static_cast<int>(p.y + 28.0f),
					"TAMANHO",
					120,
					0,
					RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 224, 130, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + p.width - 82.0f),
					static_cast<int>(p.y + 28.0f),
					size_buf,
					44,
					0,
					RT3_SORT_CENTER);

				g_pRenderText->SetTextColor(235, 238, 245, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + 12.0f),
					static_cast<int>(p.y + 56.0f),
					"FONTE",
					120,
					0,
					RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 224, 130, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + p.width - 82.0f),
					static_cast<int>(p.y + 56.0f),
					font_buf,
					44,
					0,
					RT3_SORT_CENTER);

				g_pRenderText->SetTextColor(235, 238, 245, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + 12.0f),
					static_cast<int>(p.y + 84.0f),
					"ZOOM UI",
					120,
					0,
					RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 224, 130, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + p.width - 82.0f),
					static_cast<int>(p.y + 84.0f),
					zoom_buf,
					44,
					0,
					RT3_SORT_CENTER);

				g_pRenderText->SetTextColor(235, 238, 245, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + 12.0f),
					static_cast<int>(p.y + 112.0f),
					"OPACIDADE",
					120,
					0,
					RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 224, 130, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + p.width - 82.0f),
					static_cast<int>(p.y + 112.0f),
					opac_buf,
					44,
					0,
					RT3_SORT_CENTER);

				g_pRenderText->SetTextColor(218, 224, 236, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x + 12.0f),
					static_cast<int>(p.y + 128.0f),
					color_buf,
					static_cast<int>(p.width - 24.0f),
					0,
					RT3_SORT_CENTER);
			}

			if (layout.auto_loot_panel_open)
			{
				const TouchRect& p = layout.auto_loot_panel_bounds;
				g_pRenderText->SetFont(hud_btn_font);
				g_pRenderText->SetTextColor(246, 206, 110, 255);
				g_pRenderText->RenderText(
					static_cast<int>(p.x),
					static_cast<int>(p.y + 5.0f),
					"AUTO LOOT PERSONALIZADO",
					static_cast<int>(p.width),
					0,
					RT3_SORT_CENTER);
			}

			for (int i = 0; i < layout.button_count; ++i)
			{
				const HudButtonSlot& btn = layout.buttons[i];
				if (!btn.visible)
				{
					continue;
				}
				const char* label = btn.label;
				char dynamic_label[48];
				if (btn.id == HudButtonId::CustomizerJoyMode)
				{
					label = prefs.joystick_floating ? "JOY: FLUT" : "JOY: FIXO";
				}
				else if (btn.id == HudButtonId::AutoLootMasterToggle)
				{
					label = prefs.auto_loot_enabled ? "AUTO LOOT: LIGADO" : "AUTO LOOT: DESLIGADO";
				}
				else if (static_cast<int>(btn.id) >= static_cast<int>(HudButtonId::AutoLootCat0)
					&& static_cast<int>(btn.id) <= static_cast<int>(HudButtonId::AutoLootCat8))
				{
					const int cat_idx = static_cast<int>(btn.id) - static_cast<int>(HudButtonId::AutoLootCat0);
					const bool on = (prefs.auto_loot_mask & (1u << static_cast<uint32_t>(cat_idx))) != 0u;
					std::snprintf(dynamic_label, sizeof(dynamic_label), "%s %s", on ? "[X]" : "[ ]", btn.label != NULL ? btn.label : "");
					label = dynamic_label;
				}
				if (label != NULL && label[0] != '\0')
				{
					(void)IsCustomizerChromeButton(btn.id);
					g_pRenderText->SetFont(hud_btn_font);
					const float label_h = hud_font_vh;
					g_pRenderText->SetTextColor(theme.text_r, theme.text_g, theme.text_b, 250);
					const int text_y = static_cast<int>(btn.bounds.y + (btn.bounds.height - label_h) * 0.5f);
					g_pRenderText->RenderText(
						static_cast<int>(btn.bounds.x),
						text_y,
						label,
						static_cast<int>(btn.bounds.width),
						0,
						RT3_SORT_CENTER);
				}

				int skill_slot = -1;
				if (btn.id == HudButtonId::SkillSlot1) skill_slot = 0;
				else if (btn.id == HudButtonId::SkillSlot2) skill_slot = 1;
				else if (btn.id == HudButtonId::SkillSlot3) skill_slot = 2;
				else if (btn.id == HudButtonId::SkillSlot4) skill_slot = 3;
				if (skill_slot >= 0 && combat_view.skill_cd_labels[skill_slot][0] != '\0')
				{
					g_pRenderText->SetFont(g_hFont);
					g_pRenderText->SetTextColor(255, 120, 90, 255);
					g_pRenderText->RenderText(
						static_cast<int>(btn.bounds.x),
						static_cast<int>(btn.bounds.y + 1.0f),
						combat_view.skill_cd_labels[skill_slot],
						static_cast<int>(btn.bounds.width - 2.0f),
						0,
						RT3_SORT_RIGHT);
				}

				if (btn.badge_count >= 0)
				{
					g_pRenderText->SetFont(g_hFont);
					char buf[16];
					std::snprintf(buf, sizeof(buf), "%d", btn.badge_count);
					g_pRenderText->SetTextColor(255, 232, 120, 255);
					g_pRenderText->RenderText(
						static_cast<int>(btn.bounds.x),
						static_cast<int>(btn.bounds.y + btn.bounds.height - 11.0f),
						buf,
						static_cast<int>(btn.bounds.width - 2.0f),
						0,
						RT3_SORT_RIGHT);
				}
			}
			g_pRenderText->SetFont(g_hFont);
		}

		DisableAlphaBlend();
	}

#if defined(__ANDROID__)
	HFONT GetScaledMobileFont(float extra_scale, float* out_virtual_height)
	{
		const float base_scale = GetMobilePreferences().hud_font_scale;
		const float mult = (extra_scale > 0.3f && extra_scale < 2.5f) ? extra_scale : 1.0f;
		return GetScaledHudButtonFont(base_scale * mult, out_virtual_height);
	}
#endif
} // namespace mobile
} // namespace platform

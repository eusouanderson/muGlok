#include "stdafx.h"
#include "Platform/MobileControls/MobileHudOverlay.h"
#include "Platform/MobileControls/MobileControlsBridge.h"
#include "Platform/RenderBackend.h"
#include "Platform/RenderColorCompat.h"
#include "ZzzOpenglUtil.h"
#include "UIControls.h"

#include <cstdio>

extern float CameraAngle[3];
extern HFONT g_hFont;

namespace platform
{
namespace mobile
{
	namespace
	{
		void DrawFilledPanel(float x, float y, float w, float h, float r, float g, float b, float a, float radius)
		{
			platform::GetRenderBackend().SetCurrentColor(r, g, b, a);
			RenderColorRadius(x, y, w, h, 0.0f, 0, radius);
		}
	} // namespace

	void RenderMobileHudOverlay()
	{
		const HudComputedLayout& layout = GetHudLayout().GetLayout();
		if (!layout.hud_visible)
		{
			return;
		}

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

		// Compact top-center real combat indicator banner
		if (combat_view.has_banner)
		{
			DrawFilledPanel(banner_x, banner_y, banner_w, banner_h, 0.07f, 0.09f, 0.14f, alpha * 0.80f, 6.0f);
		}
		// Compact collapsible Smart Hunt monitor panel (top-left)
		if (hunt_view.visible)
		{
			DrawFilledPanel(hunt_x, hunt_y, hunt_w, hunt_h, 0.06f, 0.11f, 0.09f, alpha * 0.86f, 6.0f);
		}

		// Virtual joystick (left)
		if (layout.joystick_visible)
		{
			const JoystickOutput joy = GetVirtualJoystick().GetOutput(CameraAngle[2]);
			const float base_r = layout.joystick.outer_radius;
			const float knob_r = layout.joystick.knob_radius;

			DrawFilledPanel(
				joy.anchor_x - base_r,
				joy.anchor_y - base_r,
				base_r * 2.0f,
				base_r * 2.0f,
				0.08f, 0.10f, 0.14f,
				joy.active ? alpha * 0.72f : alpha * 0.45f,
				base_r);

			DrawFilledPanel(
				joy.knob_x - knob_r,
				joy.knob_y - knob_r,
				knob_r * 2.0f,
				knob_r * 2.0f,
				joy.moving ? 0.90f : 0.72f,
				joy.moving ? 0.76f : 0.78f,
				joy.moving ? 0.36f : 0.86f,
				joy.active ? alpha * 0.95f : alpha * 0.65f,
				knob_r);
		}

		// Action / quick buttons
		for (int i = 0; i < layout.button_count; ++i)
		{
			const HudButtonSlot& btn = layout.buttons[i];
			if (!btn.visible)
			{
				continue;
			}

			float r = 0.11f;
			float g = 0.14f;
			float b = 0.20f;
			float a = alpha * 0.72f;
			if (btn.id == HudButtonId::AttackSkill)
			{
				r = 0.56f; g = 0.16f; b = 0.14f;
				a = alpha * 0.82f;
			}
			else if (btn.active_toggle)
			{
				r = 0.18f; g = 0.48f; b = 0.26f;
				a = alpha * 0.88f;
			}

			if (btn.pressed)
			{
				r = 0.88f; g = 0.72f; b = 0.30f;
				a = 0.92f;
			}

			const float radius = (btn.bounds.height < btn.bounds.width ? btn.bounds.height : btn.bounds.width) * 0.32f;
			DrawFilledPanel(btn.bounds.x, btn.bounds.y, btn.bounds.width, btn.bounds.height, r, g, b, a, radius);
		}

		EndRenderColor();

		// Crisp labels, real cooldowns & numeric badges
		if (g_pRenderText != NULL)
		{
			g_pRenderText->SetFont(g_hFont);
			g_pRenderText->SetBgColor(0);

			if (combat_view.has_banner)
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

			for (int i = 0; i < layout.button_count; ++i)
			{
				const HudButtonSlot& btn = layout.buttons[i];
				if (!btn.visible)
				{
					continue;
				}
				if (btn.label != NULL && btn.label[0] != '\0')
				{
					g_pRenderText->SetTextColor(255, 255, 255, 240);
					const int text_y = static_cast<int>(btn.bounds.y + (btn.bounds.height - 10.0f) * 0.5f);
					g_pRenderText->RenderText(
						static_cast<int>(btn.bounds.x),
						text_y,
						btn.label,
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
		}

		DisableAlphaBlend();
	}
} // namespace mobile
} // namespace platform

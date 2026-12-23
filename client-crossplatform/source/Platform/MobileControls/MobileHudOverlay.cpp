#include "stdafx.h"
#include "Platform/MobileControls/MobileHudOverlay.h"
#include "Platform/MobileControls/MobileControlsBridge.h"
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
			glColor4f(r, g, b, a);
			RenderColorRadius(x, y, w, h, a, 0, radius);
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
		EnableAlphaTest();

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

		// Crisp labels & numeric badges
		if (g_pRenderText != NULL)
		{
			g_pRenderText->SetFont(g_hFont);
			g_pRenderText->SetBgColor(0);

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

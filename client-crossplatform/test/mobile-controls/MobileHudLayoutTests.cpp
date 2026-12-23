#include "Platform/MobileControls/MobileHudLayout.h"

#include <cmath>
#include <cstdio>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool cond, const char* label)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL: %s\n", label);
		}
	}

	bool RectsOverlap(const platform::mobile::TouchRect& a, const platform::mobile::TouchRect& b)
	{
		return !(a.x + a.width <= b.x
			|| b.x + b.width <= a.x
			|| a.y + a.height <= b.y
			|| b.y + b.height <= a.y);
	}

	bool RectOverlapsCircle(const platform::mobile::TouchRect& r, float cx, float cy, float radius)
	{
		const float closest_x = (cx < r.x) ? r.x : ((cx > r.x + r.width) ? r.x + r.width : cx);
		const float closest_y = (cy < r.y) ? r.y : ((cy > r.y + r.height) ? r.y + r.height : cy);
		const float dx = cx - closest_x;
		const float dy = cy - closest_y;
		return (dx * dx + dy * dy) < (radius * radius);
	}

	void TestHiddenOutsideMainSceneAndModal()
	{
		platform::mobile::MobileHudLayout hud;
		platform::mobile::HudVisibilityContext ctx;
		ctx.virtual_width = 853.3f;
		ctx.virtual_height = 480.0f;
		ctx.in_main_scene = false;
		hud.UpdateContext(ctx);
		Check(!hud.GetLayout().hud_visible && hud.GetLayout().button_count == 0, "hidden in login/char select");
		auto d1 = hud.RouteTouch(0, 100.0f, 350.0f);
		Check(d1.owner == platform::mobile::TouchOwner::WorldTap && !d1.consumed, "routes WorldTap when hidden");

		ctx.in_main_scene = true;
		ctx.modal_or_chat_open = true;
		hud.UpdateContext(ctx);
		Check(!hud.GetLayout().hud_visible, "hidden when chat/modal open");
	}

	void TestRightPanelHidesCombatCluster()
	{
		platform::mobile::MobileHudLayout hud;
		platform::mobile::HudVisibilityContext ctx;
		ctx.virtual_width = 853.3f;
		ctx.virtual_height = 480.0f;
		ctx.in_main_scene = true;
		ctx.right_panel_open = true;
		hud.UpdateContext(ctx);

		const auto& layout = hud.GetLayout();
		Check(layout.hud_visible && layout.joystick_visible, "joystick stays visible with right panel open");
		Check(layout.button_count == 2
			&& layout.buttons[0].id == platform::mobile::HudButtonId::MenuToggle
			&& layout.buttons[1].id == platform::mobile::HudButtonId::ChatOpen, "only MenuToggle and ChatOpen remain with right panel open");
		Check(layout.buttons[0].bounds.x + layout.buttons[0].bounds.width < 220.0f
			&& layout.buttons[1].bounds.x + layout.buttons[1].bounds.width < 220.0f,
			"MenuToggle and ChatOpen dock top-left leaving right panel unobstructed");
		Check(!RectOverlapsCircle(layout.buttons[0].bounds, layout.joystick.center_x, layout.joystick.center_y, layout.joystick.outer_radius)
			&& !RectOverlapsCircle(layout.buttons[1].bounds, layout.joystick.center_x, layout.joystick.center_y, layout.joystick.outer_radius),
			"top-left MenuToggle and ChatOpen do not overlap joystick");
	}

	void TestExpandedShortcutsNoOverlap()
	{
		const float widths[] = { 640.0f, 853.3f, 1066.7f, 1146.7f };
		for (int w_idx = 0; w_idx < 4; ++w_idx)
		{
			platform::mobile::MobileHudLayout hud;
			hud.SetMenuExpanded(true);
			platform::mobile::HudVisibilityContext ctx{ widths[w_idx], 480.0f, true, false, false };
			hud.UpdateContext(ctx);

			const auto& layout = hud.GetLayout();
			Check(layout.button_count == 26, "expanded layout exposes all 26 buttons");

			const auto& safe = hud.GetConfig().safe_area;
			const float bottom_limit = 480.0f - (56.0f + safe.bottom) + 0.01f;
			for (int i = 0; i < layout.button_count; ++i)
			{
				const auto& bi = layout.buttons[i].bounds;
				Check(bi.x >= safe.left - 0.01f, "expanded btn safe left");
				Check(bi.x + bi.width <= widths[w_idx] - safe.right + 0.01f, "expanded btn safe right");
				Check(bi.y >= safe.top - 0.01f, "expanded btn safe top");
				Check(bi.y + bi.height <= bottom_limit, "expanded btn above bottom bar");
				Check(!RectOverlapsCircle(bi, layout.joystick.center_x, layout.joystick.center_y, layout.joystick.outer_radius), "expanded btn clear of joystick");
				for (int j = i + 1; j < layout.button_count; ++j)
				{
					Check(!RectsOverlap(bi, layout.buttons[j].bounds), "expanded buttons do not overlap");
				}
			}

			// Route hits ShortcutMap when expanded
			bool foundMap = false;
			for (int i = 0; i < layout.button_count; ++i)
			{
				if (layout.buttons[i].id == platform::mobile::HudButtonId::ShortcutMap)
				{
					const auto& mb = layout.buttons[i].bounds;
					auto d = hud.RouteTouch(0, mb.x + mb.width * 0.5f, mb.y + mb.height * 0.5f);
					foundMap = (d.owner == platform::mobile::TouchOwner::HudButton && d.owner_tag == static_cast<int32_t>(platform::mobile::HudButtonId::ShortcutMap));
				}
			}
			Check(foundMap, "route hits ShortcutMap when expanded");
		}
	}

	void TestNoOverlapAcrossAspectRatios()
	{
		const float widths[] = { 640.0f, 853.3f, 1066.7f, 1146.7f };
		const char* names[] = { "4:3", "16:9", "20:9", "21:9" };
		for (int w_idx = 0; w_idx < 4; ++w_idx)
		{
			platform::mobile::MobileHudLayout hud;
			platform::mobile::HudVisibilityContext ctx;
			ctx.virtual_width = widths[w_idx];
			ctx.virtual_height = 480.0f;
			ctx.in_main_scene = true;
			hud.UpdateContext(ctx);

			const auto& layout = hud.GetLayout();
			Check(layout.hud_visible && layout.joystick_visible && layout.button_count >= 12, names[w_idx]);

			const auto& safe = hud.GetConfig().safe_area;
			const float bottom_limit = 480.0f - (56.0f + safe.bottom) + 0.01f;

			// Joystick inside safe bounds and above classic bar
			Check(layout.joystick.center_x - layout.joystick.outer_radius >= safe.left - 0.01f, "joystick safe left");
			Check(layout.joystick.center_y + layout.joystick.outer_radius <= bottom_limit, "joystick above bottom bar");

			// Check all button pairs & button vs joystick
			for (int i = 0; i < layout.button_count; ++i)
			{
				const auto& bi = layout.buttons[i].bounds;
				Check(bi.x >= safe.left - 0.01f, "btn safe left");
				Check(bi.x + bi.width <= widths[w_idx] - safe.right + 0.01f, "btn safe right");
				Check(bi.y >= safe.top - 0.01f, "btn safe top");
				Check(bi.y + bi.height <= bottom_limit, "btn above bottom bar");
				Check(!RectOverlapsCircle(bi, layout.joystick.center_x, layout.joystick.center_y, layout.joystick.outer_radius), "btn clear of joystick");

				for (int j = i + 1; j < layout.button_count; ++j)
				{
					Check(!RectsOverlap(bi, layout.buttons[j].bounds), "buttons do not overlap");
				}
			}
		}
	}

	void TestRoutingAndClamps()
	{
		platform::mobile::MobileHudLayout hud;
		platform::mobile::HudLayoutConfig cfg;
		cfg.hud_scale = 9.0f;
		cfg.hud_opacity = 0.01f;
		hud.SetConfig(cfg);
		Check(std::fabs(hud.GetConfig().hud_scale - 1.35f) < 0.001f, "scale clamped max 1.35");
		Check(std::fabs(hud.GetConfig().hud_opacity - 0.20f) < 0.001f, "opacity clamped min 0.20");

		platform::mobile::HudLayoutConfig normal;
		hud.SetConfig(normal);
		platform::mobile::HudVisibilityContext ctx{ 853.3f, 480.0f, true, false, false };
		hud.UpdateContext(ctx);

		const auto& layout = hud.GetLayout();
		auto dj = hud.RouteTouch(0, layout.joystick.center_x, layout.joystick.center_y);
		Check(dj.owner == platform::mobile::TouchOwner::HudJoystick && dj.consumed, "route hits joystick");

		const auto& atk = layout.buttons[2]; // AttackSkill (0=MenuToggle, 1=ChatOpen, 2=AttackSkill)
		auto da = hud.RouteTouch(1, atk.bounds.x + atk.bounds.width * 0.5f, atk.bounds.y + atk.bounds.height * 0.5f);
		Check(da.owner == platform::mobile::TouchOwner::HudButton && da.owner_tag == static_cast<int32_t>(platform::mobile::HudButtonId::AttackSkill) && da.consumed, "route hits AttackSkill");

		auto dw = hud.RouteTouch(2, 420.0f, 200.0f);
		Check(dw.owner == platform::mobile::TouchOwner::WorldTap && !dw.consumed, "route misses into WorldTap");

		hud.SetButtonPressed(platform::mobile::HudButtonId::AttackSkill, true);
		hud.SetButtonBadge(platform::mobile::HudButtonId::PotionQ, 42);
		hud.SetButtonToggle(platform::mobile::HudButtonId::TargetCycle, true);
		hud.UpdateContext(ctx);
		Check(hud.GetLayout().buttons[2].pressed, "pressed state preserved across update");
		hud.ClearAllButtonPresses();
		Check(!hud.GetLayout().buttons[2].pressed, "ClearAllButtonPresses resets pressed");
	}
} // namespace

int main()
{
	TestHiddenOutsideMainSceneAndModal();
	TestRightPanelHidesCombatCluster();
	TestExpandedShortcutsNoOverlap();
	TestNoOverlapAcrossAspectRatios();
	TestRoutingAndClamps();

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

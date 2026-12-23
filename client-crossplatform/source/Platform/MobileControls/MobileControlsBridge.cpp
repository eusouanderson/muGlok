#include "Platform/MobileControls/MobileControlsBridge.h"

namespace platform
{
namespace mobile
{
	namespace
	{
		MobileVirtualJoystick g_virtual_joystick;
		MobileHudLayout g_hud_layout;
		bool g_gameplay_hud_enabled = false;
		int32_t g_button_pointers[kMaxHudButtons] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
	} // namespace

	MobileVirtualJoystick& GetVirtualJoystick()
	{
		return g_virtual_joystick;
	}

	MobileHudLayout& GetHudLayout()
	{
		return g_hud_layout;
	}

	void SetGameplayHudEnabled(bool enabled)
	{
		g_gameplay_hud_enabled = enabled;
		if (!enabled)
		{
			ResetMobileControlsRuntime();
		}
	}

	bool IsGameplayHudEnabled()
	{
		return g_gameplay_hud_enabled;
	}

	void UpdateMobileHudFrameContext(const HudVisibilityContext& ctx)
	{
		g_hud_layout.UpdateContext(ctx);
		const HudComputedLayout& layout = g_hud_layout.GetLayout();
		g_virtual_joystick.SetConfig(layout.joystick);
		SetGameplayHudEnabled(layout.joystick_visible);
	}

	void ResetMobileControlsRuntime()
	{
		g_virtual_joystick.Reset();
		g_hud_layout.ClearAllButtonPresses();
		for (int i = 0; i < kMaxHudButtons; ++i)
		{
			g_button_pointers[i] = -1;
		}
	}

	TouchRouteDecision ResolveMobileTouchOwner(int32_t pointer_id, float x, float y, void* user_data)
	{
		(void)user_data;
		if (!g_gameplay_hud_enabled)
		{
			TouchRouteDecision world;
			world.owner = TouchOwner::WorldTap;
			world.owner_tag = -1;
			world.consumed = false;
			return world;
		}
		return g_hud_layout.RouteTouch(pointer_id, x, y);
	}

	void DispatchMobileHudPointerDown(int32_t pointer_id, TouchOwner owner, int32_t owner_tag, float x, float y)
	{
		if (owner == TouchOwner::HudJoystick)
		{
			g_virtual_joystick.OnPointerDown(pointer_id, x, y);
			return;
		}
		if (owner == TouchOwner::HudButton && owner_tag >= 0 && owner_tag < kMaxHudButtons)
		{
			g_button_pointers[owner_tag] = pointer_id;
			g_hud_layout.SetButtonPressed(static_cast<HudButtonId>(owner_tag), true);
		}
	}

	void DispatchMobileHudPointerMove(int32_t pointer_id, float x, float y)
	{
		if (g_virtual_joystick.GetPointerId() == pointer_id)
		{
			g_virtual_joystick.OnPointerMove(pointer_id, x, y);
		}
	}

	void DispatchMobileHudPointerUp(int32_t pointer_id)
	{
		if (g_virtual_joystick.GetPointerId() == pointer_id)
		{
			g_virtual_joystick.OnPointerUp(pointer_id);
			return;
		}
		for (int i = 0; i < kMaxHudButtons; ++i)
		{
			if (g_button_pointers[i] == pointer_id)
			{
				g_button_pointers[i] = -1;
				g_hud_layout.SetButtonPressed(static_cast<HudButtonId>(i), false);
			}
		}
	}

	bool TryConsumeJoystickMoveTarget(
		int hero_tile_x,
		int hero_tile_y,
		bool hero_is_moving,
		float camera_angle_z_deg,
		int64_t now_ms,
		TileWalkablePredicate is_walkable,
		void* user_data,
		int* out_target_x,
		int* out_target_y)
	{
		if (!g_gameplay_hud_enabled || out_target_x == nullptr || out_target_y == nullptr)
		{
			return false;
		}
		const JoystickMoveTarget target = g_virtual_joystick.ComputeMoveTarget(
			hero_tile_x,
			hero_tile_y,
			hero_is_moving,
			camera_angle_z_deg,
			now_ms,
			is_walkable,
			user_data);
		if (!target.should_emit)
		{
			return false;
		}
		*out_target_x = target.target_x;
		*out_target_y = target.target_y;
		return true;
	}
} // namespace mobile
} // namespace platform

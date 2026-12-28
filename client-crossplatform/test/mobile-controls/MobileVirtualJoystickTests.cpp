#include "Platform/MobileControls/MobileVirtualJoystick.h"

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

	bool Near(float a, float b, float eps = 0.02f)
	{
		return std::fabs(a - b) <= eps;
	}

	bool AlwaysWalkable(int tx, int ty, void* user_data)
	{
		(void)tx;
		(void)ty;
		(void)user_data;
		return true;
	}

	bool NeverWalkable(int tx, int ty, void* user_data)
	{
		(void)tx;
		(void)ty;
		(void)user_data;
		return false;
	}

	struct BlockRect
	{
		int x0, y0, x1, y1;
	};

	bool BlockStraightAhead(int tx, int ty, void* user_data)
	{
		const auto* r = static_cast<const BlockRect*>(user_data);
		return !(tx >= r->x0 && tx <= r->x1 && ty >= r->y0 && ty <= r->y1);
	}

	void TestHitTestAndDeadzone()
	{
		platform::mobile::JoystickConfig cfg;
		cfg.center_x = 100.0f;
		cfg.center_y = 350.0f;
		cfg.outer_radius = 50.0f;
		cfg.deadzone_ratio = 0.20f;
		platform::mobile::MobileVirtualJoystick joy(cfg);

		Check(joy.ContainsPoint(100.0f, 350.0f), "contains center");
		Check(joy.ContainsPoint(155.0f, 350.0f), "contains margin");
		Check(!joy.ContainsPoint(170.0f, 350.0f), "outside rejected");

		Check(joy.OnPointerDown(1, 100.0f, 350.0f), "pointer down");
		Check(joy.OnPointerMove(1, 105.0f, 350.0f), "tiny move 5px (0.10 < 0.20)");
		auto out_dz = joy.GetOutput(-45.0f);
		Check(out_dz.active && !out_dz.moving && Near(out_dz.magnitude, 0.0f), "inside deadzone no move");
		auto t_dz = joy.ComputeMoveTarget(100, 100, false, -45.0f, 1000, &AlwaysWalkable, nullptr);
		Check(!t_dz.should_emit, "deadzone emits no target");

		// Push far right -> clamped to outer_radius (50px)
		Check(joy.OnPointerMove(1, 220.0f, 350.0f), "far right move");
		auto out_max = joy.GetOutput(-45.0f);
		Check(out_max.moving && Near(out_max.magnitude, 1.0f), "magnitude clamped to 1");
		Check(Near(out_max.knob_x, 150.0f) && Near(out_max.knob_y, 350.0f), "knob clamped to outer radius");
	}

	void TestCameraProjection()
	{
		platform::mobile::JoystickConfig cfg;
		cfg.center_x = 100.0f;
		cfg.center_y = 300.0f;
		cfg.outer_radius = 50.0f;
		platform::mobile::MobileVirtualJoystick joy(cfg);

		// Screen UP (dy = -50), inverse rotation R_z(-camera_angle_z_deg)
		Check(joy.OnPointerDown(0, 100.0f, 250.0f), "up down");
		auto u0 = joy.GetOutput(0.0f);
		Check(Near(u0.world_dx, 0.0f) && Near(u0.world_dy, 1.0f), "cam 0 UP -> (0,+1)");
		auto um45 = joy.GetOutput(-45.0f);
		Check(Near(um45.world_dx, -0.707f) && Near(um45.world_dy, 0.707f), "cam -45 UP -> (-0.707,+0.707)");
		auto u90 = joy.GetOutput(90.0f);
		Check(Near(u90.world_dx, 1.0f) && Near(u90.world_dy, 0.0f), "cam +90 UP -> (+1,0)");

		// Screen RIGHT (dx = +50)
		Check(joy.OnPointerMove(0, 150.0f, 300.0f), "right move");
		auto r0 = joy.GetOutput(0.0f);
		Check(Near(r0.world_dx, 1.0f) && Near(r0.world_dy, 0.0f), "cam 0 RIGHT -> (+1,0)");
		auto rm45 = joy.GetOutput(-45.0f);
		Check(Near(rm45.world_dx, 0.707f) && Near(rm45.world_dy, 0.707f), "cam -45 RIGHT -> (+0.707,+0.707)");

		// Screen DOWN (dy = +50)
		Check(joy.OnPointerMove(0, 100.0f, 350.0f), "down move");
		auto dm45 = joy.GetOutput(-45.0f);
		Check(Near(dm45.world_dx, 0.707f) && Near(dm45.world_dy, -0.707f), "cam -45 DOWN -> (+0.707,-0.707)");

		// Screen LEFT (dx = -50)
		Check(joy.OnPointerMove(0, 50.0f, 300.0f), "left move");
		auto lm45 = joy.GetOutput(-45.0f);
		Check(Near(lm45.world_dx, -0.707f) && Near(lm45.world_dy, -0.707f), "cam -45 LEFT -> (-0.707,-0.707)");
	}

	void TestStopOnReleaseAndDeadzoneReturn()
	{
		platform::mobile::JoystickConfig cfg;
		cfg.center_x = 100.0f;
		cfg.center_y = 300.0f;
		cfg.outer_radius = 50.0f;
		cfg.deadzone_ratio = 0.20f;
		platform::mobile::MobileVirtualJoystick joy(cfg);

		// Tap inside center without moving -> no stop emitted on release
		joy.OnPointerDown(1, 100.0f, 300.0f);
		joy.OnPointerUp(1);
		Check(!joy.ConsumePendingStop(), "no stop without prior move");

		// Drag to move, then release -> pending stop emitted exactly once
		joy.OnPointerDown(2, 100.0f, 250.0f);
		auto tm = joy.ComputeMoveTarget(100, 100, false, -45.0f, 1000, &AlwaysWalkable, nullptr);
		Check(tm.should_emit, "emitted move before release");
		joy.OnPointerUp(2);
		Check(joy.ConsumePendingStop(), "pending stop after move release");
		Check(!joy.ConsumePendingStop(), "pending stop consumed once");

		// Drag to move, then slide back inside deadzone -> pending stop emitted
		joy.OnPointerDown(3, 100.0f, 250.0f);
		auto tm2 = joy.ComputeMoveTarget(100, 100, false, -45.0f, 2000, &AlwaysWalkable, nullptr);
		Check(tm2.should_emit, "emitted move before deadzone return");
		joy.OnPointerMove(3, 102.0f, 300.0f);
		auto td = joy.ComputeMoveTarget(100, 100, true, -45.0f, 2100, &AlwaysWalkable, nullptr);
		Check(!td.should_emit, "no move inside deadzone");
		Check(joy.ConsumePendingStop(), "pending stop on return to deadzone");
	}

	void TestThrottlingAndDirectionChange()
	{
		platform::mobile::JoystickConfig cfg;
		cfg.center_x = 100.0f;
		cfg.center_y = 300.0f;
		cfg.outer_radius = 50.0f;
		cfg.move_emit_interval_ms = 220;
		cfg.min_direction_reemit_ms = 100;
		cfg.direction_change_reemit_deg = 22.0f;
		platform::mobile::MobileVirtualJoystick joy(cfg);

		joy.OnPointerDown(2, 100.0f, 250.0f); // UP at cam 0 -> (0, +1)
		auto t1 = joy.ComputeMoveTarget(100, 100, false, 0.0f, 1000, &AlwaysWalkable, nullptr);
		Check(t1.should_emit && t1.target_x == 100 && t1.target_y == 103, "initial emit UP 3 tiles");

		// Same direction before 220ms while moving -> suppressed
		auto t2 = joy.ComputeMoveTarget(100, 101, true, 0.0f, 1120, &AlwaysWalkable, nullptr);
		Check(!t2.should_emit, "throttled before 220ms");

		// Same direction after 220ms -> emitted
		auto t3 = joy.ComputeMoveTarget(100, 102, true, 0.0f, 1230, &AlwaysWalkable, nullptr);
		Check(t3.should_emit && t3.target_y == 105, "re-emits after 220ms");

		// Sudden turn RIGHT within min_direction_reemit_ms (100ms) -> suppressed
		joy.OnPointerMove(2, 150.0f, 300.0f);
		auto t4 = joy.ComputeMoveTarget(100, 102, true, 0.0f, 1280, &AlwaysWalkable, nullptr);
		Check(!t4.should_emit, "turn suppressed under 100ms floor");

		// Sudden turn RIGHT after 100ms floor -> emitted even before 220ms
		auto t5 = joy.ComputeMoveTarget(100, 102, true, 0.0f, 1340, &AlwaysWalkable, nullptr);
		Check(t5.should_emit && t5.target_x == 103 && t5.target_y == 102, "turn emitted after 100ms floor");

		// Stopped hero emits immediately regardless of timer
		auto t6 = joy.ComputeMoveTarget(102, 102, false, 0.0f, 1350, &AlwaysWalkable, nullptr);
		Check(t6.should_emit, "stopped hero emits immediately");
	}

	void TestWallSlideBoundsAndFloatingAnchor()
	{
		platform::mobile::JoystickConfig cfg;
		cfg.center_x = 100.0f;
		cfg.center_y = 300.0f;
		cfg.outer_radius = 50.0f;
		platform::mobile::MobileVirtualJoystick joy(cfg);

		// Block straight north tiles (100, 101..104)
		BlockRect wall{ 100, 101, 100, 104 };
		joy.OnPointerDown(0, 100.0f, 250.0f);
		auto ts = joy.ComputeMoveTarget(100, 100, false, 0.0f, 1000, &BlockStraightAhead, &wall);
		Check(ts.should_emit && (ts.target_x != 100 || ts.target_y != 100), "wall slide picks alternate walkable tile");
		Check(BlockStraightAhead(ts.target_x, ts.target_y, &wall), "wall slide tile is actually walkable");

		// Thin horizontal building wall at y=101 (spanning x=95..105) must NOT be jumped over to y=103!
		BlockRect thinWall{ 95, 101, 105, 101 };
		joy.Reset();
		joy.OnPointerDown(0, 100.0f, 250.0f);
		auto twThin = joy.ComputeMoveTarget(100, 100, false, 0.0f, 1050, &BlockStraightAhead, &thinWall);
		Check(!twThin.should_emit || twThin.target_y < 101, "thin building wall at y=101 must never be crossed to y=102/103");

		// Completely walled in -> no emit
		joy.Reset();
		joy.OnPointerDown(0, 100.0f, 250.0f);
		auto tw = joy.ComputeMoveTarget(100, 100, false, 0.0f, 1100, &NeverWalkable, nullptr);
		Check(!tw.should_emit, "walled in emits nothing");

		// Map boundary clamp [1..254]
		joy.Reset();
		joy.OnPointerDown(0, 100.0f, 250.0f);
		auto tb = joy.ComputeMoveTarget(254, 253, false, 0.0f, 1200, &AlwaysWalkable, nullptr);
		Check(tb.should_emit && tb.target_x >= 1 && tb.target_x <= 254 && tb.target_y >= 1 && tb.target_y <= 254, "map boundary clamped");

		// Wrong pointer up ignored + floating anchor
		cfg.floating_anchor = true;
		joy.SetConfig(cfg);
		joy.Reset();
		Check(joy.OnPointerDown(7, 45.0f, 280.0f), "floating down");
		auto of = joy.GetOutput(0.0f);
		Check(Near(of.anchor_x, 45.0f) && Near(of.anchor_y, 280.0f), "floating anchor follows touch down");
		Check(!joy.OnPointerUp(99), "wrong pointer up ignored");
		Check(joy.IsActive(), "still active after wrong pointer up");
		Check(joy.OnPointerUp(7), "owner pointer up ok");
		Check(!joy.IsActive(), "inactive after release");
	}
} // namespace

int main()
{
	TestHitTestAndDeadzone();
	TestCameraProjection();
	TestStopOnReleaseAndDeadzoneReturn();
	TestThrottlingAndDirectionChange();
	TestWallSlideBoundsAndFloatingAnchor();

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

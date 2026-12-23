#include "Platform/MobileControls/MobileTouchRouter.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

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

	bool Near(float a, float b)
	{
		return std::fabs(a - b) < 0.001f;
	}

	struct MockLayout
	{
		platform::mobile::TouchRect joystick{ 20.0f, 300.0f, 120.0f, 120.0f };
		platform::mobile::TouchRect button{ 500.0f, 300.0f, 100.0f, 100.0f };
	};

	platform::mobile::TouchRouteDecision ResolveTestOwner(int32_t pointer_id, float x, float y, void* user_data)
	{
		(void)pointer_id;
		const auto* layout = static_cast<const MockLayout*>(user_data);
		platform::mobile::TouchRouteDecision decision;
		if (layout->joystick.Contains(x, y))
		{
			decision.owner = platform::mobile::TouchOwner::HudJoystick;
			decision.owner_tag = 1;
			decision.consumed = true;
			return decision;
		}
		if (layout->button.Contains(x, y))
		{
			decision.owner = platform::mobile::TouchOwner::HudButton;
			decision.owner_tag = 2;
			decision.consumed = true;
			return decision;
		}
		decision.owner = platform::mobile::TouchOwner::WorldTap;
		decision.owner_tag = -1;
		decision.consumed = false;
		return decision;
	}

	void TestTouchRect()
	{
		platform::mobile::TouchRect r{ 10.0f, 20.0f, 100.0f, 50.0f };
		Check(r.Contains(10.0f, 20.0f), "TouchRect includes top-left edge");
		Check(r.Contains(110.0f, 70.0f), "TouchRect includes bottom-right edge");
		Check(r.Contains(60.0f, 45.0f), "TouchRect includes interior");
		Check(!r.Contains(9.9f, 45.0f), "TouchRect excludes outside left");
		Check(!r.Contains(60.0f, 70.1f), "TouchRect excludes outside bottom");
		platform::mobile::TouchRect empty{ 0.0f, 0.0f, 0.0f, 50.0f };
		Check(!empty.Contains(0.0f, 10.0f), "TouchRect empty width returns false");
	}

	void TestSimpleTapLifecycle()
	{
		platform::mobile::MobileTouchRouter router;
		Check(router.OnPointerDown(0, 200.0f, 150.0f, 100), "simple down ok");
		Check(router.GetActivePointerCount() == 1, "simple active count 1");

		auto f1 = router.ConsumeFrameMouseProjection();
		Check(f1.has_primary_pointer && f1.primary_pointer_id == 0, "simple f1 primary");
		Check(f1.left_push && f1.left_down && !f1.left_pop, "simple f1 push+down");
		Check(Near(f1.x, 200.0f) && Near(f1.y, 150.0f), "simple f1 coords");

		Check(router.OnPointerMove(0, 215.0f, 165.0f, 116), "simple move ok");
		auto f2 = router.ConsumeFrameMouseProjection();
		Check(!f2.left_push && f2.left_down && !f2.left_pop, "simple f2 hold");
		Check(Near(f2.x, 215.0f) && Near(f2.y, 165.0f), "simple f2 coords");

		Check(router.OnPointerUp(0, 220.0f, 170.0f, 132), "simple up ok");
		Check(router.GetActivePointerCount() == 0, "simple active count 0 after up");
		auto f3 = router.ConsumeFrameMouseProjection();
		Check(!f3.left_push && !f3.left_down && f3.left_pop, "simple f3 pop");
		Check(Near(f3.x, 220.0f) && Near(f3.y, 170.0f), "simple f3 release coords");

		auto f4 = router.ConsumeFrameMouseProjection();
		Check(!f4.left_push && !f4.left_down && !f4.left_pop, "simple f4 idle");
	}

	void TestSubFrameTapPreservesEdges()
	{
		platform::mobile::MobileTouchRouter router;
		Check(router.OnPointerDown(3, 300.0f, 100.0f, 10), "subframe down ok");
		Check(router.OnPointerUp(3, 302.0f, 101.0f, 15), "subframe up ok");

		auto f1 = router.ConsumeFrameMouseProjection();
		Check(f1.left_push && f1.left_down && !f1.left_pop, "subframe f1 delivers push");

		auto f2 = router.ConsumeFrameMouseProjection();
		Check(!f2.left_push && !f2.left_down && f2.left_pop, "subframe f2 delivers pop");
		Check(Near(f2.x, 302.0f) && Near(f2.y, 101.0f), "subframe f2 coords");

		auto f3 = router.ConsumeFrameMouseProjection();
		Check(!f3.left_push && !f3.left_down && !f3.left_pop, "subframe f3 idle");
	}

	void TestMultiTouchAndHudIsolation()
	{
		MockLayout layout;
		platform::mobile::MobileTouchRouter router;
		router.SetOwnerResolver(&ResolveTestOwner, &layout);

		// Two HUD fingers must NOT generate mouse button events for world
		Check(router.OnPointerDown(0, 60.0f, 350.0f, 10), "mt joystick down");
		Check(router.OnPointerDown(1, 550.0f, 350.0f, 20), "mt button down");
		Check(router.GetActivePointerCount() == 2, "mt 2 active");
		Check(router.GetPrimaryPointerId() == -1, "mt hud does not claim primary mouse");

		auto fh = router.ConsumeFrameMouseProjection();
		Check(fh.multi_touch_active, "mt flag true with 2 hud fingers");
		Check(!fh.left_push && !fh.left_down && !fh.left_pop, "mt hud isolated from left mouse");

		// Third finger taps world
		Check(router.OnPointerDown(2, 320.0f, 200.0f, 30), "mt world down");
		Check(router.GetActivePointerCount() == 3, "mt 3 active");
		Check(router.GetPrimaryPointerId() == 2, "mt world claims primary");

		// Move all 3 independently
		Check(router.OnPointerMove(0, 80.0f, 330.0f, 40), "mt move 0");
		Check(router.OnPointerMove(1, 555.0f, 355.0f, 40), "mt move 1");
		Check(router.OnPointerMove(2, 340.0f, 210.0f, 40), "mt move 2");

		const auto* p0 = router.FindPointerByOwner(platform::mobile::TouchOwner::HudJoystick, 1);
		const auto* p1 = router.FindPointerByOwner(platform::mobile::TouchOwner::HudButton, 2);
		const auto* p2 = router.FindPointer(2);
		Check(p0 != nullptr && Near(p0->x, 80.0f) && Near(p0->y, 330.0f), "mt slot 0 isolated coords");
		Check(p1 != nullptr && Near(p1->x, 555.0f) && Near(p1->y, 355.0f), "mt slot 1 isolated coords");
		Check(p2 != nullptr && Near(p2->x, 340.0f) && Near(p2->y, 210.0f), "mt slot 2 isolated coords");

		// Releasing joystick keeps button and world active
		Check(router.OnPointerUp(0, 80.0f, 330.0f, 50), "mt up 0");
		Check(router.GetActivePointerCount() == 2, "mt 2 remain");
		Check(router.FindPointer(1) != nullptr, "mt button still down");
		auto fw1 = router.ConsumeFrameMouseProjection();
		Check(fw1.left_push && fw1.left_down && !fw1.left_pop, "mt world push unaffected by joystick release");

		// Releasing world emits pop without dropping button
		Check(router.OnPointerUp(2, 340.0f, 210.0f, 60), "mt up 2");
		Check(router.GetActivePointerCount() == 1, "mt 1 remains");
		Check(router.FindPointer(1) != nullptr, "mt button survives world release");
		auto fw2 = router.ConsumeFrameMouseProjection();
		Check(fw2.left_pop && !fw2.left_down && !fw2.multi_touch_active, "mt world pop delivered");
	}

	void TestDuplicateInvalidCancelAndCapacity()
	{
		platform::mobile::MobileTouchRouter router;
		Check(!router.OnPointerDown(-1, 10.0f, 10.0f, 1), "negative pointer rejected");
		Check(!router.OnPointerMove(99, 10.0f, 10.0f, 1), "unknown move rejected");
		Check(!router.OnPointerUp(99, 10.0f, 10.0f, 1), "unknown up rejected");
		Check(!router.OnPointerCancel(99), "unknown cancel rejected");

		// Duplicate down updates position without duplicating slot or re-emitting push
		Check(router.OnPointerDown(5, 100.0f, 100.0f, 10), "dup first down");
		auto f1 = router.ConsumeFrameMouseProjection();
		Check(f1.left_push, "dup first push");
		Check(router.OnPointerDown(5, 120.0f, 130.0f, 20), "dup second down updates");
		Check(router.GetActivePointerCount() == 1, "dup count stays 1");
		auto f2 = router.ConsumeFrameMouseProjection();
		Check(!f2.left_push && f2.left_down && Near(f2.x, 120.0f), "dup no double push");

		// Cancel primary drops without emitting fake pop
		Check(router.OnPointerCancel(5), "cancel primary ok");
		Check(router.GetActivePointerCount() == 0, "cancel cleared slot");
		auto f3 = router.ConsumeFrameMouseProjection();
		Check(!f3.left_down && !f3.left_push && !f3.left_pop, "cancel emits no pop");

		// Capacity limit (10)
		for (int i = 0; i < platform::mobile::kMaxTouchPointers; ++i)
		{
			Check(router.OnPointerDown(i, static_cast<float>(i), 0.0f, 100), "cap insert ok");
		}
		Check(router.GetActivePointerCount() == platform::mobile::kMaxTouchPointers, "cap count 10");
		Check(!router.OnPointerDown(100, 0.0f, 0.0f, 101), "cap 11th rejected");

		// ReleaseAllPointers clears everything
		router.ReleaseAllPointers();
		Check(router.GetActivePointerCount() == 0, "release all count 0");
		Check(router.GetPrimaryPointerId() == -1, "release all primary -1");
		auto f4 = router.ConsumeFrameMouseProjection();
		Check(!f4.left_down && !f4.left_push && !f4.left_pop && !f4.multi_touch_active, "release all projection clean");
	}
	void TestLongPressRightClickAndDragGuard()
	{
		platform::mobile::MobileTouchRouter router;
		// Hold still for >= 350ms -> promotes to MouseRButton and suppresses MouseLButton
		Check(router.OnPointerDown(0, 250.0f, 180.0f, 1000), "lp router down");
		auto f1 = router.ConsumeFrameMouseProjection(1050);
		Check(f1.left_push && f1.left_down && !f1.right_push && !f1.right_down, "lp router before threshold stays left");

		auto f2 = router.ConsumeFrameMouseProjection(1350);
		Check(f2.right_push && f2.right_down && !f2.right_pop, "lp router triggers right_push+right_down");
		Check(!f2.left_down && !f2.left_push && !f2.left_pop, "lp router suppresses left button for Attack()");

		auto f3 = router.ConsumeFrameMouseProjection(1400);
		Check(!f3.right_push && f3.right_down && !f3.left_down, "lp router holds right_down");

		Check(router.OnPointerUp(0, 250.0f, 180.0f, 1450), "lp router up");
		auto f4 = router.ConsumeFrameMouseProjection(1466);
		Check(f4.right_pop && !f4.right_down && !f4.left_pop && !f4.left_down, "lp router releases right_pop without fake left_pop");

		// Drag beyond slop must stay left button and never trigger right click
		Check(router.OnPointerDown(1, 100.0f, 100.0f, 2000), "drag router down");
		Check(router.OnPointerMove(1, 130.0f, 100.0f, 2050), "drag router move > slop");
		auto d1 = router.ConsumeFrameMouseProjection(2500);
		Check(d1.left_down && !d1.right_push && !d1.right_down, "drag router stays left, no right");
		Check(router.OnPointerUp(1, 130.0f, 100.0f, 2520), "drag router up");
		(void)router.ConsumeFrameMouseProjection(2536);
	}

	void TestVirtualRightButtonPulseAndDoubleTap()
	{
		MockLayout layout;
		platform::mobile::MobileTouchRouter router;
		router.SetOwnerResolver(&ResolveTestOwner, &layout);

		// Joystick held while virtual right button casts skill
		Check(router.OnPointerDown(0, 60.0f, 350.0f, 100), "vr joystick down");
		router.SetVirtualRightButton(true);
		auto v1 = router.ConsumeFrameMouseProjection(116);
		Check(v1.right_push && v1.right_down && !v1.left_down, "vr push while joystick held");
		Check(router.FindPointerByOwner(platform::mobile::TouchOwner::HudJoystick, 1) != nullptr, "vr joystick stays active");

		router.SetVirtualRightButton(false);
		auto v2 = router.ConsumeFrameMouseProjection(132);
		Check(v2.right_pop && !v2.right_down, "vr pop");

		// ReleaseAllPointers clears held virtual right button
		router.SetVirtualRightButton(true);
		router.ReleaseAllPointers();
		auto v3 = router.ConsumeFrameMouseProjection(148);
		Check(!v3.right_down && !v3.right_push && !v3.right_pop, "vr cleared by ReleaseAllPointers");

		// Right-click pulse
		router.TriggerRightClickPulse(400.0f, 220.0f);
		auto p1 = router.ConsumeFrameMouseProjection(200);
		Check(p1.right_push && p1.right_down && Near(p1.x, 400.0f) && Near(p1.y, 220.0f), "pulse f1 right_push");
		auto p2 = router.ConsumeFrameMouseProjection(216);
		Check(p2.right_pop && !p2.right_down, "pulse f2 right_pop");
		auto p3 = router.ConsumeFrameMouseProjection(232);
		Check(!p3.right_push && !p3.right_pop && !p3.right_down, "pulse f3 idle");

		// Double-tap emits left_double_click for 1 frame
		Check(router.OnPointerDown(4, 300.0f, 200.0f, 1000), "dt down 1");
		Check(router.OnPointerUp(4, 300.0f, 200.0f, 1040), "dt up 1");
		(void)router.ConsumeFrameMouseProjection(1050);
		(void)router.ConsumeFrameMouseProjection(1066);
		Check(router.OnPointerDown(4, 304.0f, 202.0f, 1180), "dt down 2");
		Check(router.OnPointerUp(4, 304.0f, 202.0f, 1210), "dt up 2");
		auto dt1 = router.ConsumeFrameMouseProjection(1220);
		Check(dt1.left_double_click, "dt emits left_double_click");
		auto dt2 = router.ConsumeFrameMouseProjection(1236);
		Check(!dt2.left_double_click, "dt is one-shot");
	}
	void TestTwoFingerWorldCameraSuppressesLeftClick()
	{
		MockLayout layout;
		platform::mobile::MobileTouchRouter router;
		router.SetOwnerResolver(&ResolveTestOwner, &layout);

		// Two HUD fingers must NOT trigger camera gesture
		Check(router.OnPointerDown(0, 60.0f, 350.0f, 10), "cam hud 0");
		Check(router.OnPointerDown(1, 550.0f, 350.0f, 20), "cam hud 1");
		(void)router.ConsumeFrameMouseProjection(25);
		Check(!router.ConsumeTwoFingerCameraDelta().active, "hud fingers do not trigger camera gesture");
		router.ReleaseAllPointers();

		// Two world fingers activate camera gesture and suppress left-click movement
		Check(router.OnPointerDown(2, 200.0f, 200.0f, 100), "cam world 0 down");
		Check(router.OnPointerDown(3, 300.0f, 200.0f, 110), "cam world 1 down");
		Check(router.OnPointerMove(2, 180.0f, 200.0f, 120), "cam world 0 pinch out");
		Check(router.OnPointerMove(3, 320.0f, 200.0f, 120), "cam world 1 pinch out");
		auto fp = router.ConsumeFrameMouseProjection(125);
		Check(!fp.left_down && !fp.left_push && !fp.left_pop, "2f world camera suppresses left click");
		auto cd = router.ConsumeTwoFingerCameraDelta();
		Check(cd.active && cd.pinch_scale_delta > 30.0f, "2f world camera reports positive pinch delta");
		Check(!router.ConsumeTwoFingerCameraDelta().active, "camera delta consumed once");
	}
} // namespace

int main()
{
	TestTouchRect();
	TestSimpleTapLifecycle();
	TestSubFrameTapPreservesEdges();
	TestMultiTouchAndHudIsolation();
	TestDuplicateInvalidCancelAndCapacity();
	TestLongPressRightClickAndDragGuard();
	TestVirtualRightButtonPulseAndDoubleTap();
	TestTwoFingerWorldCameraSuppressesLeftClick();

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

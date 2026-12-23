#include "Platform/MobileControls/MobileGestureRecognizer.h"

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

	bool Near(float a, float b, float eps = 0.05f)
	{
		return std::fabs(a - b) <= eps;
	}

	void TestShortTapDoesNotTriggerLongPress()
	{
		platform::mobile::MobileGestureRecognizer rec;
		rec.OnPrimaryDown(0, 100.0f, 100.0f, 1000);
		auto o1 = rec.ConsumeFrame(1200);
		Check(!o1.long_press_triggered && !o1.long_press_active, "short tap no lp at 200ms");
		rec.OnPrimaryUp(0, 102.0f, 101.0f, 1250);
		auto o2 = rec.ConsumeFrame(1500);
		Check(!o2.long_press_triggered && !o2.long_press_active && !o2.long_press_released, "short tap released cleanly");
		Check(!o2.double_tap_triggered, "single tap no double tap");
	}

	void TestLongPressLifecycleAndNoDoubleTap()
	{
		platform::mobile::MobileGestureRecognizer rec;
		rec.OnPrimaryDown(1, 200.0f, 150.0f, 1000);
		auto o0 = rec.ConsumeFrame(1349);
		Check(!o0.long_press_triggered, "lp not triggered at 349ms");

		auto o1 = rec.ConsumeFrame(1350);
		Check(o1.long_press_triggered && o1.long_press_active, "lp triggered at 350ms");
		Check(rec.IsLongPressActive(), "lp flag active");
		Check(Near(o1.event_x, 200.0f) && Near(o1.event_y, 150.0f), "lp coords");

		auto o2 = rec.ConsumeFrame(1450);
		Check(!o2.long_press_triggered && o2.long_press_active, "lp hold frame no re-trigger");

		rec.OnPrimaryUp(1, 200.0f, 150.0f, 1500);
		auto o3 = rec.ConsumeFrame(1516);
		Check(!o3.long_press_active && o3.long_press_released, "lp released edge");
		Check(!rec.IsLongPressActive(), "lp flag cleared");

		// A quick tap right after long-press release must NOT become a double-tap.
		rec.OnPrimaryDown(1, 200.0f, 150.0f, 1550);
		rec.OnPrimaryUp(1, 200.0f, 150.0f, 1600);
		auto o4 = rec.ConsumeFrame(1616);
		Check(!o4.double_tap_triggered, "tap after lp is not double tap");
	}

	void TestDragCancelsLongPressAndDoubleTap()
	{
		platform::mobile::MobileGestureRecognizer rec;
		rec.OnPrimaryDown(0, 100.0f, 100.0f, 100);
		rec.OnPrimaryMove(0, 120.0f, 100.0f, 150); // 20px > 14px slop
		auto o1 = rec.ConsumeFrame(600);
		Check(!o1.long_press_triggered && !o1.long_press_active, "drag cancels lp");
		rec.OnPrimaryUp(0, 120.0f, 100.0f, 620);

		rec.OnPrimaryDown(0, 120.0f, 100.0f, 650);
		rec.OnPrimaryUp(0, 120.0f, 100.0f, 700);
		auto o2 = rec.ConsumeFrame(716);
		Check(!o2.double_tap_triggered, "drag tap does not seed double tap");
	}

	void TestDoubleTapWindows()
	{
		platform::mobile::MobileGestureRecognizer rec;
		// Valid double-tap
		rec.OnPrimaryDown(0, 50.0f, 50.0f, 100);
		rec.OnPrimaryUp(0, 52.0f, 51.0f, 140);
		rec.OnPrimaryDown(0, 60.0f, 55.0f, 300);
		rec.OnPrimaryUp(0, 60.0f, 55.0f, 340); // 200ms <= 300ms, dist ~10 <= 24
		auto o1 = rec.ConsumeFrame(350);
		Check(o1.double_tap_triggered, "valid double tap fires");

		auto o2 = rec.ConsumeFrame(366);
		Check(!o2.double_tap_triggered, "double tap is one-shot");

		// 3rd tap shortly after must NOT trigger a second double-tap
		rec.OnPrimaryDown(0, 60.0f, 55.0f, 400);
		rec.OnPrimaryUp(0, 60.0f, 55.0f, 430);
		auto o3 = rec.ConsumeFrame(446);
		Check(!o3.double_tap_triggered, "triple tap does not double-fire");

		// Outside time window
		rec.OnPrimaryDown(0, 60.0f, 55.0f, 900);
		rec.OnPrimaryUp(0, 60.0f, 55.0f, 950);
		auto o4 = rec.ConsumeFrame(966);
		Check(!o4.double_tap_triggered, "tap outside time window rejected");

		// Outside spatial slop
		rec.OnPrimaryDown(0, 200.0f, 200.0f, 1000);
		rec.OnPrimaryUp(0, 200.0f, 200.0f, 1050);
		auto o5 = rec.ConsumeFrame(1066);
		Check(!o5.double_tap_triggered, "tap outside spatial slop rejected");
	}

	void TestMultiTouchSuppression()
	{
		platform::mobile::MobileGestureRecognizer rec;
		rec.OnPrimaryDown(0, 100.0f, 100.0f, 100);
		rec.OnMultiTouchActive(true);
		auto o1 = rec.ConsumeFrame(600);
		Check(!o1.long_press_triggered && !o1.long_press_active, "multi-touch suppresses pending lp");
		rec.OnPrimaryUp(0, 100.0f, 100.0f, 650);
		auto o2 = rec.ConsumeFrame(666);
		Check(!o2.long_press_released, "suppressed lp emits no release");
	}

	void TestTwoFingerPinchAndRotationWrap()
	{
		platform::mobile::MobileGestureRecognizer rec;
		// Initial horizontal span: dist=100, angle=0
		rec.UpdateTwoFingerPointers(true, 100.0f, 200.0f, 200.0f, 200.0f);
		auto o0 = rec.ConsumeFrame(100);
		Check(o0.two_finger.active, "2f active");
		Check(Near(o0.two_finger.pinch_scale_delta, 0.0f), "2f initial pinch delta 0");
		Check(Near(o0.two_finger.rotation_deg_delta, 0.0f), "2f initial rot delta 0");
		Check(Near(o0.two_finger.center_x, 150.0f) && Near(o0.two_finger.center_y, 200.0f), "2f center");

		// Pinch out: dist=160 (+60)
		rec.UpdateTwoFingerPointers(true, 70.0f, 200.0f, 230.0f, 200.0f);
		auto o1 = rec.ConsumeFrame(116);
		Check(Near(o1.two_finger.pinch_scale_delta, 60.0f), "2f pinch out +60");

		// Deltas reset after consume
		auto o2 = rec.ConsumeFrame(132);
		Check(Near(o2.two_finger.pinch_scale_delta, 0.0f) && Near(o2.two_finger.rotation_deg_delta, 0.0f), "2f delta cleared");

		// Rotation wrap across +/-180 deg:
		// First set angle ~ +170 deg, then ~ -170 deg => shortest delta should be +20 deg (not -340 deg).
		const float rad170 = 170.0f * 0.01745329252f;
		const float radm170 = -170.0f * 0.01745329252f;
		rec.UpdateTwoFingerPointers(false, 0.0f, 0.0f, 0.0f, 0.0f);
		rec.UpdateTwoFingerPointers(true, 0.0f, 0.0f, std::cos(rad170) * 100.0f, std::sin(rad170) * 100.0f);
		rec.UpdateTwoFingerPointers(true, 0.0f, 0.0f, std::cos(radm170) * 100.0f, std::sin(radm170) * 100.0f);
		auto o3 = rec.ConsumeFrame(200);
		Check(Near(o3.two_finger.rotation_deg_delta, 20.0f, 0.2f), "2f rotation wraps +20 deg");

		// Deactivate
		rec.UpdateTwoFingerPointers(false, 0.0f, 0.0f, 0.0f, 0.0f);
		auto o4 = rec.ConsumeFrame(216);
		Check(!o4.two_finger.active, "2f deactivated");
	}

	void TestCancelAndReset()
	{
		platform::mobile::MobileGestureRecognizer rec;
		rec.OnPrimaryDown(2, 50.0f, 50.0f, 100);
		(void)rec.ConsumeFrame(500);
		Check(rec.IsLongPressActive(), "cancel setup lp active");
		rec.OnPrimaryCancel(2);
		Check(!rec.IsLongPressActive(), "cancel clears lp");
		auto o1 = rec.ConsumeFrame(516);
		Check(!o1.long_press_released && !o1.long_press_active, "cancel emits no release");

		rec.OnPrimaryDown(3, 80.0f, 80.0f, 600);
		rec.Reset();
		auto o2 = rec.ConsumeFrame(1200);
		Check(!o2.long_press_triggered && !o2.double_tap_triggered && !o2.two_finger.active, "reset clears all");
	}
} // namespace

int main()
{
	TestShortTapDoesNotTriggerLongPress();
	TestLongPressLifecycleAndNoDoubleTap();
	TestDragCancelsLongPressAndDoubleTap();
	TestDoubleTapWindows();
	TestMultiTouchSuppression();
	TestTwoFingerPinchAndRotationWrap();
	TestCancelAndReset();

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

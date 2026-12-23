#include "Platform/MobileControls/MobileCameraTouchController.h"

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

	using platform::mobile::CameraTouchState;
	using platform::mobile::MobileCameraTouchController;
	using platform::mobile::TwoFingerGestureDelta;

	void TestPinchZoomAndClamps()
	{
		MobileCameraTouchController cam;
		CameraTouchState st;

		// Inactive delta does nothing
		TwoFingerGestureDelta idle;
		Check(!cam.ApplyTwoFingerDelta(idle, &st), "inactive delta ignored");

		// Pinch out (+50px) -> zoom in (CameraZoom decreases by 4.0)
		TwoFingerGestureDelta zoomIn{ true, 50.0f, 0.0f, 0.0f, 0.0f };
		Check(cam.ApplyTwoFingerDelta(zoomIn, &st), "pinch out zooms in");
		Check(Near(st.zoom, -4.0f), "zoom moved to -4");

		// Extreme pinch out clamps to -15
		TwoFingerGestureDelta hugeIn{ true, 500.0f, 0.0f, 0.0f, 0.0f };
		Check(cam.ApplyTwoFingerDelta(hugeIn, &st), "huge pinch out clamps");
		Check(Near(st.zoom, -15.0f), "zoom clamped min -15");
		Check(st.angle_y_3d >= -15.0f, "pitch clamped min -15");

		// Extreme pinch in clamps to +12
		TwoFingerGestureDelta hugeOut{ true, -800.0f, 0.0f, 0.0f, 0.0f };
		Check(cam.ApplyTwoFingerDelta(hugeOut, &st), "huge pinch in clamps");
		Check(Near(st.zoom, 12.0f), "zoom clamped max +12");
		Check(st.angle_y_3d <= 10.0f, "pitch clamped max +10");
	}

	void TestRotationDeadzoneWrapAndReset()
	{
		MobileCameraTouchController cam;
		CameraTouchState st;

		// Below rotation deadzone (0.2 < 0.5)
		TwoFingerGestureDelta tiny{ true, 0.2f, 0.2f, 0.0f, 0.0f };
		Check(!cam.ApplyTwoFingerDelta(tiny, &st), "deadzone ignored");

		// Rotate by +40 deg * 0.75 = +30 -> -15
		TwoFingerGestureDelta rot{ true, 0.0f, 40.0f, 0.0f, 0.0f };
		Check(cam.ApplyTwoFingerDelta(rot, &st), "rotation applied");
		Check(Near(st.angle_z, -15.0f), "angle_z updated to -15");

		// Wrap across +180
		st.angle_z = 170.0f;
		TwoFingerGestureDelta wrap{ true, 0.0f, 40.0f, 0.0f, 0.0f }; // +30 -> 200 -> -160
		Check(cam.ApplyTwoFingerDelta(wrap, &st), "rotation wraps");
		Check(Near(st.angle_z, -160.0f), "angle_z wrapped to -160");

		// Reset restores defaults
		st.zoom = 7.0f;
		st.angle_y_3d = 4.0f;
		st.angle_z_3d = 100.0f;
		cam.ResetToDefault(&st);
		Check(Near(st.zoom, 0.0f) && Near(st.angle_z, -45.0f) && Near(st.angle_y_3d, 0.0f) && Near(st.angle_z_3d, 0.0f), "reset restores defaults");
	}
} // namespace

int main()
{
	TestPinchZoomAndClamps();
	TestRotationDeadzoneWrapAndReset();

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

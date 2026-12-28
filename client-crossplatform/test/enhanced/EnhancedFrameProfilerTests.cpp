#include "Platform/Enhanced/EnhancedFrameProfiler.h"

#include <cmath>
#include <cstdio>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool cond, const char* msg)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL: %s\n", msg);
		}
	}

	bool Near(float a, float b, float eps = 0.25f)
	{
		return std::fabs(a - b) <= eps;
	}
}

int main()
{
	using namespace platform::enhanced;

	EnhancedFrameProfiler p;
	Check(p.ComputeSnapshot().sample_count == 0, "empty profiler has 0 samples");
	Check(p.ComputeSnapshot().avg_fps == 0.0f, "empty profiler avg_fps=0");

	// Ignores invalid frame times
	p.RecordFrameMs(0.0f);
	p.RecordFrameMs(-5.0f);
	p.RecordFrameMs(5000.0f);
	Check(p.ComputeSnapshot().sample_count == 0, "invalid samples ignored");

	// 95 frames at 16.0ms (~62.5 FPS) + 5 frames at 40.0ms (25 FPS)
	for (int i = 0; i < 95; ++i) p.RecordFrameMs(16.0f);
	for (int i = 0; i < 5; ++i) p.RecordFrameMs(40.0f);

	const FrameProfilerSnapshot s = p.ComputeSnapshot();
	Check(s.sample_count == 100, "100 samples recorded");
	Check(Near(s.avg_frame_ms, 17.2f, 0.1f), "avg frame ms = 17.2ms");
	Check(Near(s.avg_fps, 58.1f, 0.5f), "avg fps ~ 58.1");
	Check(Near(s.p95_frame_ms, 16.0f, 0.1f), "p95 frame ms = 16.0ms (index 94)");
	Check(Near(s.fps_1pct_low, 25.0f, 0.2f), "1% low ~ 25 FPS");

	// Wrap-around beyond 120 samples
	for (int i = 0; i < 150; ++i) p.RecordFrameMs(20.0f);
	const FrameProfilerSnapshot s2 = p.ComputeSnapshot();
	Check(s2.sample_count == static_cast<int>(EnhancedFrameProfiler::kMaxSamples), "caps at 120 samples");
	Check(Near(s2.avg_fps, 50.0f, 0.2f), "wrapped avg_fps = 50");

	if (g_failures == 0)
	{
		std::printf("EnhancedFrameProfilerTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "EnhancedFrameProfilerTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

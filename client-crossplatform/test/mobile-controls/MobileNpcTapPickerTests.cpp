#include "Platform/MobileControls/MobileNpcTapPicker.h"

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
			std::printf("FAIL: %s\n", msg);
		}
	}
} // namespace

int main()
{
	using platform::mobile::PickClosestProjectedNpc;
	using platform::mobile::ProjectedNpcCandidate;

	// Empty / null / non-positive radius
	Check(PickClosestProjectedNpc(100.0f, 100.0f, 34.0f, nullptr, 0) == -1, "null returns -1");
	Check(PickClosestProjectedNpc(100.0f, 100.0f, 0.0f, nullptr, 1) == -1, "zero radius returns -1");
	ProjectedNpcCandidate single = { 7, 100.0f, 100.0f, 500.0f, true };
	Check(PickClosestProjectedNpc(100.0f, 100.0f, -5.0f, &single, 1) == -1, "negative radius returns -1");
	Check(PickClosestProjectedNpc(100.0f, 100.0f, 34.0f, &single, 0) == -1, "zero count returns -1");

	// Exact hit
	Check(PickClosestProjectedNpc(100.0f, 100.0f, 34.0f, &single, 1) == 7, "exact hit");

	// Inside radius (33.0 <= 34.0)
	Check(PickClosestProjectedNpc(133.0f, 100.0f, 34.0f, &single, 1) == 7, "inside radius");

	// On boundary (34.0 <= 34.0)
	Check(PickClosestProjectedNpc(134.0f, 100.0f, 34.0f, &single, 1) == 7, "on boundary");

	// Outside radius (35.0 > 34.0)
	Check(PickClosestProjectedNpc(135.0f, 100.0f, 34.0f, &single, 1) == -1, "outside radius rejected");

	// Invalid candidate ignored
	ProjectedNpcCandidate invalids[2] = {
		{ 1, 100.0f, 100.0f, 100.0f, false },
		{ 2, 110.0f, 100.0f, 200.0f, true }
	};
	Check(PickClosestProjectedNpc(100.0f, 100.0f, 34.0f, invalids, 2) == 2, "invalid candidate skipped");

	// Closest 2D wins even if farther from camera
	ProjectedNpcCandidate two_dist[2] = {
		{ 10, 125.0f, 100.0f, 100.0f, true },
		{ 20, 108.0f, 100.0f, 900.0f, true }
	};
	Check(PickClosestProjectedNpc(100.0f, 100.0f, 34.0f, two_dist, 2) == 20, "closest 2D wins");

	// Tie on 2D distance breaks by smaller camera_dist_sq
	ProjectedNpcCandidate tied[2] = {
		{ 30, 110.0f, 100.0f, 1200.0f, true },
		{ 40, 90.0f, 100.0f, 400.0f, true }
	};
	Check(PickClosestProjectedNpc(100.0f, 100.0f, 34.0f, tied, 2) == 40, "tie breaks by camera depth");

	// Negative index ignored
	ProjectedNpcCandidate neg_idx = { -1, 100.0f, 100.0f, 100.0f, true };
	Check(PickClosestProjectedNpc(100.0f, 100.0f, 34.0f, &neg_idx, 1) == -1, "negative index skipped");

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

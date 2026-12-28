#include "Platform/Enhanced/EnhancedUiStyle.h"

#include <cmath>
#include <cstdio>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void ExpectTrue(bool cond, const char* msg)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::printf("FAIL: %s\n", msg);
		}
	}

	void ExpectNear(float actual, float expected, float eps, const char* msg)
	{
		++g_checks;
		if (std::fabs(actual - expected) > eps)
		{
			++g_failures;
			std::printf("FAIL: %s (expected=%.4f actual=%.4f)\n", msg, expected, actual);
		}
	}
} // namespace

int main()
{
	using namespace platform::enhanced;

	// ClampRatio01
	ExpectNear(ClampRatio01(50.0f, 100.0f), 0.5f, 0.0001f, "50/100 == 0.5");
	ExpectNear(ClampRatio01(150.0f, 100.0f), 1.0f, 0.0001f, "150/100 clamps to 1.0");
	ExpectNear(ClampRatio01(-10.0f, 100.0f), 0.0f, 0.0001f, "-10/100 clamps to 0.0");
	ExpectNear(ClampRatio01(50.0f, 0.0f), 0.0f, 0.0001f, "div-by-zero clamps to 0.0");

	// ClassifyItemRarity
	ExpectTrue(ClassifyItemRarity(-1, 0, 0) == UiRarity::Normal, "Invalid item is Normal");
	ExpectTrue(ClassifyItemRarity(0, 0, 0) == UiRarity::Normal, "Plain sword is Normal");
	ExpectTrue(ClassifyItemRarity(0, 1, 0) == UiRarity::Excellent, "Option1 set is Excellent");
	ExpectTrue(ClassifyItemRarity(0, 0, 5) == UiRarity::Ancient, "ExtOption low nibble is Ancient");
	ExpectTrue(ClassifyItemRarity(12 * 512 + 15, 0, 0) == UiRarity::Jewel, "Jewel of Chaos is Jewel");
	ExpectTrue(ClassifyItemRarity(14 * 512 + 13, 0, 0) == UiRarity::Jewel, "Jewel of Bless is Jewel");

	// GetRarityBorderRgba sanity
	{
		const EnhancedRgba exc = GetRarityBorderRgba(UiRarity::Excellent);
		const EnhancedRgba anc = GetRarityBorderRgba(UiRarity::Ancient);
		const EnhancedRgba jwl = GetRarityBorderRgba(UiRarity::Jewel);
		ExpectTrue(exc.g > exc.r && exc.g > exc.b, "Excellent border is green-dominant");
		ExpectTrue(anc.b > anc.r, "Ancient border is blue-dominant");
		ExpectTrue(jwl.r > 0.8f && jwl.g > 0.7f, "Jewel border is gold-bright");
	}

	// ComputeTooltipClampedPos
	{
		const ClampedPoint2D p1 = ComputeTooltipClampedPos(600.0f, 450.0f, 100.0f, 80.0f, 640.0f, 480.0f, 4.0f);
		ExpectNear(p1.x, 536.0f, 0.01f, "Tooltip clamps right edge");
		ExpectNear(p1.y, 396.0f, 0.01f, "Tooltip clamps bottom edge");

		const ClampedPoint2D p2 = ComputeTooltipClampedPos(-20.0f, -15.0f, 100.0f, 80.0f, 640.0f, 480.0f, 4.0f);
		ExpectNear(p2.x, 4.0f, 0.01f, "Tooltip clamps left edge");
		ExpectNear(p2.y, 4.0f, 0.01f, "Tooltip clamps top edge");
	}

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

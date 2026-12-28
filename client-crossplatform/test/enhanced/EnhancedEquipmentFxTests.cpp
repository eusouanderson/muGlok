#include <cstdio>
#include "../../source/Platform/Enhanced/EnhancedEquipmentFx.h"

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
} // namespace

int main()
{
	using namespace platform::enhanced;
	static constexpr int kBase = 1000;

	// Classification
	ExpectTrue(ClassifyEquipmentModel(kBase + 0 * 512 + 5, kBase) == EquipmentCategory::Weapon, "Sword is Weapon");
	ExpectTrue(ClassifyEquipmentModel(kBase + 5 * 512 + 3, kBase) == EquipmentCategory::Weapon, "Staff is Weapon");
	ExpectTrue(ClassifyEquipmentModel(kBase + 6 * 512 + 10, kBase) == EquipmentCategory::Weapon, "Shield is Weapon");
	ExpectTrue(ClassifyEquipmentModel(kBase + 7 * 512 + 2, kBase) == EquipmentCategory::Armor, "Helm is Armor");
	ExpectTrue(ClassifyEquipmentModel(kBase + 8 * 512 + 1, kBase) == EquipmentCategory::Armor, "Armor is Armor");
	ExpectTrue(ClassifyEquipmentModel(kBase + 11 * 512 + 4, kBase) == EquipmentCategory::Armor, "Boots is Armor");
	ExpectTrue(ClassifyEquipmentModel(kBase + 12 * 512 + 5, kBase) == EquipmentCategory::WingOrCape, "Classic wing is WingOrCape");
	ExpectTrue(ClassifyEquipmentModel(kBase + 12 * 512 + 36, kBase) == EquipmentCategory::WingOrCape, "3rd wing is WingOrCape");
	ExpectTrue(ClassifyEquipmentModel(kBase + 13 * 512 + 30, kBase) == EquipmentCategory::WingOrCape, "Cape of Lord is WingOrCape");
	ExpectTrue(ClassifyEquipmentModel(kBase + 14 * 512 + 13, kBase) == EquipmentCategory::Other, "Jewel of Bless is Other");
	ExpectTrue(ClassifyEquipmentModel(kBase - 1, kBase) == EquipmentCategory::Other, "Below base is Other");

	// +0 non-excellent weapon should NOT apply
	{
		const EquipmentGlowParams p = ComputeEquipmentGlowParams(EquipmentCategory::Weapon, 0, false, false, 1000.0f, false);
		ExpectTrue(!p.apply, "+0 normal weapon does not apply glow");
	}

	// +7, +11, +15 weapons
	{
		const EquipmentGlowParams p7 = ComputeEquipmentGlowParams(EquipmentCategory::Weapon, 7, false, false, 0.0f, false);
		const EquipmentGlowParams p11 = ComputeEquipmentGlowParams(EquipmentCategory::Weapon, 11, false, false, 0.0f, false);
		const EquipmentGlowParams p15pc = ComputeEquipmentGlowParams(EquipmentCategory::Weapon, 15, false, false, 0.0f, false);
		const EquipmentGlowParams p15and = ComputeEquipmentGlowParams(EquipmentCategory::Weapon, 15, false, false, 0.0f, true);
		ExpectTrue(p7.apply && p11.apply && p15pc.apply && p15and.apply, "Weapon +7/+11/+15 apply");
		ExpectTrue(p15pc.chrome_alpha > p11.chrome_alpha && p11.chrome_alpha > p7.chrome_alpha, "Weapon glow scales with level");
		ExpectTrue(p15and.pass_count == 1 && p15pc.pass_count == 2, "Android uses 1 lightweight pass, PC uses 2");
	}

	// Excellent / Ancient tint
	{
		const EquipmentGlowParams anc = ComputeEquipmentGlowParams(EquipmentCategory::Armor, 9, false, true, 500.0f, false);
		ExpectTrue(anc.apply && anc.tint[2] > anc.tint[0], "Ancient armor has cool blue tint");
		const EquipmentGlowParams exc = ComputeEquipmentGlowParams(EquipmentCategory::Weapon, 7, true, false, 500.0f, false);
		ExpectTrue(exc.apply && exc.tint[1] > exc.tint[0], "Excellent weapon <+11 has emerald tint");
	}

	// Wing pulse bounds
	{
		bool inBounds = true;
		for (int t = 0; t < 10000; t += 250)
		{
			const EquipmentGlowParams w = ComputeEquipmentGlowParams(EquipmentCategory::WingOrCape, 0, false, false, static_cast<float>(t), false);
			if (!w.apply || w.pulse_gain < 0.70f || w.pulse_gain > 1.15f)
			{
				inBounds = false;
			}
		}
		ExpectTrue(inBounds, "Wing pulse stays bounded in [0.70, 1.15]");
	}

	// Wing spark cadence
	{
		ExpectTrue(ShouldSpawnWingSpark(0.0f, false), "Wing spark fires at bucket 0 PC");
		ExpectTrue(!ShouldSpawnWingSpark(250.0f, false), "Wing spark idle at 250ms PC");
		ExpectTrue(ShouldSpawnWingSpark(900.0f, true), "Wing spark fires at bucket 0 Android");
		ExpectTrue(!ShouldSpawnWingSpark(500.0f, true), "Wing spark idle at 500ms Android");
	}

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

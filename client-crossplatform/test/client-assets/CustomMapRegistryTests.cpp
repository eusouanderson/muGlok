#include "Platform/CustomMapRegistry.h"

#include <cstdio>
#include <cstring>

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
			std::fprintf(stderr, "FAIL: %s\n", msg);
		}
	}

	template <typename A, typename B>
	void ExpectEq(A actual, B expected, const char* msg)
	{
		++g_checks;
		if (actual != expected)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL: %s (got=%ld, expected=%ld)\n",
				msg, static_cast<long>(actual), static_cast<long>(expected));
		}
	}
}

int main()
{
	// 1. World header ID acceptance
	ExpectTrue(platform::IsAcceptedWorldFileMapId(0, 1, 1), "Standard Lorencia ID matches folder 1");
	ExpectTrue(!platform::IsAcceptedWorldFileMapId(0, 1, 123), "Lorencia should reject legacy ID 123");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(platform::kWorldSwampOfDarkness, 84, 84), "Swamp of Darkness accepts folder ID 84");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(platform::kWorldSwampOfDarkness, 84, 123), "Swamp of Darkness accepts legacy ID 123");
	ExpectTrue(!platform::IsAcceptedWorldFileMapId(platform::kWorldSwampOfDarkness, 84, 99), "Swamp of Darkness rejects unrelated ID 99");

	// 2. Custom map name
	const char* mapName = platform::GetCustomMapName(platform::kWorldSwampOfDarkness);
	ExpectTrue(mapName != nullptr && std::strcmp(mapName, "Swamp of Darkness") == 0, "Custom map name for 83 matches");
	ExpectTrue(platform::GetCustomMapName(0) == nullptr, "Standard map returns nullptr for custom name");

	// 3. Managed custom gate map & gates 350, 354, 406..428
	ExpectTrue(platform::IsManagedCustomGateMap(static_cast<unsigned char>(platform::kWorldSwampOfDarkness)), "Map 83 is a managed custom gate map");
	ExpectTrue(!platform::IsManagedCustomGateMap(0), "Map 0 is not a managed custom gate map");

	std::size_t gateCount = 0;
	const platform::CustomGateDef* gates = platform::GetCustomMapGates(&gateCount);
	ExpectEq(gateCount, static_cast<std::size_t>(25), "25 custom gates registered for Swamp of Darkness");
	if (gates != nullptr && gateCount == 25)
	{
		auto findGate = [&](unsigned short id) -> const platform::CustomGateDef*
		{
			for (std::size_t i = 0; i < gateCount; ++i)
			{
				if (gates[i].id == id)
				{
					return &gates[i];
				}
			}
			return nullptr;
		};

		const platform::CustomGateDef* g350 = findGate(350);
		ExpectTrue(g350 != nullptr && g350->flag == 2 && g350->map == 83, "Gate 350 is safezone spawn on map 83");

		const platform::CustomGateDef* g354 = findGate(354);
		ExpectTrue(g354 != nullptr && g354->flag == 1 && g354->target == 17, "Gate 354 exits to Lorencia gate 17");

		const platform::CustomGateDef* g406 = findGate(406);
		ExpectTrue(g406 != nullptr && g406->flag == 2 && g406->map == 83, "Gate 406 is boss target on map 83");

		for (unsigned short id = 407; id <= 418; ++id)
		{
			const platform::CustomGateDef* enter = findGate(id);
			ExpectTrue(enter != nullptr && enter->flag == 1 && enter->map == 83, "Official Swamp enter gate present");
			if (enter != nullptr)
			{
				const platform::CustomGateDef* target = findGate(enter->target);
				ExpectTrue(target != nullptr && target->flag == 2 && target->map == 83, "Official Swamp enter gate links to valid target gate");
			}
		}

		for (unsigned short id = 419; id <= 428; ++id)
		{
			const platform::CustomGateDef* target = findGate(id);
			ExpectTrue(target != nullptr && target->flag == 2 && target->map == 83, "Official Swamp target gate present");
		}
	}

	// 4. Warp 49
	std::size_t warpCount = 0;
	const platform::CustomWarpDef* warps = platform::GetCustomMapWarps(&warpCount);
	ExpectEq(warpCount, static_cast<std::size_t>(1), "1 custom warp registered");
	if (warps != nullptr && warpCount == 1)
	{
		ExpectEq(warps[0].index, 49, "Warp index 49");
		ExpectTrue(std::strcmp(warps[0].mainName, "Swamp_of_Darkness") == 0, "Warp mainName matches OpenMU");
		ExpectTrue(std::strcmp(warps[0].subName, "Swamp of Darkness") == 0, "Warp subName matches UI");
		ExpectEq(warps[0].reqLevel, 300, "Warp reqLevel 300");
		ExpectEq(warps[0].reqZen, 15000, "Warp reqZen 15000");
		ExpectEq(warps[0].gateNum, 350, "Warp targets gate 350");
	}

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	return 1;
}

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

	// 3. Gates 350..354
	std::size_t gateCount = 0;
	const platform::CustomGateDef* gates = platform::GetCustomMapGates(&gateCount);
	ExpectEq(gateCount, static_cast<std::size_t>(5), "5 custom gates registered for Swamp of Darkness");
	if (gates != nullptr && gateCount == 5)
	{
		ExpectEq(gates[0].id, 350, "Gate 350 is safezone spawn");
		ExpectEq(gates[0].flag, 2, "Gate 350 is target flag 2");
		ExpectEq(gates[0].map, 83, "Gate 350 map 83");

		ExpectEq(gates[1].id, 351, "Gate 351 is hunting landing");
		ExpectEq(gates[1].flag, 2, "Gate 351 is target flag 2");

		ExpectEq(gates[2].id, 352, "Gate 352 is north safe->hunt portal");
		ExpectEq(gates[2].flag, 1, "Gate 352 is enter flag 1");
		ExpectEq(gates[2].target, 351, "Gate 352 targets 351");
		ExpectEq(gates[2].level, 300, "Gate 352 level req 300");

		ExpectEq(gates[3].id, 353, "Gate 353 is hunt->safe return portal");
		ExpectEq(gates[3].flag, 1, "Gate 353 is enter flag 1");
		ExpectEq(gates[3].target, 350, "Gate 353 targets 350");

		ExpectEq(gates[4].id, 354, "Gate 354 is south safe->Lorencia exit portal");
		ExpectEq(gates[4].flag, 1, "Gate 354 is enter flag 1");
		ExpectEq(gates[4].target, 17, "Gate 354 targets Lorencia gate 17");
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

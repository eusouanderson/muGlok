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
	// 1. Custom map table & legacy world file header ID acceptance
	std::size_t mapCount = 0;
	const platform::CustomMapDef* maps = platform::GetCustomMaps(&mapCount);
	ExpectEq(mapCount, static_cast<std::size_t>(8), "8 Phase 1 custom maps registered");
	(void)maps;

	ExpectTrue(platform::IsAcceptedWorldFileMapId(0, 1, 1), "Standard Lorencia ID matches folder 1");
	ExpectTrue(!platform::IsAcceptedWorldFileMapId(0, 1, 123), "Lorencia rejects legacy ID 123");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(75, 76, 95), "Map 75 accepts legacy ID 95");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(76, 77, 94), "Map 76 accepts legacy ID 94");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(82, 83, 41), "Map 82 accepts legacy ID 41");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(platform::kWorldSwampOfDarkness, 84, 84), "Map 83 accepts folder ID 84");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(platform::kWorldSwampOfDarkness, 84, 123), "Map 83 accepts legacy ID 123");
	ExpectTrue(!platform::IsAcceptedWorldFileMapId(platform::kWorldSwampOfDarkness, 84, 99), "Map 83 rejects unrelated ID 99");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(84, 85, 83), "Map 84 accepts legacy ID 83");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(85, 86, 87), "Map 85 accepts legacy ID 87");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(85, 86, 0), "Map 85 accepts legacy map header ID 0");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(87, 88, 88), "Map 87 accepts legacy ID 88");
	ExpectTrue(platform::IsAcceptedWorldFileMapId(92, 93, 7), "Map 92 accepts legacy ID 7");

	// 2. Custom map names & exit portals
	const char* expectedNames[][2] = {
		{"75", "Uruk Coast"},
		{"76", "Acheron Sanctuary"},
		{"82", "Event Square"},
		{"83", "Swamp of Darkness"},
		{"84", "Acheron"},
		{"85", "Debenter"},
		{"87", "Ferea"},
		{"92", "Custom Arena"},
	};
	int expectedIds[] = {75, 76, 82, 83, 84, 85, 87, 92};
	for (std::size_t i = 0; i < sizeof(expectedIds) / sizeof(expectedIds[0]); ++i)
	{
		const char* name = platform::GetCustomMapName(expectedIds[i]);
		ExpectTrue(name != nullptr && std::strcmp(name, expectedNames[i][1]) == 0, "Custom map name matches");
		ExpectTrue(platform::IsManagedCustomGateMap(static_cast<unsigned char>(expectedIds[i])), "Managed custom gate map flag");
		float px = 0.f, py = 0.f;
		ExpectTrue(platform::GetCustomMapExitPortal(expectedIds[i], &px, &py) && px > 0.f && py > 0.f, "Exit portal coords valid");
	}
	ExpectTrue(platform::GetCustomMapName(0) == nullptr, "Standard map returns nullptr for custom name");
	ExpectTrue(!platform::IsManagedCustomGateMap(0), "Map 0 is not a managed custom gate map");
	ExpectTrue(!platform::GetCustomMapExitPortal(0, nullptr, nullptr), "Map 0 has no custom exit portal");

	// 3. Managed gates (47 total: 25 for Map 83 + 22 for Maps 75,76,82,84,85,87,92)
	std::size_t gateCount = 0;
	const platform::CustomGateDef* gates = platform::GetCustomMapGates(&gateCount);
	ExpectEq(gateCount, static_cast<std::size_t>(47), "47 custom gates registered");
	if (gates != nullptr && gateCount == 47)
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

		for (std::size_t i = 0; i < gateCount; ++i)
		{
			ExpectTrue(platform::IsManagedCustomGateMap(gates[i].map), "Every custom gate belongs to a managed custom map");
			if (gates[i].flag == 1)
			{
				if (gates[i].target != 17)
				{
					const platform::CustomGateDef* tgt = findGate(gates[i].target);
					ExpectTrue(tgt != nullptr && tgt->flag == 2 && tgt->map == gates[i].map, "Internal enter gate links to same-map target gate");
				}
			}
		}

		const platform::CustomGateDef* g350 = findGate(350);
		ExpectTrue(g350 != nullptr && g350->flag == 2 && g350->map == 83, "Gate 350 valid");
		const platform::CustomGateDef* g354 = findGate(354);
		ExpectTrue(g354 != nullptr && g354->flag == 1 && g354->target == 17, "Gate 354 exits to Lorencia");

		unsigned short exitGateIds[] = {356, 358, 360, 362, 364, 366, 368};
		for (std::size_t i = 0; i < sizeof(exitGateIds) / sizeof(exitGateIds[0]); ++i)
		{
			const platform::CustomGateDef* eg = findGate(exitGateIds[i]);
			ExpectTrue(eg != nullptr && eg->flag == 1 && eg->target == 17, "Custom map exit gate links to Lorencia 17");
		}
	}

	// 4. Custom warps (9 total: 44 LorenMarket + 49 Swamp + 64..70)
	std::size_t warpCount = 0;
	const platform::CustomWarpDef* warps = platform::GetCustomMapWarps(&warpCount);
	ExpectEq(warpCount, static_cast<std::size_t>(9), "9 custom warps registered");
	if (warps != nullptr && warpCount == 9)
	{
		ExpectEq(warps[0].index, 44, "Warp 44 is Loren_Market");
		ExpectEq(warps[1].index, 49, "Warp 49 is Swamp_of_Darkness");
		for (int i = 0; i < 7; ++i)
		{
			ExpectEq(warps[2 + i].index, 64 + i, "Custom warp 64..70 sequential");
		}
	}

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	return 1;
}

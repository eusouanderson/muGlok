#include "Platform/Win32AutoHelperConfig.h"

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
}

int main()
{
	using namespace platform::win32_helper;

	Win32AutoHelperConfig cfg;
	cfg.auto_attack_enabled = true;
	cfg.attack_range_tiles = 10;
	cfg.use_selected_skill = true;
	cfg.pvp_attack_players = true;
	cfg.auto_potion_hp = true;
	cfg.auto_potion_hp_pct = 65;
	cfg.auto_potion_mp = true;
	cfg.auto_potion_mp_pct = 40;
	cfg.auto_loot_enabled = true;
	cfg.loot_range_tiles = 8;
	cfg.loot_mask = platform::mobile::kAutoLootJewels | platform::mobile::kAutoLootExcellent;

	Check(AddCustomLootName(&cfg, "Dragon Armor"), "adds Dragon Armor");
	Check(!AddCustomLootName(&cfg, "dragon armor +13"), "deduplicates same name with +13 suffix");
	Check(AddCustomLootName(&cfg, "Box of Kundun"), "adds Box of Kundun");
	Check(cfg.custom_item_names.size() == 2, "has 2 custom item names");

	const std::string ini = SerializeConfigToIni(cfg);
	const Win32AutoHelperConfig parsed = ParseConfigFromIni(ini);

	Check(parsed.auto_attack_enabled == true, "roundtrip auto_attack_enabled");
	Check(parsed.attack_range_tiles == 10, "roundtrip attack_range_tiles");
	Check(parsed.pvp_attack_players == true, "roundtrip pvp_attack_players");
	Check(parsed.auto_potion_hp && parsed.auto_potion_hp_pct == 65, "roundtrip auto_potion_hp");
	Check(parsed.auto_potion_mp && parsed.auto_potion_mp_pct == 40, "roundtrip auto_potion_mp");
	Check(parsed.auto_loot_enabled == true, "roundtrip auto_loot_enabled");
	Check(parsed.loot_range_tiles == 8, "roundtrip loot_range_tiles");
	Check(parsed.loot_mask == (platform::mobile::kAutoLootJewels | platform::mobile::kAutoLootExcellent), "roundtrip loot_mask");
	Check(parsed.custom_item_names.size() == 2 && parsed.custom_item_names[0] == "Dragon Armor" && parsed.custom_item_names[1] == "Box of Kundun", "roundtrip custom_item_names");

	Win32AutoHelperConfig rem = parsed;
	Check(RemoveCustomLootName(&rem, 0), "removes first custom name");
	Check(rem.custom_item_names.size() == 1 && rem.custom_item_names[0] == "Box of Kundun", "remaining name is Box of Kundun");

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

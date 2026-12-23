#include "Platform/Automation/AutoLootFilter.h"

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

	using platform::automation::AutoLootConfig;
	using platform::automation::AutoLootDecision;
	using platform::automation::AutoLootFilter;
	using platform::automation::LootCategory;
	using platform::automation::LootDecisionAction;
	using platform::automation::LootItemSnapshot;

	LootItemSnapshot MakeDrop(int32_t id, int32_t type, LootCategory cat, float tx, float ty, bool has_space = true)
	{
		LootItemSnapshot d;
		d.drop_id = id;
		d.item_type = type;
		d.category = cat;
		d.world_x = tx * 100.0f;
		d.world_y = ty * 100.0f;
		d.live = true;
		d.visible = true;
		d.has_inventory_space = has_space;
		return d;
	}

	void TestCategoriesWhitelistAndBlacklist()
	{
		AutoLootConfig cfg;
		cfg.loot_equipment = false;
		cfg.whitelist_types[0] = 500;
		cfg.whitelist_count = 1;
		cfg.blacklist_types[0] = 500; // blacklist must override whitelist
		cfg.blacklist_types[1] = 600; // blacklists a jewel
		cfg.blacklist_count = 2;
		cfg.whitelist_types[1] = 700; // whitelisted equipment
		cfg.whitelist_count = 2;

		AutoLootFilter filter(cfg);
		Check(filter.IsItemAllowed(MakeDrop(1, 1, LootCategory::Zen, 100, 100)), "zen allowed");
		Check(filter.IsItemAllowed(MakeDrop(2, 2, LootCategory::Jewel, 100, 100)), "jewel allowed");
		Check(!filter.IsItemAllowed(MakeDrop(3, 600, LootCategory::Jewel, 100, 100)), "blacklisted jewel blocked");
		Check(!filter.IsItemAllowed(MakeDrop(4, 3, LootCategory::Equipment, 100, 100)), "equipment disabled");
		Check(filter.IsItemAllowed(MakeDrop(5, 700, LootCategory::Equipment, 100, 100)), "whitelisted equipment overrides category");
		Check(!filter.IsItemAllowed(MakeDrop(6, 500, LootCategory::Equipment, 100, 100)), "blacklist overrides whitelist");
	}

	void TestInventoryFullDistanceRefusedAndAntiFlood()
	{
		AutoLootConfig cfg;
		cfg.max_pickup_distance_tiles = 2.5f;
		cfg.max_approach_radius_tiles = 8.0f;
		cfg.refused_drop_cooldown_ms = 5000;
		cfg.min_pickup_interval_ms = 250;
		AutoLootFilter filter(cfg);

		// Inventory full blocks jewel, allows Zen
		const LootItemSnapshot full_drops[] = {
			MakeDrop(10, 10, LootCategory::Jewel, 101.0f, 100.0f, false),
			MakeDrop(11, 11, LootCategory::Zen, 102.0f, 100.0f, false)
		};
		const AutoLootDecision d1 = filter.Evaluate(1000, 10000.0f, 10000.0f, 10000.0f, 10000.0f, full_drops, 2);
		Check(d1.action == LootDecisionAction::PickupNow && d1.drop_id == 11 && d1.blocked_by_inventory_full,
			"inventory full blocks jewel, collects Zen");

		// Anti-flood interval blocks immediate PickupNow
		const AutoLootDecision flood = filter.Evaluate(1100, 10000.0f, 10000.0f, 10000.0f, 10000.0f, full_drops, 2);
		Check(flood.action == LootDecisionAction::None, "anti-flood blocks pickup at +100ms");

		// Drop out of pickup range but inside anchor radius -> MoveToDrop
		const LootItemSnapshot far_drop = MakeDrop(20, 20, LootCategory::Excellent, 105.0f, 100.0f, true);
		const AutoLootDecision d2 = filter.Evaluate(1400, 10000.0f, 10000.0f, 10000.0f, 10000.0f, &far_drop, 1);
		Check(d2.action == LootDecisionAction::MoveToDrop && d2.drop_id == 20 && d2.move_tile_x == 105,
			"moves toward allowed drop inside anchor radius");

		// Drop outside anchor radius ignored
		const LootItemSnapshot outside = MakeDrop(21, 21, LootCategory::Ancient, 115.0f, 100.0f, true);
		const AutoLootDecision d3 = filter.Evaluate(1500, 10000.0f, 10000.0f, 10000.0f, 10000.0f, &outside, 1);
		Check(d3.action == LootDecisionAction::None, "ignores drop outside anchor radius");

		// Refused drop cooldown avoids infinite retry loop
		filter.MarkDropRefused(20, 1500);
		Check(filter.IsDropRefused(20, 2000), "drop marked refused");
		const AutoLootDecision ref = filter.Evaluate(2000, 10000.0f, 10000.0f, 10000.0f, 10000.0f, &far_drop, 1);
		Check(ref.action == LootDecisionAction::None, "skips refused drop during cooldown");
		Check(!filter.IsDropRefused(20, 7000), "refused cooldown expires cleanly");
	}
} // namespace

int main()
{
	TestCategoriesWhitelistAndBlacklist();
	TestInventoryFullDistanceRefusedAndAntiFlood();

	if (g_failures == 0)
	{
		std::printf("AutoLootFilterTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("AutoLootFilterTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

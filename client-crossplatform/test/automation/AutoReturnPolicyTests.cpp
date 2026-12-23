#include "Platform/Automation/AutoReturnPolicy.h"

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

	using platform::automation::AutoReturnConfig;
	using platform::automation::AutoReturnDecision;
	using platform::automation::AutoReturnPolicy;
	using platform::automation::AutoReturnSnapshot;
	using platform::automation::ReturnBlockReason;
	using platform::automation::ReturnMethod;
	using platform::automation::ReturnTrigger;

	void TestPriorityScrollWarpAndBlocks()
	{
		AutoReturnConfig cfg;
		cfg.enabled = true;
		cfg.return_on_inventory_full = true;
		cfg.return_on_out_of_potions = true;
		cfg.return_on_hero_died = true;
		cfg.prefer_town_portal_scroll = true;
		cfg.target_warp_index = 2; // Lorencia
		cfg.warp_zen_cost = 2000;
		cfg.warp_min_level = 10;
		AutoReturnPolicy policy(cfg);

		AutoReturnSnapshot snap;
		snap.hero_live = true;
		snap.hero_level = 50;
		snap.hero_zen = 5000;

		// Idle when nothing triggered
		Check(!policy.Evaluate(snap).triggered, "not triggered when healthy");

		// SafeZone never triggers
		snap.in_safe_zone = true;
		snap.inventory_full = true;
		Check(!policy.Evaluate(snap).triggered, "safe zone suppresses return");
		snap.in_safe_zone = false;

		// Prefers Town Portal Scroll when present
		snap.has_town_portal_scroll = true;
		snap.town_portal_slot_index = 14;
		const AutoReturnDecision scroll = policy.Evaluate(snap);
		Check(scroll.triggered && scroll.trigger == ReturnTrigger::InventoryFull
			&& scroll.method == ReturnMethod::UseTownPortalScroll && scroll.slot_or_warp_index == 14,
			"prefers TownPortalScroll");

		// Falls back to WarpToCity when no scroll
		snap.has_town_portal_scroll = false;
		snap.out_of_potions = true;
		const AutoReturnDecision warp = policy.Evaluate(snap);
		Check(warp.triggered && warp.trigger == ReturnTrigger::OutOfPotions
			&& warp.method == ReturnMethod::WarpToCity && warp.slot_or_warp_index == 2,
			"falls back to WarpToCity and prioritizes OutOfPotions");

		// Insufficient Zen blocks warp
		snap.hero_zen = 500;
		const AutoReturnDecision no_zen = policy.Evaluate(snap);
		Check(no_zen.method == ReturnMethod::PauseOnly && no_zen.block_reason == ReturnBlockReason::InsufficientZen,
			"insufficient zen pauses only");

		// Insufficient Level blocks warp
		snap.hero_zen = 5000;
		snap.hero_level = 5;
		const AutoReturnDecision low_lvl = policy.Evaluate(snap);
		Check(low_lvl.method == ReturnMethod::PauseOnly && low_lvl.block_reason == ReturnBlockReason::InsufficientLevel,
			"insufficient level pauses only");

		// Restricted event map always PauseOnly
		snap.hero_level = 100;
		snap.in_restricted_event_map = true;
		snap.has_town_portal_scroll = true;
		const AutoReturnDecision evt = policy.Evaluate(snap);
		Check(evt.method == ReturnMethod::PauseOnly && evt.block_reason == ReturnBlockReason::RestrictedEventMap,
			"restricted event map blocks teleport");

		// Hero death triggers PauseOnly when enabled
		snap.in_restricted_event_map = false;
		snap.hero_live = false;
		const AutoReturnDecision dead = policy.Evaluate(snap);
		Check(dead.triggered && dead.trigger == ReturnTrigger::HeroDied && dead.method == ReturnMethod::PauseOnly,
			"hero death triggers safe pause");
	}
} // namespace

int main()
{
	TestPriorityScrollWarpAndBlocks();

	if (g_failures == 0)
	{
		std::printf("AutoReturnPolicyTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("AutoReturnPolicyTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

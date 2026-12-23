#include "Platform/Automation/AutoLootFilter.h"
#include "Platform/Automation/AutoPotionController.h"
#include "Platform/Automation/SmartHuntController.h"
#include "Platform/Combat/CombatHudIndicators.h"
#include "Platform/MobileControls/MobileHudLayout.h"
#include "Platform/Telemetry/CombatTelemetry.h"

#include <chrono>
#include <cstdio>

namespace
{
	bool DummySkillLookup(void*, int32_t skill_id, platform::combat::SkillSpecSnapshot* out_spec)
	{
		platform::combat::SkillSpecSnapshot s;
		s.skill_id = skill_id;
		s.base_range_tiles = 4.0f;
		s.mana_cost = 10;
		s.requires_target = true;
		s.is_hostile = true;
		*out_spec = s;
		return true;
	}
} // namespace

int main()
{
	platform::mobile::MobileHudLayout hud;
	platform::mobile::HudVisibilityContext hud_ctx{ 853.3f, 480.0f, true, false, false };

	platform::combat::CombatHudIndicators indicators;
	platform::combat::CombatHudSnapshot ind_snap;
	ind_snap.has_target = true;
	ind_snap.target_distance_tiles = 3.0f;
	ind_snap.active_buff_count = 2;

	platform::automation::SmartHuntConfig hcfg;
	hcfg.primary_skill_id = 41;
	hcfg.tick_interval_ms = 200;
	platform::automation::SmartHuntController hunt(hcfg);
	hunt.Start(10000.0f, 10000.0f, 0);

	platform::combat::HeroCombatSnapshot hero;
	hero.live = true;
	hero.world_x = 10000.0f;
	hero.world_y = 10000.0f;
	hero.mana = 500;

	platform::combat::CombatEntitySnapshot mob;
	mob.index = 1;
	mob.kind = platform::combat::EntityKind::Monster;
	mob.world_x = 10200.0f;
	mob.world_y = 10000.0f;
	mob.live = true;
	mob.visible = true;

	platform::automation::AutoPotionController potion;
	platform::automation::AutoPotionSnapshot pot_snap;
	pot_snap.hero_live = true;
	pot_snap.hp = 800;
	pot_snap.max_hp = 1000;
	pot_snap.hp_potion_stock = 10;
	pot_snap.hp_slot_index = 0;

	platform::automation::AutoLootFilter loot;
	platform::automation::LootItemSnapshot drop;
	drop.drop_id = 1;
	drop.item_type = 7181;
	drop.category = platform::automation::LootCategory::Jewel;
	drop.world_x = 10100.0f;
	drop.world_y = 10000.0f;
	drop.live = true;
	drop.visible = true;

	platform::telemetry::CombatTelemetry telemetry;

	constexpr int kIterations = 10000;
	volatile int sink = 0;
	const auto t0 = std::chrono::steady_clock::now();
	for (int i = 0; i < kIterations; ++i)
	{
		const int64_t now_ms = static_cast<int64_t>(i) * 16;
		hud.UpdateContext(hud_ctx);
		indicators.Update(ind_snap, now_ms, 120);
		const auto cmd = hunt.Tick(now_ms, hero, &mob, 1, DummySkillLookup, nullptr);
		const auto pot = potion.Evaluate(pot_snap, now_ms);
		const auto lt = loot.Evaluate(now_ms, hero.world_x, hero.world_y, 10000.0f, 10000.0f, &drop, 1);
		telemetry.RecordDamageDealt(100, now_ms);
		sink += static_cast<int>(cmd.action) + static_cast<int>(pot.should_use) + static_cast<int>(lt.action);
	}
	const auto t1 = std::chrono::steady_clock::now();
	(void)sink;

	const double elapsed_us = std::chrono::duration<double, std::micro>(t1 - t0).count();
	const double avg_us = elapsed_us / static_cast<double>(kIterations);
	std::printf("CombatEnginePerfTests: iterations=%d avg_us_per_frame=%.3f (budget=500.000 us)\n",
		kIterations, avg_us);
	if (avg_us <= 500.0)
	{
		std::printf("CombatEnginePerfTests: ALL PASSED (checks=1, failures=0)\n");
		return 0;
	}
	std::fprintf(stderr, "FAIL: exceeded 0.5 ms/frame budget (%.3f us)\n", avg_us);
	return 1;
}

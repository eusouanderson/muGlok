#include "Platform/Automation/SmartHuntController.h"

#include <cmath>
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

	using platform::automation::SmartHuntActionType;
	using platform::automation::SmartHuntCommand;
	using platform::automation::SmartHuntConfig;
	using platform::automation::SmartHuntController;
	using platform::automation::SmartHuntState;
	using platform::automation::SmartHuntStopReason;
	using platform::combat::CombatEntitySnapshot;
	using platform::combat::EntityKind;
	using platform::combat::HeroCombatSnapshot;
	using platform::combat::SkillSpecSnapshot;

	struct MockSkills
	{
		SkillSpecSnapshot skills[2];
	};

	bool LookupSkill(void* ctx, int32_t skill_id, SkillSpecSnapshot* out_spec)
	{
		auto* s = static_cast<MockSkills*>(ctx);
		for (int i = 0; i < 2; ++i)
		{
			if (s->skills[i].skill_id == skill_id)
			{
				*out_spec = s->skills[i];
				return true;
			}
		}
		return false;
	}

	HeroCombatSnapshot MakeHero(float tx = 100.0f, float ty = 100.0f)
	{
		HeroCombatSnapshot h;
		h.index = 0;
		h.world_x = tx * 100.0f;
		h.world_y = ty * 100.0f;
		h.live = true;
		h.mana = 200;
		h.stamina = 100;
		return h;
	}

	CombatEntitySnapshot MakeEntity(int32_t idx, EntityKind kind, float tx, float ty)
	{
		CombatEntitySnapshot e;
		e.index = idx;
		e.kind = kind;
		e.world_x = tx * 100.0f;
		e.world_y = ty * 100.0f;
		e.live = true;
		e.visible = true;
		e.hp = 100;
		e.max_hp = 100;
		return e;
	}

	MockSkills MakeSkills()
	{
		MockSkills ms;
		ms.skills[0].skill_id = 41;
		ms.skills[0].base_range_tiles = 3.0f;
		ms.skills[0].mana_cost = 25;
		ms.skills[0].requires_target = true;
		ms.skills[0].is_hostile = true;

		ms.skills[1].skill_id = 19;
		ms.skills[1].base_range_tiles = 2.5f;
		ms.skills[1].mana_cost = 0;
		ms.skills[1].requires_target = true;
		ms.skills[1].is_hostile = true;
		return ms;
	}

	void TestConfigClampsAndPvEStrictFilter()
	{
		SmartHuntConfig cfg;
		cfg.hunt_radius_tiles = 999.0f; // clamped to 30
		cfg.tick_interval_ms = 50;      // clamped to 150
		cfg.primary_skill_id = 41;
		cfg.fallback_skill_id = 19;
		SmartHuntController ctrl(cfg);

		Check(std::fabs(ctrl.GetConfig().hunt_radius_tiles - 30.0f) < 0.01f, "radius clamped max 30");
		Check(ctrl.GetConfig().tick_interval_ms == 150, "tick interval clamped min 150ms");

		cfg.hunt_radius_tiles = 8.0f;
		cfg.tick_interval_ms = 200;
		ctrl.Configure(cfg);
		ctrl.Start(10000.0f, 10000.0f, 1000);

		MockSkills ms = MakeSkills();
		const HeroCombatSnapshot hero = MakeHero(100.0f, 100.0f);
		// Only a Player, an NPC, and a Monster outside hunt radius
		const CombatEntitySnapshot entities[] = {
			MakeEntity(1, EntityKind::Player, 101.0f, 100.0f),
			MakeEntity(2, EntityKind::Npc, 101.5f, 100.0f),
			MakeEntity(3, EntityKind::Monster, 112.0f, 100.0f) // dist 12 > radius 8
		};
		const SmartHuntCommand cmd = ctrl.Tick(1000, hero, entities, 3, LookupSkill, &ms);
		Check(cmd.action == SmartHuntActionType::None, "never targets Player, NPC, or out-of-radius monster");
		Check(cmd.state == SmartHuntState::SearchingTarget, "remains SearchingTarget");
	}

	void TestAttackFallbackChaseBlacklistAndLeash()
	{
		SmartHuntConfig cfg;
		cfg.hunt_radius_tiles = 10.0f;
		cfg.leash_margin_tiles = 1.5f;
		cfg.tick_interval_ms = 200;
		cfg.move_timeout_ms = 1000;
		cfg.target_blacklist_ms = 5000;
		cfg.primary_skill_id = 41;
		cfg.fallback_skill_id = 19;
		SmartHuntController ctrl(cfg);
		ctrl.Start(10000.0f, 10000.0f, 1000);

		MockSkills ms = MakeSkills();
		HeroCombatSnapshot hero = MakeHero(100.0f, 100.0f);
		CombatEntitySnapshot mob = MakeEntity(10, EntityKind::Monster, 102.0f, 100.0f);

		// Primary skill cast
		const SmartHuntCommand c1 = ctrl.Tick(1000, hero, &mob, 1, LookupSkill, &ms);
		Check(c1.action == SmartHuntActionType::CastSkill && c1.skill_id == 41 && c1.state == SmartHuntState::Attacking,
			"casts primary skill in range");

		// Tick throttle blocks polling at +50ms
		const SmartHuntCommand throttled = ctrl.Tick(1050, hero, &mob, 1, LookupSkill, &ms);
		Check(throttled.action == SmartHuntActionType::None, "tick throttled within 200ms");

		// Low mana falls back to skill 19
		hero.mana = 0;
		const SmartHuntCommand fb = ctrl.Tick(1200, hero, &mob, 1, LookupSkill, &ms);
		Check(fb.action == SmartHuntActionType::CastSkill && fb.skill_id == 19, "falls back to zero-mana skill");

		// Target kill increments counter and clears target
		ctrl.NotifyTargetKilled(10);
		Check(ctrl.GetStats().kills == 1 && ctrl.GetCurrentTargetIndex() == -1, "kill recorded and target cleared");

		// Unreachable target chased then blacklisted after move_timeout_ms
		hero.mana = 200;
		mob.world_x = 10800.0f; // dist 8 > skill range 3
		const SmartHuntCommand m1 = ctrl.Tick(1400, hero, &mob, 1, LookupSkill, &ms);
		Check(m1.action == SmartHuntActionType::MoveToTile && m1.state == SmartHuntState::MovingToTarget,
			"moves toward out-of-range monster");
		Check(m1.move_tile_x == 108 && m1.move_tile_y == 100, "move tile matches monster tile");

		const SmartHuntCommand m2 = ctrl.Tick(2500, hero, &mob, 1, LookupSkill, &ms);
		Check(m2.action == SmartHuntActionType::None && ctrl.IsTargetBlacklisted(10, 2500),
			"unreachable monster blacklisted after timeout");
		Check(!ctrl.IsTargetBlacklisted(10, 8000), "blacklist expires cleanly");

		// Leash return to anchor
		hero.world_x = 11500.0f; // dist 15 > 10 + 1.5
		const SmartHuntCommand leash = ctrl.Tick(2800, hero, &mob, 1, LookupSkill, &ms);
		Check(leash.state == SmartHuntState::ReturningToAnchor && leash.action == SmartHuntActionType::MoveToTile,
			"leash triggers return to anchor");
		Check(leash.move_tile_x == 100 && leash.move_tile_y == 100, "return tile matches anchor");
	}

	void TestPrioritiesAndInterrupts()
	{
		SmartHuntConfig cfg;
		cfg.hunt_radius_tiles = 10.0f;
		cfg.tick_interval_ms = 200;
		SmartHuntController ctrl(cfg);
		ctrl.Start(10000.0f, 10000.0f, 1000);

		MockSkills ms = MakeSkills();
		HeroCombatSnapshot hero = MakeHero(100.0f, 100.0f);

		ctrl.NotifyLootPending(true);
		Check(ctrl.Tick(1000, hero, nullptr, 0, LookupSkill, &ms).state == SmartHuntState::Looting, "loot state active");

		ctrl.NotifySurvivalNeeded(true);
		Check(ctrl.Tick(1200, hero, nullptr, 0, LookupSkill, &ms).state == SmartHuntState::RecoveringSurvival,
			"survival overrides loot");

		ctrl.NotifyReturnToTownRequested(SmartHuntStopReason::InventoryFull);
		const SmartHuntCommand ret = ctrl.Tick(1400, hero, nullptr, 0, LookupSkill, &ms);
		Check(ret.state == SmartHuntState::ReturningToTown && ret.stop_reason == SmartHuntStopReason::InventoryFull,
			"return to town overrides survival");

		// Manual input pauses immediately
		ctrl.OnManualInput();
		Check(!ctrl.IsActive() && ctrl.GetStopReason() == SmartHuntStopReason::ManualInput, "manual input pauses hunt");

		// SafeZone pauses immediately (even bypassing tick throttle)
		ctrl.Start(10000.0f, 10000.0f, 2000);
		hero.in_safe_zone = true;
		const SmartHuntCommand safe = ctrl.Tick(2010, hero, nullptr, 0, LookupSkill, &ms);
		Check(safe.state == SmartHuntState::PausedInterrupted && safe.stop_reason == SmartHuntStopReason::EnteredSafeZone,
			"safe zone pauses immediately");

		// Hero death pauses immediately
		ctrl.Start(10000.0f, 10000.0f, 3000);
		hero.in_safe_zone = false;
		hero.live = false;
		const SmartHuntCommand dead = ctrl.Tick(3010, hero, nullptr, 0, LookupSkill, &ms);
		Check(dead.state == SmartHuntState::PausedInterrupted && dead.stop_reason == SmartHuntStopReason::HeroDied,
			"hero death pauses immediately");

		// Map change pauses immediately
		ctrl.Start(10000.0f, 10000.0f, 4000);
		ctrl.OnMapChanged();
		Check(ctrl.GetState() == SmartHuntState::PausedInterrupted && ctrl.GetStopReason() == SmartHuntStopReason::MapChanged,
			"map change pauses hunt");
	}
} // namespace

int main()
{
	TestConfigClampsAndPvEStrictFilter();
	TestAttackFallbackChaseBlacklistAndLeash();
	TestPrioritiesAndInterrupts();

	if (g_failures == 0)
	{
		std::printf("SmartHuntFsmTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("SmartHuntFsmTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

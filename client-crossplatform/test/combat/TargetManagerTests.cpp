#include "Platform/Combat/TargetManager.h"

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

	bool Near(float a, float b, float eps = 1e-3f)
	{
		return std::fabs(a - b) <= eps;
	}

	using platform::combat::CombatEntitySnapshot;
	using platform::combat::CombatMode;
	using platform::combat::EntityKind;
	using platform::combat::HeroCombatSnapshot;
	using platform::combat::TargetManager;

	CombatEntitySnapshot MakeEntity(
		int32_t index,
		EntityKind kind,
		float tile_x,
		float tile_y,
		bool live = true,
		bool visible = true)
	{
		CombatEntitySnapshot e;
		e.index = index;
		e.kind = kind;
		e.world_x = tile_x * 100.0f;
		e.world_y = tile_y * 100.0f;
		e.live = live;
		e.visible = visible;
		e.hp = live ? 100 : 0;
		e.max_hp = 100;
		return e;
	}

	HeroCombatSnapshot MakeHero(float tile_x = 100.0f, float tile_y = 100.0f)
	{
		HeroCombatSnapshot h;
		h.index = 0;
		h.world_x = tile_x * 100.0f;
		h.world_y = tile_y * 100.0f;
		h.live = true;
		return h;
	}

	void TestDistanceAndSelectability()
	{
		Check(Near(TargetManager::DistanceTiles(0.0f, 0.0f, 300.0f, 400.0f), 5.0f), "distance 3-4-5 tiles");

		const CombatEntitySnapshot self = MakeEntity(0, EntityKind::Player, 100, 100);
		const CombatEntitySnapshot npc = MakeEntity(1, EntityKind::Npc, 101, 100);
		const CombatEntitySnapshot dead_mon = MakeEntity(2, EntityKind::Monster, 101, 100, false, true);
		const CombatEntitySnapshot hid_mon = MakeEntity(3, EntityKind::Monster, 101, 100, true, false);
		CombatEntitySnapshot safe_mon = MakeEntity(4, EntityKind::Monster, 101, 100);
		safe_mon.in_safe_zone = true;
		const CombatEntitySnapshot player = MakeEntity(5, EntityKind::Player, 102, 100);
		CombatEntitySnapshot party_player = MakeEntity(6, EntityKind::Player, 102, 100);
		party_player.is_party_member = true;
		CombatEntitySnapshot guild_player = MakeEntity(7, EntityKind::Player, 102, 100);
		guild_player.is_guild_ally = true;

		Check(!TargetManager::IsEntitySelectable(self, 0, CombatMode::PvP, true, false), "cannot select self");
		Check(!TargetManager::IsEntitySelectable(npc, 0, CombatMode::PvE, true, false), "cannot select NPC");
		Check(!TargetManager::IsEntitySelectable(dead_mon, 0, CombatMode::PvE, true, false), "cannot select dead monster");
		Check(!TargetManager::IsEntitySelectable(hid_mon, 0, CombatMode::PvE, true, false), "cannot select hidden monster");
		Check(!TargetManager::IsEntitySelectable(safe_mon, 0, CombatMode::PvE, true, false), "cannot select safe zone target");
		Check(TargetManager::IsEntitySelectable(safe_mon, 0, CombatMode::PvE, true, true), "safe zone allowed when flag set");

		Check(!TargetManager::IsEntitySelectable(player, 0, CombatMode::PvE, true, false), "PvE blocks hostile player");
		Check(!TargetManager::IsEntitySelectable(player, 0, CombatMode::BossHunt, true, false), "BossHunt blocks hostile player");
		Check(TargetManager::IsEntitySelectable(player, 0, CombatMode::PvP, true, false), "PvP allows hostile player");
		Check(!TargetManager::IsEntitySelectable(party_player, 0, CombatMode::PvP, true, false), "PvP blocks party member");
		Check(!TargetManager::IsEntitySelectable(guild_player, 0, CombatMode::GuildWar, true, false), "GuildWar blocks guild ally");
		Check(TargetManager::IsEntitySelectable(party_player, 0, CombatMode::PvE, false, true), "support skill allows party player");
	}

	void TestManualPriorityAndLock()
	{
		TargetManager tm;
		const HeroCombatSnapshot hero = MakeHero();
		CombatEntitySnapshot entities[] = {
			MakeEntity(10, EntityKind::Monster, 101.0f, 100.0f),
			MakeEntity(20, EntityKind::Monster, 105.0f, 100.0f)
		};

		tm.SetManualTarget(20, true);
		Check(tm.IsManualSelection(), "manual flag set");
		Check(tm.IsTargetLocked(), "lock flag set");

		// Smart target must NOT override valid manual/locked target even though 10 is closer
		const int32_t picked = tm.SelectSmartTarget(entities, 2, hero, CombatMode::PvE, 6.0f, 10.0f);
		Check(picked == 20, "manual locked target preserved over closer monster");

		// Death of manual target clears selection and allows smart pick
		entities[1].live = false;
		const int32_t after_death = tm.SelectSmartTarget(entities, 2, hero, CombatMode::PvE, 6.0f, 10.0f);
		Check(after_death == 10, "smart target picks remaining monster after locked target dies");
		Check(!tm.IsTargetLocked(), "lock cleared after target death");
		Check(!tm.IsManualSelection(), "smart pick is not manual");

		Check(tm.LockCurrentTarget(), "LockCurrentTarget succeeds with active target");
		Check(tm.IsTargetLocked(), "target locked");
		tm.UnlockTarget();
		Check(!tm.IsTargetLocked(), "target unlocked");

		tm.OnMapChanged();
		Check(tm.GetCurrentTargetIndex() == -1, "map change clears target");
		Check(!tm.LockCurrentTarget(), "LockCurrentTarget fails when empty");
	}

	void TestSmartTargetPriorityAndAutoDisabled()
	{
		TargetManager tm;
		const HeroCombatSnapshot hero = MakeHero();
		CombatEntitySnapshot entities[] = {
			MakeEntity(1, EntityKind::Monster, 109.0f, 100.0f), // out of skill range (9 tiles)
			MakeEntity(2, EntityKind::Monster, 104.0f, 100.0f), // in skill range (4 tiles)
			MakeEntity(3, EntityKind::Monster, 102.0f, 100.0f), // in skill range (2 tiles)
			MakeEntity(4, EntityKind::Monster, 108.0f, 100.0f)  // boss (8 tiles)
		};
		entities[3].is_boss = true;

		// PvE picks closest in skill range (index 3)
		Check(tm.SelectSmartTarget(entities, 4, hero, CombatMode::PvE, 5.0f, 12.0f) == 3, "PvE picks nearest in range");

		// BossHunt prioritizes boss even if further than normal mob (as long as within scan range)
		tm.Clear();
		Check(tm.SelectSmartTarget(entities, 4, hero, CombatMode::BossHunt, 5.0f, 12.0f) == 4, "BossHunt prioritizes boss");

		// Out of scan range returns -1
		tm.Clear();
		Check(tm.SelectSmartTarget(entities, 4, hero, CombatMode::PvE, 1.0f, 1.5f) == -1, "no target within scan range");

		// Disabled auto-select returns -1 when no target
		tm.SetAutoSelectEnabled(false);
		Check(!tm.IsAutoSelectEnabled(), "auto-select disabled");
		Check(tm.SelectSmartTarget(entities, 4, hero, CombatMode::PvE, 6.0f, 12.0f) == -1, "auto-select off skips pick");
		tm.SetAutoSelectEnabled(true);

		// In-range beats closer? Wait: check range preference when out-of-range vs in-range
		tm.Clear();
		entities[1].world_x = 10300.0f;
		entities[2].visible = false;
		entities[3].is_boss = false;
		Check(tm.SelectSmartTarget(entities, 4, hero, CombatMode::PvE, 5.0f, 12.0f) == 2, "nearest visible monster picked");
	}

	void TestCycleNextTargetDeterministicWrap()
	{
		TargetManager tm;
		const HeroCombatSnapshot hero = MakeHero();
		CombatEntitySnapshot entities[] = {
			MakeEntity(30, EntityKind::Monster, 106.0f, 100.0f), // dist 6
			MakeEntity(10, EntityKind::Monster, 102.0f, 100.0f), // dist 2
			MakeEntity(20, EntityKind::Monster, 104.0f, 100.0f), // dist 4
			MakeEntity(99, EntityKind::Monster, 120.0f, 100.0f), // dist 20 (out of range)
			MakeEntity(25, EntityKind::Monster, 104.0f, 100.0f)  // dist 4 (tie-break by index)
		};

		Check(tm.CycleNextTarget(entities, 5, hero, CombatMode::PvE, 10.0f) == 10, "cycle 1 -> dist 2 (10)");
		Check(tm.CycleNextTarget(entities, 5, hero, CombatMode::PvE, 10.0f) == 20, "cycle 2 -> dist 4 (20)");
		Check(tm.CycleNextTarget(entities, 5, hero, CombatMode::PvE, 10.0f) == 25, "cycle 3 -> dist 4 tie (25)");
		Check(tm.CycleNextTarget(entities, 5, hero, CombatMode::PvE, 10.0f) == 30, "cycle 4 -> dist 6 (30)");
		Check(tm.CycleNextTarget(entities, 5, hero, CombatMode::PvE, 10.0f) == 10, "cycle 5 -> wraps to 10");

		// Hero death clears target and refuses cycle
		HeroCombatSnapshot dead_hero = hero;
		dead_hero.live = false;
		Check(tm.CycleNextTarget(entities, 5, dead_hero, CombatMode::PvE, 10.0f) == -1, "dead hero cannot cycle");
		Check(tm.GetCurrentTargetIndex() == -1, "target cleared on dead hero cycle");
	}
} // namespace

int main()
{
	TestDistanceAndSelectability();
	TestManualPriorityAndLock();
	TestSmartTargetPriorityAndAutoDisabled();
	TestCycleNextTargetDeterministicWrap();

	if (g_failures == 0)
	{
		std::printf("TargetManagerTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("TargetManagerTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

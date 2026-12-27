#include "Platform/MobileControls/MobileCombatCluster.h"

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

	using platform::mobile::CombatHudAction;
	using platform::mobile::CombatHudActionType;
	using platform::mobile::MobileCombatCluster;
	using platform::mobile::NearbyCandidate;

	void TestAttackHeldAndQueue()
	{
		MobileCombatCluster cluster;
		Check(!cluster.IsAttackHeld(), "initial attack not held");
		cluster.SetAttackHeld(true);
		Check(cluster.IsAttackHeld(), "attack held true");

		Check(!cluster.EnqueueAction(CombatHudActionType::None, 0), "none action rejected");

		for (int i = 0; i < platform::mobile::kMaxQueuedHudActions; ++i)
		{
			Check(cluster.EnqueueAction(CombatHudActionType::UsePotionSlot, i), "enqueue within capacity");
		}
		Check(!cluster.EnqueueAction(CombatHudActionType::LootPickup, 0), "enqueue rejected when full");
		Check(cluster.GetPendingActionCount() == platform::mobile::kMaxQueuedHudActions, "queue count full");

		CombatHudAction out;
		Check(cluster.PopAction(&out) && out.type == CombatHudActionType::UsePotionSlot && out.slot_index == 0, "fifo pop 0");
		Check(cluster.EnqueueAction(CombatHudActionType::LootPickup, 0), "enqueue after pop wraps");

		for (int i = 1; i < platform::mobile::kMaxQueuedHudActions; ++i)
		{
			Check(cluster.PopAction(&out) && out.slot_index == i, "fifo pop sequential");
		}
		Check(cluster.PopAction(&out) && out.type == CombatHudActionType::LootPickup, "wrapped loot popped last");
		Check(!cluster.PopAction(&out), "pop empty returns false");

		cluster.SetAttackHeld(true);
		(void)cluster.EnqueueAction(CombatHudActionType::TargetCycle);
		cluster.Reset();
		Check(!cluster.IsAttackHeld() && cluster.GetPendingActionCount() == 0, "reset clears attack and queue");
	}

	void TestTargetCyclingAndAutoTarget()
	{
		const NearbyCandidate list[] = {
			{ 10, 900.0f, true },
			{ 5,  200.0f, true },
			{ 7,  500.0f, false },    // non-monster ignored
			{ 9,  2000000.0f, true }, // out of range ignored
			{ 3,  200.0f, true }      // tie dist, smaller index comes first
		};
		// Sorted valid: 3 (200), 5 (200), 10 (900)
		Check(MobileCombatCluster::PickNextNearbyTarget(-1, list, 5) == 3, "first cycle picks nearest tie-broken");
		Check(MobileCombatCluster::PickNextNearbyTarget(3, list, 5) == 5, "cycle advances 3->5");
		Check(MobileCombatCluster::PickNextNearbyTarget(5, list, 5) == 10, "cycle advances 5->10");
		Check(MobileCombatCluster::PickNextNearbyTarget(10, list, 5) == 3, "cycle wraps 10->3");
		Check(MobileCombatCluster::PickNextNearbyTarget(99, list, 5) == 3, "missing target resets to nearest");
		Check(MobileCombatCluster::PickNextNearbyTarget(-1, nullptr, 0) == -1, "empty returns -1");

		// Auto target keeps current valid monster, falls back when invalid/dead
		Check(MobileCombatCluster::PickBestAutoTarget(10, list, 5) == 10, "auto keeps valid target");
		Check(MobileCombatCluster::PickBestAutoTarget(7, list, 5) == 3, "auto replaces non-monster with nearest");
		Check(MobileCombatCluster::PickBestAutoTarget(-1, list, 5) == 3, "auto selects nearest when none");
	}

	void TestBadgeThrottle()
	{
		MobileCombatCluster cluster;
		Check(cluster.ShouldRefreshBadges(1000, 250), "first badge refresh true");
		Check(!cluster.ShouldRefreshBadges(1100, 250), "throttled at +100ms");
		Check(!cluster.ShouldRefreshBadges(1249, 250), "throttled at +249ms");
		Check(cluster.ShouldRefreshBadges(1250, 250), "refreshes at +250ms");
		cluster.Reset();
		Check(cluster.ShouldRefreshBadges(1260, 250), "reset allows immediate refresh");
	}
	void TestModifiersAndShortcutActions()
	{
		MobileCombatCluster cluster;
		Check(!cluster.IsAltModifierActive() && !cluster.IsCtrlModifierActive(), "modifiers default false");
		cluster.SetAltModifier(true);
		cluster.SetCtrlModifier(true);
		Check(cluster.IsAltModifierActive() && cluster.IsCtrlModifierActive(), "modifiers active");
		cluster.Reset();
		Check(!cluster.IsAltModifierActive() && !cluster.IsCtrlModifierActive(), "reset clears modifiers");

		Check(cluster.EnqueueAction(CombatHudActionType::OpenChat), "enqueue OpenChat");
		Check(cluster.EnqueueAction(CombatHudActionType::ToggleShortcutWindow, 14), "enqueue ToggleShortcutWindow");
		Check(cluster.EnqueueAction(CombatHudActionType::ToggleAutoAttack), "enqueue ToggleAutoAttack");
		Check(cluster.EnqueueAction(CombatHudActionType::OpenSystemMenu), "enqueue OpenSystemMenu");
		CombatHudAction out;
		Check(cluster.PopAction(&out) && out.type == CombatHudActionType::OpenChat, "pop OpenChat");
		Check(cluster.PopAction(&out) && out.type == CombatHudActionType::ToggleShortcutWindow && out.slot_index == 14, "pop ToggleShortcutWindow");
		Check(cluster.PopAction(&out) && out.type == CombatHudActionType::ToggleAutoAttack, "pop ToggleAutoAttack");
		Check(cluster.PopAction(&out) && out.type == CombatHudActionType::OpenSystemMenu, "pop OpenSystemMenu");
	}
	void TestAutoAttackEvaluation()
	{
		using platform::mobile::AutoAttackContext;
		using platform::mobile::AutoAttackDecision;

		const NearbyCandidate monsters[] = {
			{ 12, 490000.0f, true },  // 7 tiles
			{ 8,  250000.0f, true },  // 5 tiles (nearest)
			{ 15, 720000.0f, true },  // ~8.5 tiles (outside acquire=640k, inside keep=810k)
			{ 20, 100000.0f, false }  // non-monster ignored
		};

		// Disabled: never attacks, does not clear manual target
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = false;
			ctx.current_target = 12;
			ctx.current_target_valid = true;
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(!d.should_attack && !d.should_clear_target, "auto disabled leaves manual target untouched");
		}

		// Enabled: acquires nearest monster within 8 tiles using skill
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = true;
			ctx.can_use_offensive_skill = true;
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(d.should_attack && d.target_client_index == 8 && d.use_skill, "auto acquires nearest monster with skill");
		}

		// Hysteresis: keeps valid target between 8 and 9 tiles (720k <= 810k)
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = true;
			ctx.current_target = 15;
			ctx.current_target_valid = true;
			ctx.current_target_dist_sq = 720000.0f;
			ctx.can_use_offensive_skill = false;
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(d.should_attack && d.target_client_index == 15 && !d.use_skill, "auto keeps target in hysteresis band and falls back to basic attack");
		}

		// Out of keep range -> switches to nearest monster in acquire range
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = true;
			ctx.current_target = 15;
			ctx.current_target_valid = true;
			ctx.current_target_dist_sq = 900000.0f;
			ctx.can_use_offensive_skill = true;
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(d.should_attack && d.target_client_index == 8, "auto switches when current target leaves keep range");
		}

		// Dead/invalid current target -> switches immediately
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = true;
			ctx.current_target = 12;
			ctx.current_target_valid = false;
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(d.should_attack && d.target_client_index == 8, "auto replaces dead/invalid target");
		}

		// Yields immediately to joystick or manual pointer
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = true;
			ctx.joystick_active = true;
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(!d.should_attack && d.should_clear_target, "auto yields to active joystick");

			ctx.joystick_active = false;
			ctx.manual_pointer_active = true;
			d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(!d.should_attack && d.should_clear_target, "auto yields to manual tap");
		}

		// Stops in safe zone, dead, or incapacitated
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = true;
			ctx.hero_in_safe_zone = true;
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(!d.should_attack && d.should_clear_target, "auto pauses in safe zone");

			ctx.hero_in_safe_zone = false;
			ctx.hero_dead = true;
			d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(!d.should_attack && d.should_clear_target, "auto pauses when dead");

			ctx.hero_dead = false;
			ctx.hero_incapacitated = true;
			d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(!d.should_attack && d.should_clear_target, "auto pauses when stunned/sleeping");
		}

		// Manual ATK hold defers without clearing target
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = true;
			ctx.manual_attack_held = true;
			ctx.current_target = 12;
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, monsters, 4);
			Check(!d.should_attack && !d.should_clear_target && d.target_client_index == 12, "manual ATK hold defers cleanly");
		}

		// No monsters nearby -> clears target
		{
			AutoAttackContext ctx;
			ctx.auto_attack_enabled = true;
			const NearbyCandidate far[] = { { 1, 900000.0f, true } };
			AutoAttackDecision d = MobileCombatCluster::EvaluateAutoAttack(ctx, far, 1);
			Check(!d.should_attack && d.should_clear_target, "auto clears when no monster in acquire radius");
		}

		// Active toggle flag reset
		MobileCombatCluster cluster;
		cluster.SetAutoAttackActive(true);
		Check(cluster.IsAutoAttackActive(), "auto attack active flag true");
		cluster.Reset();
		Check(!cluster.IsAutoAttackActive(), "reset clears auto attack active flag");
	}
} // namespace

int main()
{
	TestAttackHeldAndQueue();
	TestTargetCyclingAndAutoTarget();
	TestBadgeThrottle();
	TestModifiersAndShortcutActions();
	TestAutoAttackEvaluation();

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

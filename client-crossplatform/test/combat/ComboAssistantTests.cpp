#include "Platform/Combat/ComboAssistant.h"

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

	using platform::combat::CombatEntitySnapshot;
	using platform::combat::CombatMode;
	using platform::combat::ComboAssistant;
	using platform::combat::ComboSequenceConfig;
	using platform::combat::ComboStepState;
	using platform::combat::EntityKind;
	using platform::combat::HeroCombatSnapshot;
	using platform::combat::SkillCastDecision;
	using platform::combat::SkillCastStatus;
	using platform::combat::SkillSpecSnapshot;

	struct MockWorld
	{
		SkillSpecSnapshot skills[3];
		CombatEntitySnapshot target;
	};

	bool LookupSkill(void* ctx, int32_t skill_id, SkillSpecSnapshot* out_spec)
	{
		auto* w = static_cast<MockWorld*>(ctx);
		for (int i = 0; i < 3; ++i)
		{
			if (w->skills[i].skill_id == skill_id)
			{
				*out_spec = w->skills[i];
				return true;
			}
		}
		return false;
	}

	bool LookupTarget(void* ctx, int32_t target_index, CombatEntitySnapshot* out_target)
	{
		auto* w = static_cast<MockWorld*>(ctx);
		if (w->target.index == target_index)
		{
			*out_target = w->target;
			return true;
		}
		return false;
	}

	HeroCombatSnapshot MakeHero()
	{
		HeroCombatSnapshot h;
		h.index = 0;
		h.world_x = 10000.0f;
		h.world_y = 10000.0f;
		h.live = true;
		h.mana = 500;
		h.stamina = 200;
		return h;
	}

	MockWorld MakeWorld()
	{
		MockWorld w;
		const int32_t ids[3] = { 19, 41, 43 };
		for (int i = 0; i < 3; ++i)
		{
			w.skills[i].skill_id = ids[i];
			w.skills[i].base_range_tiles = 4.0f;
			w.skills[i].mana_cost = 10;
			w.skills[i].requires_target = true;
			w.skills[i].is_hostile = true;
		}
		w.target.index = 55;
		w.target.kind = EntityKind::Monster;
		w.target.world_x = 10200.0f;
		w.target.world_y = 10000.0f;
		w.target.live = true;
		w.target.visible = true;
		return w;
	}

	ComboSequenceConfig MakeDkCombo(bool repeat = false)
	{
		ComboSequenceConfig cfg;
		cfg.skill_ids[0] = 19;
		cfg.skill_ids[1] = 41;
		cfg.skill_ids[2] = 43;
		cfg.length = 3;
		cfg.step_timeout_ms = 2000;
		cfg.enabled_in_pve = true;
		cfg.enabled_in_pvp = true;
		cfg.repeat_while_held = repeat;
		return cfg;
	}

	void TestStateConfirmedProgressionAndNoAutoLoop()
	{
		ComboAssistant combo(MakeDkCombo(false));
		MockWorld world = MakeWorld();
		const HeroCombatSnapshot hero = MakeHero();
		int32_t skill = -1;
		SkillCastDecision dec;

		// Inactive player input never emits
		Check(!combo.EvaluateNextSkill(false, CombatMode::PvE, 55, 1000, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"inactive input blocked");

		// Step 0
		Check(combo.EvaluateNextSkill(true, CombatMode::PvE, 55, 1000, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"step 0 emitted");
		Check(skill == 19 && combo.GetState() == ComboStepState::WaitingConfirmation, "step 0 waits confirmation");

		// Must NOT advance blindly even after 1500ms without confirmation
		Check(!combo.EvaluateNextSkill(true, CombatMode::PvE, 55, 2500, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"does not advance without confirmation");

		// Wrong skill confirmation ignored
		Check(!combo.OnSkillCastConfirmed(41, 2550), "wrong skill confirmation ignored");

		// Correct confirmation advances to step 1
		Check(combo.OnSkillCastConfirmed(19, 2600), "step 0 confirmed");
		Check(combo.GetCurrentStepIndex() == 1 && combo.GetState() == ComboStepState::Ready, "advanced to step 1");

		Check(combo.EvaluateNextSkill(true, CombatMode::PvE, 55, 2700, hero, LookupSkill, LookupTarget, &world, &skill, &dec) && skill == 41,
			"step 1 emitted");
		Check(combo.OnSkillCastConfirmed(41, 2900), "step 1 confirmed");

		Check(combo.EvaluateNextSkill(true, CombatMode::PvE, 55, 3000, hero, LookupSkill, LookupTarget, &world, &skill, &dec) && skill == 43,
			"step 2 emitted");
		Check(combo.OnSkillCastConfirmed(43, 3200), "step 2 confirmed");
		Check(combo.GetCompletedComboCount() == 1 && combo.GetState() == ComboStepState::Completed, "combo completed once");

		// Does NOT loop automatically when repeat_while_held is false
		Check(!combo.EvaluateNextSkill(true, CombatMode::PvE, 55, 3300, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"completed combo waits for release");

		// Release resets to idle so next press starts fresh
		Check(!combo.EvaluateNextSkill(false, CombatMode::PvE, 55, 3400, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"release resets");
		Check(combo.GetState() == ComboStepState::Idle && combo.GetCurrentStepIndex() == 0, "state idle after release");
	}

	void TestTimeoutTargetSwitchModeGateAndBlockedSkill()
	{
		ComboAssistant combo(MakeDkCombo(true));
		MockWorld world = MakeWorld();
		HeroCombatSnapshot hero = MakeHero();
		int32_t skill = -1;
		SkillCastDecision dec;

		// Emit step 0
		Check(combo.EvaluateNextSkill(true, CombatMode::PvE, 55, 1000, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"emit step 0");
		// Timeout (>2000ms) resets to step 0 and re-emits skill 19
		Check(combo.EvaluateNextSkill(true, CombatMode::PvE, 55, 3500, hero, LookupSkill, LookupTarget, &world, &skill, &dec) && skill == 19,
			"timeout resets and re-emits step 0");

		// Confirm step 0, then change target -> resets to step 0
		Check(combo.OnSkillCastConfirmed(19, 3600), "confirm step 0");
		world.target.index = 77;
		Check(combo.EvaluateNextSkill(true, CombatMode::PvE, 77, 3700, hero, LookupSkill, LookupTarget, &world, &skill, &dec) && skill == 19,
			"target change resets combo to step 0");

		// SkillController block prevents emit
		world.skills[0].mana_cost = 9999;
		Check(combo.OnSkillCastConfirmed(19, 3800), "confirm step 0");
		combo.OnMapChanged();
		Check(!combo.EvaluateNextSkill(true, CombatMode::PvE, 77, 3900, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"NoMana blocks emit");
		Check(dec.status == SkillCastStatus::NoMana, "reported NoMana");
		world.skills[0].mana_cost = 10;

		// Mode gating
		ComboSequenceConfig pve_only = MakeDkCombo(true);
		pve_only.enabled_in_pvp = false;
		combo.Configure(pve_only);
		world.target.kind = EntityKind::Player;
		Check(!combo.EvaluateNextSkill(true, CombatMode::PvP, 77, 4000, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"disabled in PvP mode");

		// Hero death resets
		world.target.kind = EntityKind::Monster;
		hero.live = false;
		Check(!combo.EvaluateNextSkill(true, CombatMode::PvE, 77, 4100, hero, LookupSkill, LookupTarget, &world, &skill, &dec),
			"dead hero blocked");
		Check(dec.status == SkillCastStatus::HeroDead, "reported HeroDead");
		Check(combo.GetState() == ComboStepState::Idle, "state idle after hero death");
	}
} // namespace

int main()
{
	TestStateConfirmedProgressionAndNoAutoLoop();
	TestTimeoutTargetSwitchModeGateAndBlockedSkill();

	if (g_failures == 0)
	{
		std::printf("ComboAssistantTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("ComboAssistantTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

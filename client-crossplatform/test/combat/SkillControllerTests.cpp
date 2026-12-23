#include "Platform/Combat/SkillController.h"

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
	using platform::combat::SkillCastDecision;
	using platform::combat::SkillCastStatus;
	using platform::combat::SkillController;
	using platform::combat::SkillSpecSnapshot;

	HeroCombatSnapshot ReadyHero()
	{
		HeroCombatSnapshot h;
		h.index = 0;
		h.world_x = 10000.0f;
		h.world_y = 10000.0f;
		h.live = true;
		h.mana = 500;
		h.stamina = 200;
		h.strength = 300;
		h.dexterity = 300;
		h.vitality = 200;
		h.energy = 400;
		h.charisma = 50;
		h.level = 200;
		return h;
	}

	SkillSpecSnapshot ReadySkill()
	{
		SkillSpecSnapshot s;
		s.skill_id = 41;
		s.base_range_tiles = 3.0f;
		s.mana_cost = 20;
		s.stamina_cost = 10;
		s.delay_remaining_ms = 0;
		s.is_hostile = true;
		s.requires_target = true;
		s.allow_in_safe_zone = false;
		s.req_level = 80;
		s.condition_ok = true;
		return s;
	}

	CombatEntitySnapshot ReadyMonster(float dist_tiles = 2.0f)
	{
		CombatEntitySnapshot m;
		m.index = 10;
		m.kind = EntityKind::Monster;
		m.world_x = 10000.0f + dist_tiles * 100.0f;
		m.world_y = 10000.0f;
		m.live = true;
		m.visible = true;
		m.hp = 100;
		m.max_hp = 100;
		return m;
	}

	void TestReadyAndDarkHorseRangeBonus()
	{
		const HeroCombatSnapshot hero = ReadyHero();
		const SkillSpecSnapshot skill = ReadySkill();
		const CombatEntitySnapshot near_mon = ReadyMonster(3.0f);
		const CombatEntitySnapshot far_mon = ReadyMonster(4.5f);

		const SkillCastDecision ok = SkillController::EvaluateCast(skill, hero, &near_mon, CombatMode::PvE);
		Check(ok.CanCast() && ok.status == SkillCastStatus::Ready, "ready skill passes");
		Check(Near(ok.effective_range_tiles, 3.0f), "base range 3 tiles");
		Check(Near(ok.target_distance_tiles, 3.0f), "target distance 3 tiles");

		const SkillCastDecision oor = SkillController::EvaluateCast(skill, hero, &far_mon, CombatMode::PvE);
		Check(!oor.CanCast() && oor.status == SkillCastStatus::OutOfRange, "4.5 tiles out of range without Dark Horse");

		HeroCombatSnapshot mounted_hero = hero;
		mounted_hero.has_dark_horse = true;
		const SkillCastDecision mounted_ok = SkillController::EvaluateCast(skill, mounted_hero, &far_mon, CombatMode::PvE);
		Check(mounted_ok.CanCast(), "4.5 tiles in range with Dark Horse (+2 bonus)");
		Check(Near(mounted_ok.effective_range_tiles, 5.0f), "effective range 5 tiles with Dark Horse");
	}

	void TestAllBlockingStatuses()
	{
		const HeroCombatSnapshot base_hero = ReadyHero();
		const SkillSpecSnapshot base_skill = ReadySkill();
		const CombatEntitySnapshot base_target = ReadyMonster(2.0f);

		{
			SkillSpecSnapshot s = base_skill;
			s.skill_id = -1;
			Check(SkillController::EvaluateCast(s, base_hero, &base_target, CombatMode::PvE).status == SkillCastStatus::InvalidSkill, "InvalidSkill");
		}
		{
			HeroCombatSnapshot h = base_hero;
			h.live = false;
			Check(SkillController::EvaluateCast(base_skill, h, &base_target, CombatMode::PvE).status == SkillCastStatus::HeroDead, "HeroDead");
		}
		{
			HeroCombatSnapshot h = base_hero;
			h.stunned = true;
			Check(SkillController::EvaluateCast(base_skill, h, &base_target, CombatMode::PvE).status == SkillCastStatus::Incapacitated, "Incapacitated (stunned)");
			h.stunned = false;
			h.sleeping = true;
			Check(SkillController::EvaluateCast(base_skill, h, &base_target, CombatMode::PvE).status == SkillCastStatus::Incapacitated, "Incapacitated (sleeping)");
		}
		{
			HeroCombatSnapshot h = base_hero;
			h.in_safe_zone = true;
			Check(SkillController::EvaluateCast(base_skill, h, &base_target, CombatMode::PvE).status == SkillCastStatus::SafeZoneBlocked, "SafeZoneBlocked");
			SkillSpecSnapshot s = base_skill;
			s.allow_in_safe_zone = true;
			s.requires_target = false;
			Check(SkillController::EvaluateCast(s, h, nullptr, CombatMode::PvE).CanCast(), "SafeZone allowed for self-buff");
		}
		{
			SkillSpecSnapshot s = base_skill;
			s.delay_remaining_ms = 250;
			Check(SkillController::EvaluateCast(s, base_hero, &base_target, CombatMode::PvE).status == SkillCastStatus::OnCooldown, "OnCooldown");
			Check(!SkillController::IsHardFailureStatus(SkillCastStatus::OnCooldown), "OnCooldown is not hard failure");
		}
		{
			HeroCombatSnapshot h = base_hero;
			h.mana = 5;
			Check(SkillController::EvaluateCast(base_skill, h, &base_target, CombatMode::PvE).status == SkillCastStatus::NoMana, "NoMana");
		}
		{
			HeroCombatSnapshot h = base_hero;
			h.stamina = 2;
			Check(SkillController::EvaluateCast(base_skill, h, &base_target, CombatMode::PvE).status == SkillCastStatus::NoStamina, "NoStamina");
		}
		{
			SkillSpecSnapshot s = base_skill;
			s.requires_weapon = true;
			HeroCombatSnapshot h = base_hero;
			h.weapon_compatible = false;
			Check(SkillController::EvaluateCast(s, h, &base_target, CombatMode::PvE).status == SkillCastStatus::MissingWeapon, "MissingWeapon");
		}
		{
			SkillSpecSnapshot s = base_skill;
			s.requires_ammo = true;
			HeroCombatSnapshot h = base_hero;
			h.has_required_ammo = false;
			Check(SkillController::EvaluateCast(s, h, &base_target, CombatMode::PvE).status == SkillCastStatus::MissingAmmo, "MissingAmmo");
		}
		{
			SkillSpecSnapshot s = base_skill;
			s.req_charisma = 200;
			s.check_charisma = false;
			Check(SkillController::EvaluateCast(s, base_hero, &base_target, CombatMode::PvE).CanCast(), "Charisma ignored for non-DL");
			s.check_charisma = true;
			Check(SkillController::EvaluateCast(s, base_hero, &base_target, CombatMode::PvE).status == SkillCastStatus::RequirementsNotMet, "Charisma enforced for DL");
		}
		{
			SkillSpecSnapshot s = base_skill;
			s.condition_ok = false;
			Check(SkillController::EvaluateCast(s, base_hero, &base_target, CombatMode::PvE).status == SkillCastStatus::ConditionBlocked, "ConditionBlocked");
		}
		{
			Check(SkillController::EvaluateCast(base_skill, base_hero, nullptr, CombatMode::PvE).status == SkillCastStatus::InvalidTarget, "InvalidTarget on null");
			CombatEntitySnapshot player = base_target;
			player.kind = EntityKind::Player;
			Check(SkillController::EvaluateCast(base_skill, base_hero, &player, CombatMode::PvE).status == SkillCastStatus::InvalidTarget, "InvalidTarget on PvE player");
			Check(SkillController::EvaluateCast(base_skill, base_hero, &player, CombatMode::PvP).CanCast(), "Ready on PvP player");
		}

		Check(!SkillController::IsHardFailureStatus(SkillCastStatus::Ready), "Ready is not hard failure");
		Check(SkillController::IsHardFailureStatus(SkillCastStatus::NoMana), "NoMana is hard failure");
		Check(SkillController::IsHardFailureStatus(SkillCastStatus::OutOfRange), "OutOfRange is hard failure");
		Check(SkillController::IsHardFailureStatus(SkillCastStatus::InvalidTarget), "InvalidTarget is hard failure");
	}
} // namespace

int main()
{
	TestReadyAndDarkHorseRangeBonus();
	TestAllBlockingStatuses();

	if (g_failures == 0)
	{
		std::printf("SkillControllerTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("SkillControllerTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

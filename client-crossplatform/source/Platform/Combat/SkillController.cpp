#include "Platform/Combat/SkillController.h"
#include "Platform/Combat/TargetManager.h"

namespace platform
{
namespace combat
{
	namespace
	{
		constexpr float kDarkHorseRangeBonusTiles = 2.0f;
	} // namespace

	float SkillController::ComputeEffectiveRangeTiles(
		const SkillSpecSnapshot& spec,
		const HeroCombatSnapshot& hero)
	{
		if (spec.base_range_tiles <= 0.0f)
		{
			return 0.0f;
		}
		float range = spec.base_range_tiles;
		if (hero.has_dark_horse)
		{
			range += kDarkHorseRangeBonusTiles;
		}
		return range;
	}

	SkillCastDecision SkillController::EvaluateCast(
		const SkillSpecSnapshot& spec,
		const HeroCombatSnapshot& hero,
		const CombatEntitySnapshot* target,
		CombatMode mode)
	{
		SkillCastDecision decision;
		decision.effective_range_tiles = ComputeEffectiveRangeTiles(spec, hero);

		if (spec.skill_id < 0)
		{
			decision.status = SkillCastStatus::InvalidSkill;
			return decision;
		}
		if (!hero.live)
		{
			decision.status = SkillCastStatus::HeroDead;
			return decision;
		}
		if (hero.stunned || hero.sleeping)
		{
			decision.status = SkillCastStatus::Incapacitated;
			return decision;
		}
		if (hero.in_safe_zone && !spec.allow_in_safe_zone)
		{
			decision.status = SkillCastStatus::SafeZoneBlocked;
			return decision;
		}
		if (spec.delay_remaining_ms > 0)
		{
			decision.status = SkillCastStatus::OnCooldown;
			return decision;
		}
		if (spec.mana_cost > 0 && hero.mana < spec.mana_cost)
		{
			decision.status = SkillCastStatus::NoMana;
			return decision;
		}
		if (spec.stamina_cost > 0 && hero.stamina < spec.stamina_cost)
		{
			decision.status = SkillCastStatus::NoStamina;
			return decision;
		}
		if (spec.requires_weapon && !hero.weapon_compatible)
		{
			decision.status = SkillCastStatus::MissingWeapon;
			return decision;
		}
		if (spec.requires_ammo && !hero.has_required_ammo)
		{
			decision.status = SkillCastStatus::MissingAmmo;
			return decision;
		}
		if (hero.level < spec.req_level
			|| hero.strength < spec.req_strength
			|| hero.dexterity < spec.req_dexterity
			|| hero.vitality < spec.req_vitality
			|| hero.energy < spec.req_energy
			|| (spec.check_charisma && hero.charisma < spec.req_charisma))
		{
			decision.status = SkillCastStatus::RequirementsNotMet;
			return decision;
		}
		if (!spec.condition_ok)
		{
			decision.status = SkillCastStatus::ConditionBlocked;
			return decision;
		}

		if (spec.requires_target)
		{
			if (target == nullptr
				|| !TargetManager::IsEntitySelectable(
					*target, hero.index, mode, spec.is_hostile, spec.allow_in_safe_zone))
			{
				decision.status = SkillCastStatus::InvalidTarget;
				return decision;
			}

			decision.target_distance_tiles = TargetManager::DistanceTiles(
				hero.world_x, hero.world_y, target->world_x, target->world_y);
			if (decision.effective_range_tiles > 0.0f
				&& decision.target_distance_tiles > decision.effective_range_tiles)
			{
				decision.status = SkillCastStatus::OutOfRange;
				return decision;
			}
		}

		decision.status = SkillCastStatus::Ready;
		return decision;
	}

	bool SkillController::IsHardFailureStatus(SkillCastStatus status)
	{
		return status != SkillCastStatus::Ready
			&& status != SkillCastStatus::OnCooldown;
	}
} // namespace combat
} // namespace platform

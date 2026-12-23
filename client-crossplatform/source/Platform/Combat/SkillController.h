#pragma once

#include "Platform/Combat/CombatTypes.h"

namespace platform
{
namespace combat
{
	class SkillController
	{
	public:
		static float ComputeEffectiveRangeTiles(
			const SkillSpecSnapshot& spec,
			const HeroCombatSnapshot& hero);

		static SkillCastDecision EvaluateCast(
			const SkillSpecSnapshot& spec,
			const HeroCombatSnapshot& hero,
			const CombatEntitySnapshot* target,
			CombatMode mode);

		static bool IsHardFailureStatus(SkillCastStatus status);
	};
} // namespace combat
} // namespace platform

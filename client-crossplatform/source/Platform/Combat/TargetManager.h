#pragma once

#include "Platform/Combat/CombatTypes.h"

#include <cstddef>
#include <cstdint>

namespace platform
{
namespace combat
{
	class TargetManager
	{
	public:
		static float DistanceTiles(float ax, float ay, float bx, float by);

		static bool IsEntitySelectable(
			const CombatEntitySnapshot& entity,
			int32_t hero_index,
			CombatMode mode,
			bool hostile_skill,
			bool allow_safe_zone);

		void Clear();
		void OnMapChanged();
		void OnHeroDied();

		void SetAutoSelectEnabled(bool enabled);
		bool IsAutoSelectEnabled() const;

		void SetManualTarget(int32_t target_index, bool lock = false);
		bool LockCurrentTarget();
		void UnlockTarget();

		bool IsTargetLocked() const;
		bool IsManualSelection() const;
		int32_t GetCurrentTargetIndex() const;

		bool ValidateCurrentTarget(
			const CombatEntitySnapshot* entities,
			size_t count,
			int32_t hero_index,
			CombatMode mode,
			bool hostile_skill = true,
			bool allow_safe_zone = false);

		int32_t CycleNextTarget(
			const CombatEntitySnapshot* entities,
			size_t count,
			const HeroCombatSnapshot& hero,
			CombatMode mode,
			float max_range_tiles,
			bool hostile_skill = true,
			bool allow_safe_zone = false);

		int32_t SelectSmartTarget(
			const CombatEntitySnapshot* entities,
			size_t count,
			const HeroCombatSnapshot& hero,
			CombatMode mode,
			float skill_range_tiles,
			float scan_range_tiles,
			bool hostile_skill = true,
			bool allow_safe_zone = false);

	private:
		int32_t current_target_index_ = -1;
		bool locked_ = false;
		bool manual_ = false;
		bool auto_select_enabled_ = true;
	};
} // namespace combat
} // namespace platform

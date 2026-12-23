#include "Platform/Combat/TargetManager.h"

#include <cmath>

namespace platform
{
namespace combat
{
	namespace
	{
		bool IsPvpMode(CombatMode mode)
		{
			return mode == CombatMode::PvP
				|| mode == CombatMode::Arena
				|| mode == CombatMode::GuildWar
				|| mode == CombatMode::CastleSiege;
		}

		bool IsKeyLess(float d_a, int32_t i_a, float d_b, int32_t i_b)
		{
			if (std::fabs(d_a - d_b) > 1e-4f)
			{
				return d_a < d_b;
			}
			return i_a < i_b;
		}

		bool IsBetterSmartCandidate(
			bool cand_boss_pref,
			bool cand_in_skill_range,
			float cand_dist,
			int32_t cand_idx,
			bool best_boss_pref,
			bool best_in_skill_range,
			float best_dist,
			int32_t best_idx)
		{
			if (cand_boss_pref != best_boss_pref)
			{
				return cand_boss_pref;
			}
			if (cand_in_skill_range != best_in_skill_range)
			{
				return cand_in_skill_range;
			}
			return IsKeyLess(cand_dist, cand_idx, best_dist, best_idx);
		}
	} // namespace

	float TargetManager::DistanceTiles(float ax, float ay, float bx, float by)
	{
		const float dx = (bx - ax) / kTerrainScale;
		const float dy = (by - ay) / kTerrainScale;
		return std::sqrt(dx * dx + dy * dy);
	}

	bool TargetManager::IsEntitySelectable(
		const CombatEntitySnapshot& entity,
		int32_t hero_index,
		CombatMode mode,
		bool hostile_skill,
		bool allow_safe_zone)
	{
		if (entity.index < 0 || entity.index == hero_index)
		{
			return false;
		}
		if (!entity.live || !entity.visible)
		{
			return false;
		}
		if (entity.kind == EntityKind::Unknown || entity.kind == EntityKind::Npc)
		{
			return false;
		}
		if (!allow_safe_zone && entity.in_safe_zone)
		{
			return false;
		}

		if (hostile_skill)
		{
			if (entity.kind == EntityKind::Monster)
			{
				return true;
			}
			if (entity.kind == EntityKind::Player)
			{
				if (!IsPvpMode(mode))
				{
					return false;
				}
				return !entity.is_party_member && !entity.is_guild_ally;
			}
			return false;
		}

		return entity.kind == EntityKind::Player;
	}

	void TargetManager::Clear()
	{
		current_target_index_ = -1;
		locked_ = false;
		manual_ = false;
	}

	void TargetManager::OnMapChanged()
	{
		Clear();
	}

	void TargetManager::OnHeroDied()
	{
		Clear();
	}

	void TargetManager::SetAutoSelectEnabled(bool enabled)
	{
		auto_select_enabled_ = enabled;
	}

	bool TargetManager::IsAutoSelectEnabled() const
	{
		return auto_select_enabled_;
	}

	void TargetManager::SetManualTarget(int32_t target_index, bool lock)
	{
		if (target_index < 0)
		{
			Clear();
			return;
		}
		current_target_index_ = target_index;
		manual_ = true;
		locked_ = lock;
	}

	bool TargetManager::LockCurrentTarget()
	{
		if (current_target_index_ < 0)
		{
			return false;
		}
		locked_ = true;
		return true;
	}

	void TargetManager::UnlockTarget()
	{
		locked_ = false;
	}

	bool TargetManager::IsTargetLocked() const
	{
		return locked_;
	}

	bool TargetManager::IsManualSelection() const
	{
		return manual_;
	}

	int32_t TargetManager::GetCurrentTargetIndex() const
	{
		return current_target_index_;
	}

	bool TargetManager::ValidateCurrentTarget(
		const CombatEntitySnapshot* entities,
		size_t count,
		int32_t hero_index,
		CombatMode mode,
		bool hostile_skill,
		bool allow_safe_zone)
	{
		if (current_target_index_ < 0)
		{
			return false;
		}
		if (entities == nullptr || count == 0)
		{
			Clear();
			return false;
		}

		for (size_t i = 0; i < count; ++i)
		{
			if (entities[i].index == current_target_index_)
			{
				if (IsEntitySelectable(entities[i], hero_index, mode, hostile_skill, allow_safe_zone))
				{
					return true;
				}
				Clear();
				return false;
			}
		}

		Clear();
		return false;
	}

	int32_t TargetManager::CycleNextTarget(
		const CombatEntitySnapshot* entities,
		size_t count,
		const HeroCombatSnapshot& hero,
		CombatMode mode,
		float max_range_tiles,
		bool hostile_skill,
		bool allow_safe_zone)
	{
		if (!hero.live || entities == nullptr || count == 0)
		{
			Clear();
			return -1;
		}

		bool has_current = false;
		float cur_dist = 0.0f;
		int32_t cur_idx = current_target_index_;

		if (cur_idx >= 0)
		{
			for (size_t i = 0; i < count; ++i)
			{
				const CombatEntitySnapshot& e = entities[i];
				if (e.index == cur_idx
					&& IsEntitySelectable(e, hero.index, mode, hostile_skill, allow_safe_zone))
				{
					const float dist = DistanceTiles(hero.world_x, hero.world_y, e.world_x, e.world_y);
					if (max_range_tiles <= 0.0f || dist <= max_range_tiles)
					{
						has_current = true;
						cur_dist = dist;
					}
					break;
				}
			}
		}

		bool found_min = false;
		float min_dist = 0.0f;
		int32_t min_idx = -1;

		bool found_next = false;
		float next_dist = 0.0f;
		int32_t next_idx = -1;

		for (size_t i = 0; i < count; ++i)
		{
			const CombatEntitySnapshot& e = entities[i];
			if (!IsEntitySelectable(e, hero.index, mode, hostile_skill, allow_safe_zone))
			{
				continue;
			}
			const float dist = DistanceTiles(hero.world_x, hero.world_y, e.world_x, e.world_y);
			if (max_range_tiles > 0.0f && dist > max_range_tiles)
			{
				continue;
			}

			if (!found_min || IsKeyLess(dist, e.index, min_dist, min_idx))
			{
				found_min = true;
				min_dist = dist;
				min_idx = e.index;
			}

			if (has_current && IsKeyLess(cur_dist, cur_idx, dist, e.index))
			{
				if (!found_next || IsKeyLess(dist, e.index, next_dist, next_idx))
				{
					found_next = true;
					next_dist = dist;
					next_idx = e.index;
				}
			}
		}

		const int32_t picked = found_next ? next_idx : (found_min ? min_idx : -1);
		if (picked < 0)
		{
			Clear();
			return -1;
		}

		current_target_index_ = picked;
		manual_ = true;
		locked_ = false;
		return picked;
	}

	int32_t TargetManager::SelectSmartTarget(
		const CombatEntitySnapshot* entities,
		size_t count,
		const HeroCombatSnapshot& hero,
		CombatMode mode,
		float skill_range_tiles,
		float scan_range_tiles,
		bool hostile_skill,
		bool allow_safe_zone)
	{
		if (!hero.live)
		{
			Clear();
			return -1;
		}

		const bool current_valid = ValidateCurrentTarget(
			entities, count, hero.index, mode, hostile_skill, allow_safe_zone);
		if (current_valid && (manual_ || locked_))
		{
			return current_target_index_;
		}

		if (!auto_select_enabled_)
		{
			return current_target_index_;
		}

		if (entities == nullptr || count == 0)
		{
			Clear();
			return -1;
		}

		const bool prioritize_boss = (mode == CombatMode::BossHunt && hostile_skill);

		bool found = false;
		bool best_boss_pref = false;
		bool best_in_range = false;
		float best_dist = 0.0f;
		int32_t best_idx = -1;

		for (size_t i = 0; i < count; ++i)
		{
			const CombatEntitySnapshot& e = entities[i];
			if (!IsEntitySelectable(e, hero.index, mode, hostile_skill, allow_safe_zone))
			{
				continue;
			}

			const float dist = DistanceTiles(hero.world_x, hero.world_y, e.world_x, e.world_y);
			if (scan_range_tiles > 0.0f && dist > scan_range_tiles)
			{
				continue;
			}

			const bool cand_boss_pref = prioritize_boss && e.is_boss;
			const bool cand_in_range = (skill_range_tiles <= 0.0f) || (dist <= skill_range_tiles);

			if (!found
				|| IsBetterSmartCandidate(
					cand_boss_pref,
					cand_in_range,
					dist,
					e.index,
					best_boss_pref,
					best_in_range,
					best_dist,
					best_idx))
			{
				found = true;
				best_boss_pref = cand_boss_pref;
				best_in_range = cand_in_range;
				best_dist = dist;
				best_idx = e.index;
			}
		}

		if (!found)
		{
			Clear();
			return -1;
		}

		current_target_index_ = best_idx;
		manual_ = false;
		locked_ = false;
		return best_idx;
	}
} // namespace combat
} // namespace platform

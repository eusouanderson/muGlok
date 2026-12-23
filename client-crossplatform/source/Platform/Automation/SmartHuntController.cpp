#include "Platform/Automation/SmartHuntController.h"
#include "Platform/Combat/SkillController.h"
#include "Platform/Combat/TargetManager.h"

#include <cmath>

namespace platform
{
namespace automation
{
	namespace
	{
		float ClampFloat(float v, float lo, float hi)
		{
			if (v < lo) return lo;
			if (v > hi) return hi;
			return v;
		}

		int32_t WorldToTile(float world_coord)
		{
			return static_cast<int32_t>(std::floor(world_coord / platform::combat::kTerrainScale));
		}

		bool IsFallbackEligibleStatus(platform::combat::SkillCastStatus status)
		{
			return status == platform::combat::SkillCastStatus::NoMana
				|| status == platform::combat::SkillCastStatus::NoStamina
				|| status == platform::combat::SkillCastStatus::OnCooldown;
		}
	} // namespace

	SmartHuntController::SmartHuntController(const SmartHuntConfig& config)
	{
		Configure(config);
	}

	void SmartHuntController::Configure(const SmartHuntConfig& config)
	{
		config_ = config;
		config_.hunt_radius_tiles = ClampFloat(config_.hunt_radius_tiles, 2.0f, 30.0f);
		if (config_.leash_margin_tiles < 0.0f)
		{
			config_.leash_margin_tiles = 0.0f;
		}
		if (config_.tick_interval_ms < 150)
		{
			config_.tick_interval_ms = 150;
		}
		if (config_.move_timeout_ms < 500)
		{
			config_.move_timeout_ms = 500;
		}
		if (config_.target_blacklist_ms < 0)
		{
			config_.target_blacklist_ms = 0;
		}
	}

	const SmartHuntConfig& SmartHuntController::GetConfig() const
	{
		return config_;
	}

	void SmartHuntController::ClearChaseState()
	{
		current_target_index_ = -1;
		chasing_target_index_ = -1;
		chase_started_ms_ = 0;
		has_chase_start_ = false;
	}

	void SmartHuntController::Start(float anchor_world_x, float anchor_world_y, int64_t now_ms)
	{
		config_.anchor_world_x = anchor_world_x;
		config_.anchor_world_y = anchor_world_y;
		stop_reason_ = SmartHuntStopReason::None;
		state_ = SmartHuntState::SearchingTarget;
		ClearChaseState();
		loot_pending_ = false;
		survival_pending_ = false;
		return_to_town_pending_ = false;
		return_reason_ = SmartHuntStopReason::ReturningToTownRequested;
		blacklist_ = {};
		last_tick_ms_ = now_ms;
		has_ticked_ = false;
	}

	void SmartHuntController::Stop(SmartHuntStopReason reason)
	{
		stop_reason_ = reason;
		state_ = (reason == SmartHuntStopReason::UserStopped)
			? SmartHuntState::Idle
			: SmartHuntState::PausedInterrupted;
		ClearChaseState();
		loot_pending_ = false;
		survival_pending_ = false;
		return_to_town_pending_ = false;
	}

	void SmartHuntController::OnManualInput()
	{
		if (config_.pause_on_manual_input && IsActive())
		{
			Stop(SmartHuntStopReason::ManualInput);
		}
	}

	void SmartHuntController::OnHeroDied()
	{
		if (IsActive())
		{
			Stop(SmartHuntStopReason::HeroDied);
		}
	}

	void SmartHuntController::OnMapChanged()
	{
		blacklist_ = {};
		if (IsActive())
		{
			Stop(SmartHuntStopReason::MapChanged);
		}
	}

	void SmartHuntController::NotifyTargetKilled(int32_t target_index)
	{
		if (target_index < 0)
		{
			return;
		}
		if (IsActive())
		{
			++stats_.kills;
		}
		if (current_target_index_ == target_index)
		{
			ClearChaseState();
			if (state_ == SmartHuntState::Attacking || state_ == SmartHuntState::MovingToTarget)
			{
				state_ = SmartHuntState::SearchingTarget;
			}
		}
	}

	void SmartHuntController::NotifyLootPending(bool has_loot)
	{
		loot_pending_ = has_loot;
	}

	void SmartHuntController::NotifySurvivalNeeded(bool needs_survival)
	{
		survival_pending_ = needs_survival;
	}

	void SmartHuntController::NotifyReturnToTownRequested(SmartHuntStopReason reason)
	{
		return_to_town_pending_ = true;
		return_reason_ = reason;
	}

	void SmartHuntController::RecordItemLooted()
	{
		++stats_.items_looted;
	}

	void SmartHuntController::RecordZenLooted(uint64_t amount)
	{
		stats_.zen_looted += amount;
	}

	void SmartHuntController::RecordPotionUsed()
	{
		++stats_.potions_used;
	}

	void SmartHuntController::RecordBuffCast()
	{
		++stats_.buffs_cast;
	}

	void SmartHuntController::PurgeExpiredBlacklist(int64_t now_ms)
	{
		for (size_t i = 0; i < kMaxBlacklistedTargets; ++i)
		{
			if (blacklist_[i].active && now_ms >= blacklist_[i].expires_at_ms)
			{
				blacklist_[i] = BlacklistEntry{};
			}
		}
	}

	void SmartHuntController::BlacklistTarget(int32_t target_index, int64_t now_ms)
	{
		if (target_index < 0 || config_.target_blacklist_ms <= 0)
		{
			return;
		}
		PurgeExpiredBlacklist(now_ms);
		size_t replace_slot = 0;
		int64_t oldest_expiry = blacklist_[0].expires_at_ms;
		for (size_t i = 0; i < kMaxBlacklistedTargets; ++i)
		{
			if (blacklist_[i].active && blacklist_[i].target_index == target_index)
			{
				blacklist_[i].expires_at_ms = now_ms + config_.target_blacklist_ms;
				return;
			}
			if (!blacklist_[i].active)
			{
				blacklist_[i].target_index = target_index;
				blacklist_[i].expires_at_ms = now_ms + config_.target_blacklist_ms;
				blacklist_[i].active = true;
				return;
			}
			if (blacklist_[i].expires_at_ms < oldest_expiry)
			{
				oldest_expiry = blacklist_[i].expires_at_ms;
				replace_slot = i;
			}
		}
		blacklist_[replace_slot].target_index = target_index;
		blacklist_[replace_slot].expires_at_ms = now_ms + config_.target_blacklist_ms;
		blacklist_[replace_slot].active = true;
	}

	bool SmartHuntController::IsTargetBlacklisted(int32_t target_index, int64_t now_ms) const
	{
		if (target_index < 0)
		{
			return false;
		}
		for (size_t i = 0; i < kMaxBlacklistedTargets; ++i)
		{
			if (blacklist_[i].active
				&& blacklist_[i].target_index == target_index
				&& now_ms < blacklist_[i].expires_at_ms)
			{
				return true;
			}
		}
		return false;
	}

	const platform::combat::CombatEntitySnapshot* SmartHuntController::FindEntityByIndex(
		const platform::combat::CombatEntitySnapshot* entities,
		size_t entity_count,
		int32_t target_index) const
	{
		if (entities == nullptr || target_index < 0)
		{
			return nullptr;
		}
		for (size_t i = 0; i < entity_count; ++i)
		{
			if (entities[i].index == target_index)
			{
				return &entities[i];
			}
		}
		return nullptr;
	}

	bool SmartHuntController::IsValidPveTargetInRadius(
		const platform::combat::CombatEntitySnapshot& entity,
		int32_t hero_index,
		int64_t now_ms) const
	{
		// Strictly PvE: ONLY Monster entities, never Player or Npc
		if (entity.kind != platform::combat::EntityKind::Monster)
		{
			return false;
		}
		if (!platform::combat::TargetManager::IsEntitySelectable(
				entity, hero_index, platform::combat::CombatMode::PvE, true, false))
		{
			return false;
		}
		if (IsTargetBlacklisted(entity.index, now_ms))
		{
			return false;
		}
		const float dist_to_anchor = platform::combat::TargetManager::DistanceTiles(
			config_.anchor_world_x, config_.anchor_world_y, entity.world_x, entity.world_y);
		return dist_to_anchor <= config_.hunt_radius_tiles;
	}

	int32_t SmartHuntController::SelectBestPveTargetInRadius(
		const platform::combat::HeroCombatSnapshot& hero,
		const platform::combat::CombatEntitySnapshot* entities,
		size_t entity_count,
		int64_t now_ms) const
	{
		if (entities == nullptr || entity_count == 0)
		{
			return -1;
		}
		bool found = false;
		float best_dist = 0.0f;
		int32_t best_idx = -1;
		for (size_t i = 0; i < entity_count; ++i)
		{
			if (!IsValidPveTargetInRadius(entities[i], hero.index, now_ms))
			{
				continue;
			}
			const float dist = platform::combat::TargetManager::DistanceTiles(
				hero.world_x, hero.world_y, entities[i].world_x, entities[i].world_y);
			if (!found
				|| (std::fabs(dist - best_dist) > 1e-4f && dist < best_dist)
				|| (std::fabs(dist - best_dist) <= 1e-4f && entities[i].index < best_idx))
			{
				found = true;
				best_dist = dist;
				best_idx = entities[i].index;
			}
		}
		return found ? best_idx : -1;
	}

	platform::combat::SkillCastDecision SmartHuntController::EvaluateSkillChoice(
		const platform::combat::HeroCombatSnapshot& hero,
		const platform::combat::CombatEntitySnapshot& target,
		platform::combat::SkillSpecLookup spec_lookup,
		void* ctx,
		int32_t* out_skill_id) const
	{
		platform::combat::SkillCastDecision decision;
		if (out_skill_id != nullptr)
		{
			*out_skill_id = -1;
		}

		// Primary skill check
		if (config_.primary_skill_id >= 0 && spec_lookup != nullptr)
		{
			platform::combat::SkillSpecSnapshot primary_spec;
			if (spec_lookup(ctx, config_.primary_skill_id, &primary_spec))
			{
				decision = platform::combat::SkillController::EvaluateCast(
					primary_spec, hero, &target, platform::combat::CombatMode::PvE);
				if (decision.CanCast())
				{
					if (out_skill_id != nullptr)
					{
						*out_skill_id = config_.primary_skill_id;
					}
					return decision;
				}
				if (!IsFallbackEligibleStatus(decision.status))
				{
					return decision;
				}
			}
		}

		// Fallback skill check (e.g. basic attack or low-mana skill)
		if (config_.fallback_skill_id >= 0 && spec_lookup != nullptr)
		{
			platform::combat::SkillSpecSnapshot fallback_spec;
			if (spec_lookup(ctx, config_.fallback_skill_id, &fallback_spec))
			{
				const platform::combat::SkillCastDecision fb =
					platform::combat::SkillController::EvaluateCast(
						fallback_spec, hero, &target, platform::combat::CombatMode::PvE);
				if (out_skill_id != nullptr)
				{
					*out_skill_id = config_.fallback_skill_id;
				}
				return fb;
			}
		}

		// Basic melee attack fallback if no skills configured
		if (config_.primary_skill_id < 0 && config_.fallback_skill_id < 0)
		{
			const float dist = platform::combat::TargetManager::DistanceTiles(
				hero.world_x, hero.world_y, target.world_x, target.world_y);
			decision.effective_range_tiles = 2.0f;
			decision.target_distance_tiles = dist;
			decision.status = (dist <= 2.0f)
				? platform::combat::SkillCastStatus::Ready
				: platform::combat::SkillCastStatus::OutOfRange;
		}
		return decision;
	}

	SmartHuntCommand SmartHuntController::Tick(
		int64_t now_ms,
		const platform::combat::HeroCombatSnapshot& hero,
		const platform::combat::CombatEntitySnapshot* entities,
		size_t entity_count,
		platform::combat::SkillSpecLookup spec_lookup,
		void* ctx)
	{
		SmartHuntCommand cmd;
		cmd.state = state_;
		cmd.stop_reason = stop_reason_;

		if (!IsActive())
		{
			return cmd;
		}

		// Immediate safety interruptions (bypass tick throttle)
		if (!hero.live)
		{
			OnHeroDied();
			cmd.state = state_;
			cmd.stop_reason = stop_reason_;
			return cmd;
		}
		if (config_.pause_on_safe_zone && hero.in_safe_zone)
		{
			Stop(SmartHuntStopReason::EnteredSafeZone);
			cmd.state = state_;
			cmd.stop_reason = stop_reason_;
			return cmd;
		}

		if (has_ticked_
			&& now_ms >= last_tick_ms_
			&& (now_ms - last_tick_ms_) < config_.tick_interval_ms)
		{
			return cmd;
		}

		if (has_ticked_ && now_ms > last_tick_ms_)
		{
			stats_.active_time_ms += (now_ms - last_tick_ms_);
		}
		last_tick_ms_ = now_ms;
		has_ticked_ = true;

		PurgeExpiredBlacklist(now_ms);

		// 1. Return to town
		if (return_to_town_pending_)
		{
			state_ = SmartHuntState::ReturningToTown;
			stop_reason_ = return_reason_;
			cmd.action = SmartHuntActionType::ReturnToTown;
			cmd.state = state_;
			cmd.stop_reason = stop_reason_;
			return cmd;
		}

		// 2. Survival recovery
		if (survival_pending_)
		{
			state_ = SmartHuntState::RecoveringSurvival;
			cmd.action = SmartHuntActionType::UsePotion;
			cmd.state = state_;
			return cmd;
		}

		// 3. Loot
		if (loot_pending_)
		{
			state_ = SmartHuntState::Looting;
			cmd.action = SmartHuntActionType::PickupLoot;
			cmd.state = state_;
			return cmd;
		}

		// 4. Leash back to anchor
		const float hero_anchor_dist = platform::combat::TargetManager::DistanceTiles(
			hero.world_x, hero.world_y, config_.anchor_world_x, config_.anchor_world_y);
		if (hero_anchor_dist > (config_.hunt_radius_tiles + config_.leash_margin_tiles))
		{
			ClearChaseState();
			state_ = SmartHuntState::ReturningToAnchor;
			cmd.action = SmartHuntActionType::MoveToTile;
			cmd.move_tile_x = WorldToTile(config_.anchor_world_x);
			cmd.move_tile_y = WorldToTile(config_.anchor_world_y);
			cmd.state = state_;
			return cmd;
		}

		// 5. Validate current target or pick nearest PvE monster in radius
		const platform::combat::CombatEntitySnapshot* target = nullptr;
		if (current_target_index_ >= 0)
		{
			const platform::combat::CombatEntitySnapshot* candidate =
				FindEntityByIndex(entities, entity_count, current_target_index_);
			if (candidate != nullptr && IsValidPveTargetInRadius(*candidate, hero.index, now_ms))
			{
				target = candidate;
			}
			else
			{
				ClearChaseState();
			}
		}

		if (target == nullptr)
		{
			const int32_t picked = SelectBestPveTargetInRadius(hero, entities, entity_count, now_ms);
			if (picked >= 0)
			{
				current_target_index_ = picked;
				target = FindEntityByIndex(entities, entity_count, picked);
			}
		}

		if (target == nullptr)
		{
			if (hero_anchor_dist > 1.5f)
			{
				state_ = SmartHuntState::ReturningToAnchor;
				cmd.action = SmartHuntActionType::MoveToTile;
				cmd.move_tile_x = WorldToTile(config_.anchor_world_x);
				cmd.move_tile_y = WorldToTile(config_.anchor_world_y);
			}
			else
			{
				state_ = SmartHuntState::SearchingTarget;
				cmd.action = SmartHuntActionType::None;
			}
			cmd.state = state_;
			return cmd;
		}

		int32_t chosen_skill_id = -1;
		const platform::combat::SkillCastDecision decision = EvaluateSkillChoice(
			hero, *target, spec_lookup, ctx, &chosen_skill_id);

		if (decision.CanCast())
		{
			chasing_target_index_ = -1;
			has_chase_start_ = false;
			state_ = SmartHuntState::Attacking;
			cmd.action = (chosen_skill_id >= 0)
				? SmartHuntActionType::CastSkill
				: SmartHuntActionType::BasicAttack;
			cmd.target_index = target->index;
			cmd.skill_id = chosen_skill_id;
			cmd.state = state_;
			return cmd;
		}

		if (decision.status == platform::combat::SkillCastStatus::OutOfRange)
		{
			if (!has_chase_start_ || chasing_target_index_ != target->index)
			{
				chasing_target_index_ = target->index;
				chase_started_ms_ = now_ms;
				has_chase_start_ = true;
			}
			else if ((now_ms - chase_started_ms_) > config_.move_timeout_ms)
			{
				BlacklistTarget(target->index, now_ms);
				ClearChaseState();
				state_ = SmartHuntState::SearchingTarget;
				cmd.state = state_;
				return cmd;
			}

			state_ = SmartHuntState::MovingToTarget;
			cmd.action = SmartHuntActionType::MoveToTile;
			cmd.target_index = target->index;
			cmd.move_tile_x = WorldToTile(target->world_x);
			cmd.move_tile_y = WorldToTile(target->world_y);
			cmd.state = state_;
			return cmd;
		}

		if (decision.status == platform::combat::SkillCastStatus::OnCooldown)
		{
			state_ = SmartHuntState::Attacking;
			cmd.target_index = target->index;
			cmd.state = state_;
			return cmd;
		}

		// No usable skill (e.g. NoMana without fallback, InvalidSkill)
		stop_reason_ = SmartHuntStopReason::NoValidSkill;
		cmd.stop_reason = stop_reason_;
		state_ = SmartHuntState::SearchingTarget;
		cmd.state = state_;
		return cmd;
	}

	SmartHuntState SmartHuntController::GetState() const
	{
		return state_;
	}

	SmartHuntStopReason SmartHuntController::GetStopReason() const
	{
		return stop_reason_;
	}

	int32_t SmartHuntController::GetCurrentTargetIndex() const
	{
		return current_target_index_;
	}

	const SmartHuntStats& SmartHuntController::GetStats() const
	{
		return stats_;
	}

	bool SmartHuntController::IsActive() const
	{
		return state_ != SmartHuntState::Idle
			&& state_ != SmartHuntState::PausedInterrupted;
	}
} // namespace automation
} // namespace platform

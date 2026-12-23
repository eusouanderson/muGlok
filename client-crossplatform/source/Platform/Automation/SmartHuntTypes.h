#pragma once

#include <cstdint>

namespace platform
{
namespace automation
{
	enum class SmartHuntState : uint8_t
	{
		Idle = 0,
		SearchingTarget,
		MovingToTarget,
		Attacking,
		Looting,
		RecoveringSurvival,
		ReturningToAnchor,
		ReturningToTown,
		PausedInterrupted
	};

	enum class SmartHuntStopReason : uint8_t
	{
		None = 0,
		UserStopped,
		ManualInput,
		HeroDied,
		MapChanged,
		EnteredSafeZone,
		OutOfPotions,
		InventoryFull,
		ReturningToTownRequested,
		NoValidSkill
	};

	enum class SmartHuntActionType : uint8_t
	{
		None = 0,
		MoveToTile,
		CastSkill,
		BasicAttack,
		UsePotion,
		CastBuff,
		PickupLoot,
		ReturnToTown
	};

	struct SmartHuntConfig
	{
		float anchor_world_x = 0.0f;
		float anchor_world_y = 0.0f;
		float hunt_radius_tiles = 10.0f;
		float leash_margin_tiles = 1.5f;
		int64_t tick_interval_ms = 200;
		int64_t move_timeout_ms = 4000;
		int64_t target_blacklist_ms = 8000;
		int32_t primary_skill_id = -1;
		int32_t fallback_skill_id = -1;
		bool pause_on_manual_input = true;
		bool pause_on_safe_zone = true;
	};

	struct SmartHuntCommand
	{
		SmartHuntActionType action = SmartHuntActionType::None;
		int32_t target_index = -1;
		int32_t skill_id = -1;
		int32_t move_tile_x = 0;
		int32_t move_tile_y = 0;
		SmartHuntState state = SmartHuntState::Idle;
		SmartHuntStopReason stop_reason = SmartHuntStopReason::None;
	};

	struct SmartHuntStats
	{
		uint32_t kills = 0;
		uint32_t items_looted = 0;
		uint64_t zen_looted = 0;
		uint32_t potions_used = 0;
		uint32_t buffs_cast = 0;
		int64_t active_time_ms = 0;
	};
} // namespace automation
} // namespace platform

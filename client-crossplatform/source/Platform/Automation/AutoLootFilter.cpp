#include "Platform/Automation/AutoLootFilter.h"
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
	} // namespace

	AutoLootFilter::AutoLootFilter(const AutoLootConfig& config)
	{
		Configure(config);
	}

	void AutoLootFilter::Configure(const AutoLootConfig& config)
	{
		config_ = config;
		config_.max_pickup_distance_tiles = ClampFloat(config_.max_pickup_distance_tiles, 0.5f, 2.8f);
		config_.max_approach_radius_tiles = ClampFloat(config_.max_approach_radius_tiles, 1.0f, 30.0f);
		if (config_.refused_drop_cooldown_ms < 0)
		{
			config_.refused_drop_cooldown_ms = 0;
		}
		if (config_.min_pickup_interval_ms < 150)
		{
			config_.min_pickup_interval_ms = 150;
		}
		if (config_.whitelist_count > kMaxLootListEntries)
		{
			config_.whitelist_count = kMaxLootListEntries;
		}
		if (config_.blacklist_count > kMaxLootListEntries)
		{
			config_.blacklist_count = kMaxLootListEntries;
		}
	}

	const AutoLootConfig& AutoLootFilter::GetConfig() const
	{
		return config_;
	}

	void AutoLootFilter::Reset()
	{
		refused_ = {};
		last_pickup_ms_ = 0;
		has_picked_up_ = false;
	}

	void AutoLootFilter::OnMapChanged()
	{
		Reset();
	}

	bool AutoLootFilter::IsInList(int32_t item_type, const int32_t* list, size_t count) const
	{
		if (item_type < 0 || list == nullptr)
		{
			return false;
		}
		for (size_t i = 0; i < count; ++i)
		{
			if (list[i] == item_type)
			{
				return true;
			}
		}
		return false;
	}

	bool AutoLootFilter::IsItemAllowed(const LootItemSnapshot& item) const
	{
		// Blacklist always wins
		if (IsInList(item.item_type, config_.blacklist_types, config_.blacklist_count))
		{
			return false;
		}
		// Whitelist overrides category flags
		if (IsInList(item.item_type, config_.whitelist_types, config_.whitelist_count))
		{
			return true;
		}

		switch (item.category)
		{
		case LootCategory::Zen: return config_.loot_zen;
		case LootCategory::Jewel: return config_.loot_jewels;
		case LootCategory::Excellent: return config_.loot_excellent;
		case LootCategory::Ancient: return config_.loot_ancient;
		case LootCategory::Equipment: return config_.loot_equipment;
		case LootCategory::Potion: return config_.loot_potions;
		case LootCategory::EventItem: return config_.loot_event_items;
		default: return false;
		}
	}

	void AutoLootFilter::PurgeExpiredRefused(int64_t now_ms)
	{
		for (size_t i = 0; i < kMaxRefusedDrops; ++i)
		{
			if (refused_[i].active && now_ms >= refused_[i].expires_at_ms)
			{
				refused_[i] = RefusedEntry{};
			}
		}
	}

	void AutoLootFilter::MarkDropRefused(int32_t drop_id, int64_t now_ms)
	{
		if (drop_id < 0 || config_.refused_drop_cooldown_ms <= 0)
		{
			return;
		}
		PurgeExpiredRefused(now_ms);
		size_t replace_slot = 0;
		int64_t oldest_expiry = refused_[0].expires_at_ms;
		for (size_t i = 0; i < kMaxRefusedDrops; ++i)
		{
			if (refused_[i].active && refused_[i].drop_id == drop_id)
			{
				refused_[i].expires_at_ms = now_ms + config_.refused_drop_cooldown_ms;
				return;
			}
			if (!refused_[i].active)
			{
				refused_[i].drop_id = drop_id;
				refused_[i].expires_at_ms = now_ms + config_.refused_drop_cooldown_ms;
				refused_[i].active = true;
				return;
			}
			if (refused_[i].expires_at_ms < oldest_expiry)
			{
				oldest_expiry = refused_[i].expires_at_ms;
				replace_slot = i;
			}
		}
		refused_[replace_slot].drop_id = drop_id;
		refused_[replace_slot].expires_at_ms = now_ms + config_.refused_drop_cooldown_ms;
		refused_[replace_slot].active = true;
	}

	bool AutoLootFilter::IsDropRefused(int32_t drop_id, int64_t now_ms) const
	{
		if (drop_id < 0)
		{
			return false;
		}
		for (size_t i = 0; i < kMaxRefusedDrops; ++i)
		{
			if (refused_[i].active
				&& refused_[i].drop_id == drop_id
				&& now_ms < refused_[i].expires_at_ms)
			{
				return true;
			}
		}
		return false;
	}

	AutoLootDecision AutoLootFilter::Evaluate(
		int64_t now_ms,
		float hero_world_x,
		float hero_world_y,
		float anchor_world_x,
		float anchor_world_y,
		const LootItemSnapshot* drops,
		size_t drop_count)
	{
		AutoLootDecision decision;
		if (!config_.enabled || drops == nullptr || drop_count == 0)
		{
			return decision;
		}

		PurgeExpiredRefused(now_ms);

		bool found = false;
		float best_dist = 0.0f;
		const LootItemSnapshot* best_drop = nullptr;

		for (size_t i = 0; i < drop_count; ++i)
		{
			const LootItemSnapshot& drop = drops[i];
			if (!drop.live || !drop.visible || drop.drop_id < 0)
			{
				continue;
			}
			if (IsDropRefused(drop.drop_id, now_ms))
			{
				continue;
			}
			const float anchor_dist = platform::combat::TargetManager::DistanceTiles(
				anchor_world_x, anchor_world_y, drop.world_x, drop.world_y);
			if (anchor_dist > config_.max_approach_radius_tiles)
			{
				continue;
			}
			if (!IsItemAllowed(drop))
			{
				continue;
			}
			if (drop.category != LootCategory::Zen && !drop.has_inventory_space)
			{
				decision.blocked_by_inventory_full = true;
				continue;
			}

			const float hero_dist = platform::combat::TargetManager::DistanceTiles(
				hero_world_x, hero_world_y, drop.world_x, drop.world_y);
			if (!found
				|| (std::fabs(hero_dist - best_dist) > 1e-4f && hero_dist < best_dist)
				|| (std::fabs(hero_dist - best_dist) <= 1e-4f && drop.drop_id < best_drop->drop_id))
			{
				found = true;
				best_dist = hero_dist;
				best_drop = &drop;
			}
		}

		if (!found || best_drop == nullptr)
		{
			return decision;
		}

		decision.drop_id = best_drop->drop_id;
		if (best_dist <= config_.max_pickup_distance_tiles)
		{
			if (has_picked_up_
				&& now_ms >= last_pickup_ms_
				&& (now_ms - last_pickup_ms_) < config_.min_pickup_interval_ms)
			{
				decision.action = LootDecisionAction::None;
				return decision;
			}
			decision.action = LootDecisionAction::PickupNow;
			last_pickup_ms_ = now_ms;
			has_picked_up_ = true;
			return decision;
		}

		decision.action = LootDecisionAction::MoveToDrop;
		decision.move_tile_x = WorldToTile(best_drop->world_x);
		decision.move_tile_y = WorldToTile(best_drop->world_y);
		return decision;
	}
} // namespace automation
} // namespace platform

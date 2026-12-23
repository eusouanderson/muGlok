#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace platform
{
namespace automation
{
	enum class LootCategory : uint8_t
	{
		Unknown = 0,
		Zen,
		Jewel,
		Excellent,
		Ancient,
		Equipment,
		Potion,
		EventItem
	};

	constexpr size_t kMaxLootListEntries = 16;
	constexpr size_t kMaxRefusedDrops = 32;

	struct LootItemSnapshot
	{
		int32_t drop_id = -1;
		int32_t item_type = -1;
		LootCategory category = LootCategory::Unknown;
		float world_x = 0.0f;
		float world_y = 0.0f;
		bool live = false;
		bool visible = false;
		uint64_t zen_amount = 0;
		bool has_inventory_space = true;
	};

	struct AutoLootConfig
	{
		bool enabled = true;
		bool loot_zen = true;
		bool loot_jewels = true;
		bool loot_excellent = true;
		bool loot_ancient = true;
		bool loot_equipment = false;
		bool loot_potions = true;
		bool loot_event_items = true;
		float max_pickup_distance_tiles = 2.5f;
		float max_approach_radius_tiles = 10.0f;
		int64_t refused_drop_cooldown_ms = 6000;
		int64_t min_pickup_interval_ms = 250;
		int32_t whitelist_types[kMaxLootListEntries] = {};
		size_t whitelist_count = 0;
		int32_t blacklist_types[kMaxLootListEntries] = {};
		size_t blacklist_count = 0;
	};

	enum class LootDecisionAction : uint8_t
	{
		None = 0,
		PickupNow,
		MoveToDrop
	};

	struct AutoLootDecision
	{
		LootDecisionAction action = LootDecisionAction::None;
		int32_t drop_id = -1;
		int32_t move_tile_x = 0;
		int32_t move_tile_y = 0;
		bool blocked_by_inventory_full = false;
	};

	class AutoLootFilter
	{
	public:
		explicit AutoLootFilter(const AutoLootConfig& config = AutoLootConfig());

		void Configure(const AutoLootConfig& config);
		const AutoLootConfig& GetConfig() const;

		void Reset();
		void OnMapChanged();

		bool IsItemAllowed(const LootItemSnapshot& item) const;
		void MarkDropRefused(int32_t drop_id, int64_t now_ms);
		bool IsDropRefused(int32_t drop_id, int64_t now_ms) const;

		AutoLootDecision Evaluate(
			int64_t now_ms,
			float hero_world_x,
			float hero_world_y,
			float anchor_world_x,
			float anchor_world_y,
			const LootItemSnapshot* drops,
			size_t drop_count);

	private:
		struct RefusedEntry
		{
			int32_t drop_id = -1;
			int64_t expires_at_ms = 0;
			bool active = false;
		};

		void PurgeExpiredRefused(int64_t now_ms);
		bool IsInList(int32_t item_type, const int32_t* list, size_t count) const;

		AutoLootConfig config_;
		std::array<RefusedEntry, kMaxRefusedDrops> refused_{};
		int64_t last_pickup_ms_ = 0;
		bool has_picked_up_ = false;
	};
} // namespace automation
} // namespace platform

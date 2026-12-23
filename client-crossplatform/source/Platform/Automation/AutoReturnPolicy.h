#pragma once

#include <cstdint>

namespace platform
{
namespace automation
{
	enum class ReturnTrigger : uint8_t
	{
		None = 0,
		InventoryFull,
		OutOfPotions,
		HeroDied
	};

	enum class ReturnMethod : uint8_t
	{
		None = 0,
		UseTownPortalScroll,
		WarpToCity,
		PauseOnly
	};

	enum class ReturnBlockReason : uint8_t
	{
		None = 0,
		RestrictedEventMap,
		InsufficientZen,
		InsufficientLevel,
		NoMethodAvailable
	};

	struct AutoReturnConfig
	{
		bool enabled = true;
		bool return_on_inventory_full = true;
		bool return_on_out_of_potions = true;
		bool return_on_hero_died = false;
		bool prefer_town_portal_scroll = true;
		int32_t target_warp_index = 0;
		uint64_t warp_zen_cost = 2000;
		int32_t warp_min_level = 10;
	};

	struct AutoReturnSnapshot
	{
		bool hero_live = true;
		bool in_safe_zone = false;
		bool in_restricted_event_map = false;
		bool inventory_full = false;
		bool out_of_potions = false;
		bool has_town_portal_scroll = false;
		int32_t town_portal_slot_index = -1;
		uint64_t hero_zen = 0;
		int32_t hero_level = 1;
	};

	struct AutoReturnDecision
	{
		bool triggered = false;
		ReturnTrigger trigger = ReturnTrigger::None;
		ReturnMethod method = ReturnMethod::None;
		ReturnBlockReason block_reason = ReturnBlockReason::None;
		int32_t slot_or_warp_index = -1;
	};

	class AutoReturnPolicy
	{
	public:
		explicit AutoReturnPolicy(const AutoReturnConfig& config = AutoReturnConfig());

		void Configure(const AutoReturnConfig& config);
		const AutoReturnConfig& GetConfig() const;

		AutoReturnDecision Evaluate(const AutoReturnSnapshot& snap) const;

	private:
		AutoReturnConfig config_;
	};
} // namespace automation
} // namespace platform

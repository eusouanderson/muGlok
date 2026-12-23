#include "Platform/Automation/AutoReturnPolicy.h"

namespace platform
{
namespace automation
{
	AutoReturnPolicy::AutoReturnPolicy(const AutoReturnConfig& config)
	{
		Configure(config);
	}

	void AutoReturnPolicy::Configure(const AutoReturnConfig& config)
	{
		config_ = config;
		if (config_.warp_min_level < 1)
		{
			config_.warp_min_level = 1;
		}
	}

	const AutoReturnConfig& AutoReturnPolicy::GetConfig() const
	{
		return config_;
	}

	AutoReturnDecision AutoReturnPolicy::Evaluate(const AutoReturnSnapshot& snap) const
	{
		AutoReturnDecision decision;
		if (!config_.enabled || snap.in_safe_zone)
		{
			return decision;
		}

		// Trigger priority: HeroDied -> OutOfPotions -> InventoryFull
		if (!snap.hero_live && config_.return_on_hero_died)
		{
			decision.triggered = true;
			decision.trigger = ReturnTrigger::HeroDied;
		}
		else if (snap.out_of_potions && config_.return_on_out_of_potions)
		{
			decision.triggered = true;
			decision.trigger = ReturnTrigger::OutOfPotions;
		}
		else if (snap.inventory_full && config_.return_on_inventory_full)
		{
			decision.triggered = true;
			decision.trigger = ReturnTrigger::InventoryFull;
		}
		else
		{
			return decision;
		}

		if (snap.in_restricted_event_map)
		{
			decision.method = ReturnMethod::PauseOnly;
			decision.block_reason = ReturnBlockReason::RestrictedEventMap;
			return decision;
		}

		if (!snap.hero_live)
		{
			decision.method = ReturnMethod::PauseOnly;
			decision.block_reason = ReturnBlockReason::NoMethodAvailable;
			return decision;
		}

		if (config_.prefer_town_portal_scroll
			&& snap.has_town_portal_scroll
			&& snap.town_portal_slot_index >= 0)
		{
			decision.method = ReturnMethod::UseTownPortalScroll;
			decision.slot_or_warp_index = snap.town_portal_slot_index;
			return decision;
		}

		if (config_.target_warp_index >= 0)
		{
			if (snap.hero_level < config_.warp_min_level)
			{
				decision.method = ReturnMethod::PauseOnly;
				decision.block_reason = ReturnBlockReason::InsufficientLevel;
				return decision;
			}
			if (snap.hero_zen < config_.warp_zen_cost)
			{
				decision.method = ReturnMethod::PauseOnly;
				decision.block_reason = ReturnBlockReason::InsufficientZen;
				return decision;
			}
			decision.method = ReturnMethod::WarpToCity;
			decision.slot_or_warp_index = config_.target_warp_index;
			return decision;
		}

		decision.method = ReturnMethod::PauseOnly;
		decision.block_reason = ReturnBlockReason::NoMethodAvailable;
		return decision;
	}
} // namespace automation
} // namespace platform

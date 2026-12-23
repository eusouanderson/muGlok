#include "Platform/Automation/AutoPotionController.h"

namespace platform
{
namespace automation
{
	namespace
	{
		int32_t ClampPercent(int32_t v)
		{
			if (v < 1) return 1;
			if (v > 99) return 99;
			return v;
		}

		bool IsBelowThresholdPercent(int32_t current, int32_t max_value, int32_t threshold_pct)
		{
			if (max_value <= 0 || current >= max_value)
			{
				return false;
			}
			if (current <= 0)
			{
				return true;
			}
			return (static_cast<int64_t>(current) * 100)
				< (static_cast<int64_t>(max_value) * static_cast<int64_t>(threshold_pct));
		}
	} // namespace

	AutoPotionController::AutoPotionController(const AutoPotionConfig& config)
	{
		Configure(config);
	}

	void AutoPotionController::Configure(const AutoPotionConfig& config)
	{
		config_ = config;
		config_.hp_threshold_percent = ClampPercent(config_.hp_threshold_percent);
		config_.mp_threshold_percent = ClampPercent(config_.mp_threshold_percent);
		if (config_.min_interval_ms < 250)
		{
			config_.min_interval_ms = 250;
		}
	}

	const AutoPotionConfig& AutoPotionController::GetConfig() const
	{
		return config_;
	}

	void AutoPotionController::Reset()
	{
		last_use_ms_ = 0;
		has_used_ = false;
		used_count_ = 0;
	}

	bool AutoPotionController::IsOutOfPotions(const AutoPotionDecision& decision)
	{
		return decision.reason == PotionDecisionReason::OutOfHealthPotions
			|| decision.reason == PotionDecisionReason::OutOfManaPotions;
	}

	AutoPotionDecision AutoPotionController::Evaluate(const AutoPotionSnapshot& snap, int64_t now_ms)
	{
		AutoPotionDecision d;
		if (!config_.enabled)
		{
			return d;
		}
		if (!snap.hero_live)
		{
			d.reason = PotionDecisionReason::HeroDead;
			return d;
		}

		const bool need_hp = IsBelowThresholdPercent(snap.hp, snap.max_hp, config_.hp_threshold_percent);
		const bool need_mp = IsBelowThresholdPercent(snap.mp, snap.max_mp, config_.mp_threshold_percent);
		if (!need_hp && !need_mp)
		{
			return d;
		}

		// Strictly prioritize survival: HP > MP
		if (need_hp)
		{
			if (snap.hp_potion_stock <= 0 || snap.hp_slot_index < 0)
			{
				d.reason = PotionDecisionReason::OutOfHealthPotions;
				return d;
			}
			if (config_.block_secret_potion_overlap
				&& snap.hp_slot_is_secret_potion
				&& snap.secret_potion_buff_active)
			{
				d.reason = PotionDecisionReason::SecretPotionConflict;
				return d;
			}
			if (has_used_ && now_ms >= last_use_ms_ && (now_ms - last_use_ms_) < config_.min_interval_ms)
			{
				d.reason = PotionDecisionReason::OnCooldown;
				return d;
			}

			d.should_use = true;
			d.kind = PotionKind::Health;
			d.slot_index = snap.hp_slot_index;
			d.reason = PotionDecisionReason::TriggeredHealth;
			last_use_ms_ = now_ms;
			has_used_ = true;
			++used_count_;
			return d;
		}

		if (snap.mp_potion_stock <= 0 || snap.mp_slot_index < 0)
		{
			d.reason = PotionDecisionReason::OutOfManaPotions;
			return d;
		}
		if (config_.block_secret_potion_overlap
			&& snap.mp_slot_is_secret_potion
			&& snap.secret_potion_buff_active)
		{
			d.reason = PotionDecisionReason::SecretPotionConflict;
			return d;
		}
		if (has_used_ && now_ms >= last_use_ms_ && (now_ms - last_use_ms_) < config_.min_interval_ms)
		{
			d.reason = PotionDecisionReason::OnCooldown;
			return d;
		}

		d.should_use = true;
		d.kind = PotionKind::Mana;
		d.slot_index = snap.mp_slot_index;
		d.reason = PotionDecisionReason::TriggeredMana;
		last_use_ms_ = now_ms;
		has_used_ = true;
		++used_count_;
		return d;
	}

	uint32_t AutoPotionController::GetUsedCount() const
	{
		return used_count_;
	}
} // namespace automation
} // namespace platform

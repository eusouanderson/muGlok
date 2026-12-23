#pragma once

#include <cstdint>

namespace platform
{
namespace automation
{
	enum class PotionKind : uint8_t
	{
		None = 0,
		Health,
		Mana
	};

	enum class PotionDecisionReason : uint8_t
	{
		NotNeeded = 0,
		TriggeredHealth,
		TriggeredMana,
		OnCooldown,
		OutOfHealthPotions,
		OutOfManaPotions,
		SecretPotionConflict,
		HeroDead
	};

	struct AutoPotionConfig
	{
		bool enabled = true;
		int32_t hp_threshold_percent = 65;
		int32_t mp_threshold_percent = 30;
		int64_t min_interval_ms = 500;
		bool block_secret_potion_overlap = true;
	};

	struct AutoPotionSnapshot
	{
		bool hero_live = true;
		int32_t hp = 0;
		int32_t max_hp = 0;
		int32_t mp = 0;
		int32_t max_mp = 0;
		int32_t hp_potion_stock = 0;
		int32_t mp_potion_stock = 0;
		int32_t hp_slot_index = -1;
		int32_t mp_slot_index = -1;
		bool hp_slot_is_secret_potion = false;
		bool mp_slot_is_secret_potion = false;
		bool secret_potion_buff_active = false;
	};

	struct AutoPotionDecision
	{
		bool should_use = false;
		PotionKind kind = PotionKind::None;
		int32_t slot_index = -1;
		PotionDecisionReason reason = PotionDecisionReason::NotNeeded;
	};

	class AutoPotionController
	{
	public:
		explicit AutoPotionController(const AutoPotionConfig& config = AutoPotionConfig());

		void Configure(const AutoPotionConfig& config);
		const AutoPotionConfig& GetConfig() const;

		void Reset();
		AutoPotionDecision Evaluate(const AutoPotionSnapshot& snap, int64_t now_ms);

		uint32_t GetUsedCount() const;
		static bool IsOutOfPotions(const AutoPotionDecision& decision);

	private:
		AutoPotionConfig config_;
		int64_t last_use_ms_ = 0;
		bool has_used_ = false;
		uint32_t used_count_ = 0;
	};
} // namespace automation
} // namespace platform

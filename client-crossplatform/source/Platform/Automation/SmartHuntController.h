#pragma once

#include "Platform/Automation/SmartHuntTypes.h"
#include "Platform/Combat/CombatTypes.h"
#include "Platform/Combat/SkillQueue.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace platform
{
namespace automation
{
	constexpr size_t kMaxBlacklistedTargets = 16;

	class SmartHuntController
	{
	public:
		explicit SmartHuntController(const SmartHuntConfig& config = SmartHuntConfig());

		void Configure(const SmartHuntConfig& config);
		const SmartHuntConfig& GetConfig() const;

		void Start(float anchor_world_x, float anchor_world_y, int64_t now_ms);
		void Stop(SmartHuntStopReason reason = SmartHuntStopReason::UserStopped);

		void OnManualInput();
		void OnHeroDied();
		void OnMapChanged();

		void NotifyTargetKilled(int32_t target_index);
		void NotifyLootPending(bool has_loot);
		void NotifySurvivalNeeded(bool needs_survival);
		void NotifyReturnToTownRequested(SmartHuntStopReason reason);

		void RecordItemLooted();
		void RecordZenLooted(uint64_t amount);
		void RecordPotionUsed();
		void RecordBuffCast();

		void BlacklistTarget(int32_t target_index, int64_t now_ms);
		bool IsTargetBlacklisted(int32_t target_index, int64_t now_ms) const;

		SmartHuntCommand Tick(
			int64_t now_ms,
			const platform::combat::HeroCombatSnapshot& hero,
			const platform::combat::CombatEntitySnapshot* entities,
			size_t entity_count,
			platform::combat::SkillSpecLookup spec_lookup,
			void* ctx);

		SmartHuntState GetState() const;
		SmartHuntStopReason GetStopReason() const;
		int32_t GetCurrentTargetIndex() const;
		const SmartHuntStats& GetStats() const;
		bool IsActive() const;

	private:
		struct BlacklistEntry
		{
			int32_t target_index = -1;
			int64_t expires_at_ms = 0;
			bool active = false;
		};

		void PurgeExpiredBlacklist(int64_t now_ms);
		void ClearChaseState();
		const platform::combat::CombatEntitySnapshot* FindEntityByIndex(
			const platform::combat::CombatEntitySnapshot* entities,
			size_t entity_count,
			int32_t target_index) const;
		bool IsValidPveTargetInRadius(
			const platform::combat::CombatEntitySnapshot& entity,
			int32_t hero_index,
			int64_t now_ms) const;
		int32_t SelectBestPveTargetInRadius(
			const platform::combat::HeroCombatSnapshot& hero,
			const platform::combat::CombatEntitySnapshot* entities,
			size_t entity_count,
			int64_t now_ms) const;
		platform::combat::SkillCastDecision EvaluateSkillChoice(
			const platform::combat::HeroCombatSnapshot& hero,
			const platform::combat::CombatEntitySnapshot& target,
			platform::combat::SkillSpecLookup spec_lookup,
			void* ctx,
			int32_t* out_skill_id) const;

		SmartHuntConfig config_;
		SmartHuntState state_ = SmartHuntState::Idle;
		SmartHuntStopReason stop_reason_ = SmartHuntStopReason::None;
		SmartHuntStats stats_;

		int32_t current_target_index_ = -1;
		int32_t chasing_target_index_ = -1;
		int64_t chase_started_ms_ = 0;
		bool has_chase_start_ = false;

		int64_t last_tick_ms_ = 0;
		bool has_ticked_ = false;

		bool loot_pending_ = false;
		bool survival_pending_ = false;
		bool return_to_town_pending_ = false;
		SmartHuntStopReason return_reason_ = SmartHuntStopReason::ReturningToTownRequested;

		std::array<BlacklistEntry, kMaxBlacklistedTargets> blacklist_{};
	};
} // namespace automation
} // namespace platform

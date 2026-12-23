#pragma once

#include "Platform/Combat/CombatTypes.h"
#include "Platform/Combat/SkillQueue.h"

#include <cstddef>
#include <cstdint>

namespace platform
{
namespace combat
{
	constexpr size_t kMaxComboSequenceLength = 3;

	struct ComboSequenceConfig
	{
		int32_t skill_ids[kMaxComboSequenceLength] = { -1, -1, -1 };
		size_t length = 0;
		int64_t step_timeout_ms = 2500;
		bool enabled_in_pve = true;
		bool enabled_in_pvp = true;
		bool repeat_while_held = false;
	};

	enum class ComboStepState : uint8_t
	{
		Idle = 0,
		Ready,
		WaitingConfirmation,
		Completed
	};

	class ComboAssistant
	{
	public:
		explicit ComboAssistant(const ComboSequenceConfig& config = ComboSequenceConfig());

		void Configure(const ComboSequenceConfig& config);
		const ComboSequenceConfig& GetConfig() const;

		void Reset();
		void OnHeroDied();
		void OnMapChanged();
		void OnTargetChanged(int32_t new_target_index);

		bool OnSkillCastConfirmed(int32_t skill_id, int64_t now_ms);

		bool EvaluateNextSkill(
			bool player_action_active,
			CombatMode mode,
			int32_t target_index,
			int64_t now_ms,
			const HeroCombatSnapshot& hero,
			SkillSpecLookup spec_lookup,
			TargetSnapshotLookup target_lookup,
			void* ctx,
			int32_t* out_skill_id,
			SkillCastDecision* out_decision = nullptr);

		size_t GetCurrentStepIndex() const;
		ComboStepState GetState() const;
		uint32_t GetCompletedComboCount() const;

	private:
		bool IsModeEnabled(CombatMode mode) const;
		void ResetSequenceProgress();

		ComboSequenceConfig config_;
		ComboStepState state_ = ComboStepState::Idle;
		size_t current_step_ = 0;
		int32_t active_target_index_ = -1;
		int64_t last_step_ms_ = 0;
		bool has_step_timestamp_ = false;
		uint32_t completed_combos_ = 0;
	};
} // namespace combat
} // namespace platform

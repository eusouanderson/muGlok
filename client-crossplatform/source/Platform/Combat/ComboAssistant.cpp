#include "Platform/Combat/ComboAssistant.h"
#include "Platform/Combat/SkillController.h"

namespace platform
{
namespace combat
{
	namespace
	{
		bool IsPvpCombatMode(CombatMode mode)
		{
			return mode == CombatMode::PvP
				|| mode == CombatMode::Arena
				|| mode == CombatMode::GuildWar
				|| mode == CombatMode::CastleSiege;
		}
	} // namespace

	ComboAssistant::ComboAssistant(const ComboSequenceConfig& config)
	{
		Configure(config);
	}

	void ComboAssistant::Configure(const ComboSequenceConfig& config)
	{
		config_ = config;
		if (config_.length > kMaxComboSequenceLength)
		{
			config_.length = kMaxComboSequenceLength;
		}
		if (config_.step_timeout_ms < 0)
		{
			config_.step_timeout_ms = 0;
		}
		ResetSequenceProgress();
	}

	const ComboSequenceConfig& ComboAssistant::GetConfig() const
	{
		return config_;
	}

	void ComboAssistant::ResetSequenceProgress()
	{
		state_ = ComboStepState::Idle;
		current_step_ = 0;
		active_target_index_ = -1;
		last_step_ms_ = 0;
		has_step_timestamp_ = false;
	}

	void ComboAssistant::Reset()
	{
		ResetSequenceProgress();
		completed_combos_ = 0;
	}

	void ComboAssistant::OnHeroDied()
	{
		ResetSequenceProgress();
	}

	void ComboAssistant::OnMapChanged()
	{
		ResetSequenceProgress();
	}

	void ComboAssistant::OnTargetChanged(int32_t new_target_index)
	{
		if (active_target_index_ != new_target_index)
		{
			ResetSequenceProgress();
			active_target_index_ = new_target_index;
		}
	}

	bool ComboAssistant::IsModeEnabled(CombatMode mode) const
	{
		if (IsPvpCombatMode(mode))
		{
			return config_.enabled_in_pvp;
		}
		return config_.enabled_in_pve;
	}

	bool ComboAssistant::OnSkillCastConfirmed(int32_t skill_id, int64_t now_ms)
	{
		if (config_.length == 0 || state_ != ComboStepState::WaitingConfirmation)
		{
			return false;
		}
		if (current_step_ >= config_.length)
		{
			ResetSequenceProgress();
			return false;
		}
		if (config_.skill_ids[current_step_] != skill_id)
		{
			return false;
		}

		last_step_ms_ = now_ms;
		has_step_timestamp_ = true;
		++current_step_;

		if (current_step_ >= config_.length)
		{
			++completed_combos_;
			if (config_.repeat_while_held)
			{
				current_step_ = 0;
				state_ = ComboStepState::Ready;
			}
			else
			{
				current_step_ = 0;
				state_ = ComboStepState::Completed;
			}
		}
		else
		{
			state_ = ComboStepState::Ready;
		}
		return true;
	}

	bool ComboAssistant::EvaluateNextSkill(
		bool player_action_active,
		CombatMode mode,
		int32_t target_index,
		int64_t now_ms,
		const HeroCombatSnapshot& hero,
		SkillSpecLookup spec_lookup,
		TargetSnapshotLookup target_lookup,
		void* ctx,
		int32_t* out_skill_id,
		SkillCastDecision* out_decision)
	{
		if (!player_action_active)
		{
			if (state_ == ComboStepState::WaitingConfirmation
				|| state_ == ComboStepState::Completed
				|| state_ == ComboStepState::Ready)
			{
				ResetSequenceProgress();
			}
			return false;
		}

		if (!IsModeEnabled(mode) || config_.length == 0 || spec_lookup == nullptr)
		{
			return false;
		}

		if (!hero.live)
		{
			OnHeroDied();
			if (out_decision != nullptr)
			{
				out_decision->status = SkillCastStatus::HeroDead;
				out_decision->effective_range_tiles = 0.0f;
				out_decision->target_distance_tiles = 0.0f;
			}
			return false;
		}

		if (active_target_index_ != -1 && active_target_index_ != target_index)
		{
			ResetSequenceProgress();
		}

		if (state_ == ComboStepState::WaitingConfirmation)
		{
			if (has_step_timestamp_
				&& config_.step_timeout_ms > 0
				&& now_ms >= last_step_ms_
				&& (now_ms - last_step_ms_) > config_.step_timeout_ms)
			{
				ResetSequenceProgress();
			}
			else
			{
				return false;
			}
		}

		if (state_ == ComboStepState::Completed && !config_.repeat_while_held)
		{
			return false;
		}

		if (current_step_ >= config_.length)
		{
			current_step_ = 0;
		}

		const int32_t candidate_skill = config_.skill_ids[current_step_];
		if (candidate_skill < 0)
		{
			if (out_decision != nullptr)
			{
				out_decision->status = SkillCastStatus::InvalidSkill;
				out_decision->effective_range_tiles = 0.0f;
				out_decision->target_distance_tiles = 0.0f;
			}
			return false;
		}

		SkillSpecSnapshot spec;
		if (!spec_lookup(ctx, candidate_skill, &spec))
		{
			if (out_decision != nullptr)
			{
				out_decision->status = SkillCastStatus::InvalidSkill;
				out_decision->effective_range_tiles = 0.0f;
				out_decision->target_distance_tiles = 0.0f;
			}
			return false;
		}

		CombatEntitySnapshot target_snapshot;
		const CombatEntitySnapshot* target_ptr = nullptr;
		if (spec.requires_target && target_lookup != nullptr && target_index >= 0)
		{
			if (target_lookup(ctx, target_index, &target_snapshot))
			{
				target_ptr = &target_snapshot;
			}
		}

		const SkillCastDecision decision = SkillController::EvaluateCast(
			spec, hero, target_ptr, mode);
		if (out_decision != nullptr)
		{
			*out_decision = decision;
		}

		if (!decision.CanCast())
		{
			return false;
		}

		if (out_skill_id != nullptr)
		{
			*out_skill_id = candidate_skill;
		}
		active_target_index_ = target_index;
		last_step_ms_ = now_ms;
		has_step_timestamp_ = true;
		state_ = ComboStepState::WaitingConfirmation;
		return true;
	}

	size_t ComboAssistant::GetCurrentStepIndex() const
	{
		return current_step_;
	}

	ComboStepState ComboAssistant::GetState() const
	{
		return state_;
	}

	uint32_t ComboAssistant::GetCompletedComboCount() const
	{
		return completed_combos_;
	}
} // namespace combat
} // namespace platform

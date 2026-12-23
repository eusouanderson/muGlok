#include "Platform/Automation/AutoBuffController.h"
#include "Platform/Combat/SkillController.h"

namespace platform
{
namespace automation
{
	AutoBuffController::AutoBuffController(const AutoBuffConfig& config)
	{
		Configure(config);
	}

	void AutoBuffController::Configure(const AutoBuffConfig& config)
	{
		config_ = config;
		if (config_.retry_backoff_ms < 500)
		{
			config_.retry_backoff_ms = 500;
		}
		if (config_.min_cast_interval_ms < 200)
		{
			config_.min_cast_interval_ms = 200;
		}
	}

	const AutoBuffConfig& AutoBuffController::GetConfig() const
	{
		return config_;
	}

	void AutoBuffController::SetBuffEntries(const AutoBuffEntry* entries, size_t count)
	{
		entries_ = {};
		entry_count_ = 0;
		ClearAttemptTimers();
		if (entries == nullptr || count == 0)
		{
			return;
		}
		const size_t clamped = count > kMaxAutoBuffSlots ? kMaxAutoBuffSlots : count;
		for (size_t i = 0; i < clamped; ++i)
		{
			entries_[i] = entries[i];
		}
		entry_count_ = clamped;
	}

	size_t AutoBuffController::GetEntryCount() const
	{
		return entry_count_;
	}

	void AutoBuffController::ClearAttemptTimers()
	{
		last_attempt_ms_ = {};
		has_attempt_ = {};
		last_global_cast_ms_ = 0;
		has_global_cast_ = false;
	}

	void AutoBuffController::Reset()
	{
		ClearAttemptTimers();
	}

	void AutoBuffController::OnMapChanged()
	{
		ClearAttemptTimers();
	}

	void AutoBuffController::OnHeroDied()
	{
		ClearAttemptTimers();
	}

	AutoBuffDecision AutoBuffController::Evaluate(
		int64_t now_ms,
		const platform::combat::HeroCombatSnapshot& hero,
		BuffActiveLookup buff_lookup,
		platform::combat::SkillSpecLookup spec_lookup,
		void* ctx)
	{
		AutoBuffDecision decision;
		if (!config_.enabled || !hero.live || buff_lookup == nullptr || spec_lookup == nullptr)
		{
			return decision;
		}

		for (size_t i = 0; i < entry_count_; ++i)
		{
			const AutoBuffEntry& entry = entries_[i];
			if (!entry.enabled || entry.skill_id < 0 || entry.buff_id < 0)
			{
				continue;
			}

			// React strictly to real buff presence/absence (no fabricated duration timers)
			if (buff_lookup(ctx, entry.buff_id))
			{
				has_attempt_[i] = false;
				last_attempt_ms_[i] = 0;
				continue;
			}

			if (has_attempt_[i]
				&& now_ms >= last_attempt_ms_[i]
				&& (now_ms - last_attempt_ms_[i]) < config_.retry_backoff_ms)
			{
				continue;
			}

			if (has_global_cast_
				&& now_ms >= last_global_cast_ms_
				&& (now_ms - last_global_cast_ms_) < config_.min_cast_interval_ms)
			{
				return decision;
			}

			platform::combat::SkillSpecSnapshot spec;
			if (!spec_lookup(ctx, entry.skill_id, &spec))
			{
				decision.cast_status = platform::combat::SkillCastStatus::InvalidSkill;
				continue;
			}
			// Self-cast evaluation for auto-buff
			spec.requires_target = false;
			const platform::combat::SkillCastDecision cast_dec =
				platform::combat::SkillController::EvaluateCast(
					spec, hero, nullptr, platform::combat::CombatMode::PvE);
			decision.cast_status = cast_dec.status;

			if (cast_dec.CanCast())
			{
				has_attempt_[i] = true;
				last_attempt_ms_[i] = now_ms;
				has_global_cast_ = true;
				last_global_cast_ms_ = now_ms;

				decision.should_cast = true;
				decision.skill_id = entry.skill_id;
				decision.buff_id = entry.buff_id;
				return decision;
			}
		}

		return decision;
	}
} // namespace automation
} // namespace platform

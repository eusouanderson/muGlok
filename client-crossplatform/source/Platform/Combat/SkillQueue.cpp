#include "Platform/Combat/SkillQueue.h"
#include "Platform/Combat/SkillController.h"

namespace platform
{
namespace combat
{
	SkillQueue::SkillQueue(const SkillQueueConfig& config)
		: config_(config)
	{
		if (config_.max_pending == 0)
		{
			config_.max_pending = 1;
		}
		else if (config_.max_pending > kMaxSkillQueueCapacity)
		{
			config_.max_pending = kMaxSkillQueueCapacity;
		}
	}

	const SkillQueueConfig& SkillQueue::GetConfig() const
	{
		return config_;
	}

	size_t SkillQueue::GetCount() const
	{
		return count_;
	}

	bool SkillQueue::IsEmpty() const
	{
		return count_ == 0;
	}

	size_t SkillQueue::EffectiveMaxPending() const
	{
		if (config_.max_pending == 0)
		{
			return 1;
		}
		return config_.max_pending > kMaxSkillQueueCapacity
			? kMaxSkillQueueCapacity
			: config_.max_pending;
	}

	void SkillQueue::PopFront()
	{
		if (count_ == 0)
		{
			return;
		}
		buffer_[head_] = QueuedSkillCommand{};
		head_ = (head_ + 1) % kMaxSkillQueueCapacity;
		--count_;
	}

	bool SkillQueue::Enqueue(int32_t skill_id, int32_t target_index, int64_t now_ms)
	{
		PurgeExpired(now_ms);
		if (skill_id < 0)
		{
			return false;
		}

		if (count_ > 0)
		{
			const size_t tail_idx = (head_ + count_ - 1) % kMaxSkillQueueCapacity;
			QueuedSkillCommand& tail = buffer_[tail_idx];
			if (tail.skill_id == skill_id && tail.target_index == target_index)
			{
				tail.enqueued_at_ms = now_ms;
				return true;
			}
		}

		if (count_ >= EffectiveMaxPending())
		{
			return false;
		}

		const size_t insert_idx = (head_ + count_) % kMaxSkillQueueCapacity;
		QueuedSkillCommand& slot = buffer_[insert_idx];
		slot.skill_id = skill_id;
		slot.target_index = target_index;
		slot.enqueued_at_ms = now_ms;
		slot.active = true;
		++count_;
		return true;
	}

	void SkillQueue::PurgeExpired(int64_t now_ms)
	{
		if (config_.command_ttl_ms <= 0)
		{
			return;
		}

		while (count_ > 0)
		{
			const QueuedSkillCommand& front = buffer_[head_];
			if (now_ms >= front.enqueued_at_ms
				&& (now_ms - front.enqueued_at_ms) > config_.command_ttl_ms)
			{
				PopFront();
			}
			else
			{
				break;
			}
		}
	}

	void SkillQueue::Clear()
	{
		buffer_ = {};
		head_ = 0;
		count_ = 0;
	}

	void SkillQueue::OnHeroDied()
	{
		Clear();
		has_dispatched_ = false;
		last_dispatch_ms_ = 0;
	}

	void SkillQueue::OnMapChanged()
	{
		Clear();
		has_dispatched_ = false;
		last_dispatch_ms_ = 0;
	}

	void SkillQueue::OnTargetDied(int32_t dead_target_index)
	{
		if (count_ == 0 || dead_target_index < 0)
		{
			return;
		}

		std::array<QueuedSkillCommand, kMaxSkillQueueCapacity> kept{};
		size_t kept_count = 0;
		for (size_t i = 0; i < count_; ++i)
		{
			const QueuedSkillCommand& cmd = buffer_[(head_ + i) % kMaxSkillQueueCapacity];
			if (cmd.target_index != dead_target_index)
			{
				kept[kept_count++] = cmd;
			}
		}

		buffer_ = kept;
		head_ = 0;
		count_ = kept_count;
	}

	bool SkillQueue::TryDequeueReady(
		int64_t now_ms,
		const HeroCombatSnapshot& hero,
		CombatMode mode,
		SkillSpecLookup spec_lookup,
		TargetSnapshotLookup target_lookup,
		void* ctx,
		QueuedSkillCommand* out_command,
		SkillCastDecision* out_decision)
	{
		PurgeExpired(now_ms);
		if (count_ == 0 || spec_lookup == nullptr)
		{
			return false;
		}
		if (!hero.live)
		{
			if (out_decision != nullptr)
			{
				out_decision->status = SkillCastStatus::HeroDead;
				out_decision->effective_range_tiles = 0.0f;
				out_decision->target_distance_tiles = 0.0f;
			}
			OnHeroDied();
			return false;
		}

		if (has_dispatched_
			&& config_.min_dispatch_interval_ms > 0
			&& now_ms >= last_dispatch_ms_
			&& (now_ms - last_dispatch_ms_) < config_.min_dispatch_interval_ms)
		{
			return false;
		}

		while (count_ > 0)
		{
			const QueuedSkillCommand front = buffer_[head_];
			SkillSpecSnapshot spec;
			if (!spec_lookup(ctx, front.skill_id, &spec))
			{
				if (out_decision != nullptr)
				{
					out_decision->status = SkillCastStatus::InvalidSkill;
					out_decision->effective_range_tiles = 0.0f;
					out_decision->target_distance_tiles = 0.0f;
				}
				PopFront();
				continue;
			}

			CombatEntitySnapshot target_snapshot;
			const CombatEntitySnapshot* target_ptr = nullptr;
			if (spec.requires_target && target_lookup != nullptr && front.target_index >= 0)
			{
				if (target_lookup(ctx, front.target_index, &target_snapshot))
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

			if (decision.CanCast())
			{
				if (out_command != nullptr)
				{
					*out_command = front;
				}
				PopFront();
				last_dispatch_ms_ = now_ms;
				has_dispatched_ = true;
				return true;
			}

			if (decision.status == SkillCastStatus::OnCooldown)
			{
				return false;
			}

			if (SkillController::IsHardFailureStatus(decision.status))
			{
				PopFront();
				continue;
			}

			return false;
		}

		return false;
	}
} // namespace combat
} // namespace platform

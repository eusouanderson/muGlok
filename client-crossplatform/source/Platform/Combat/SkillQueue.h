#pragma once

#include "Platform/Combat/CombatTypes.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace platform
{
namespace combat
{
	constexpr size_t kMaxSkillQueueCapacity = 3;

	struct SkillQueueConfig
	{
		size_t max_pending = kMaxSkillQueueCapacity;
		int64_t command_ttl_ms = 700;
		int64_t min_dispatch_interval_ms = 120;
	};

	using SkillSpecLookup = bool (*)(void* ctx, int32_t skill_id, SkillSpecSnapshot* out_spec);
	using TargetSnapshotLookup = bool (*)(void* ctx, int32_t target_index, CombatEntitySnapshot* out_target);

	class SkillQueue
	{
	public:
		explicit SkillQueue(const SkillQueueConfig& config = SkillQueueConfig());

		const SkillQueueConfig& GetConfig() const;
		size_t GetCount() const;
		bool IsEmpty() const;

		bool Enqueue(int32_t skill_id, int32_t target_index, int64_t now_ms);
		void PurgeExpired(int64_t now_ms);

		void Clear();
		void OnHeroDied();
		void OnMapChanged();
		void OnTargetDied(int32_t dead_target_index);

		bool TryDequeueReady(
			int64_t now_ms,
			const HeroCombatSnapshot& hero,
			CombatMode mode,
			SkillSpecLookup spec_lookup,
			TargetSnapshotLookup target_lookup,
			void* ctx,
			QueuedSkillCommand* out_command,
			SkillCastDecision* out_decision = nullptr);

	private:
		size_t EffectiveMaxPending() const;
		void PopFront();

		SkillQueueConfig config_;
		std::array<QueuedSkillCommand, kMaxSkillQueueCapacity> buffer_{};
		size_t head_ = 0;
		size_t count_ = 0;
		int64_t last_dispatch_ms_ = 0;
		bool has_dispatched_ = false;
	};
} // namespace combat
} // namespace platform

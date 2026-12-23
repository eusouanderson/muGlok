#pragma once

#include "Platform/Combat/CombatTypes.h"
#include "Platform/Combat/SkillQueue.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace platform
{
namespace automation
{
	constexpr size_t kMaxAutoBuffSlots = 6;

	struct AutoBuffEntry
	{
		int32_t skill_id = -1;
		int32_t buff_id = -1;
		bool enabled = true;
	};

	struct AutoBuffConfig
	{
		bool enabled = true;
		int64_t retry_backoff_ms = 2500;
		int64_t min_cast_interval_ms = 600;
	};

	using BuffActiveLookup = bool (*)(void* ctx, int32_t buff_id);

	struct AutoBuffDecision
	{
		bool should_cast = false;
		int32_t skill_id = -1;
		int32_t buff_id = -1;
		platform::combat::SkillCastStatus cast_status = platform::combat::SkillCastStatus::Ready;
	};

	class AutoBuffController
	{
	public:
		explicit AutoBuffController(const AutoBuffConfig& config = AutoBuffConfig());

		void Configure(const AutoBuffConfig& config);
		const AutoBuffConfig& GetConfig() const;

		void SetBuffEntries(const AutoBuffEntry* entries, size_t count);
		size_t GetEntryCount() const;

		void Reset();
		void OnMapChanged();
		void OnHeroDied();

		AutoBuffDecision Evaluate(
			int64_t now_ms,
			const platform::combat::HeroCombatSnapshot& hero,
			BuffActiveLookup buff_lookup,
			platform::combat::SkillSpecLookup spec_lookup,
			void* ctx);

	private:
		void ClearAttemptTimers();

		AutoBuffConfig config_;
		std::array<AutoBuffEntry, kMaxAutoBuffSlots> entries_{};
		std::array<int64_t, kMaxAutoBuffSlots> last_attempt_ms_{};
		std::array<bool, kMaxAutoBuffSlots> has_attempt_{};
		size_t entry_count_ = 0;
		int64_t last_global_cast_ms_ = 0;
		bool has_global_cast_ = false;
	};
} // namespace automation
} // namespace platform

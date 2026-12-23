#pragma once

#include "Platform/Telemetry/CombatHistoryRing.h"
#include "Platform/Telemetry/TelemetryTypes.h"

#include <cstdint>
#include <string>

namespace platform
{
namespace telemetry
{
	class CombatTelemetry
	{
	public:
		void ResetSession(int64_t now_ms);

		void RecordDamageDealt(uint64_t amount, int64_t now_ms);
		void RecordDamageTaken(uint64_t amount, int64_t now_ms);
		void RecordSkillExecuted(int32_t skill_id, int64_t now_ms);
		void RecordSkillRejected(int32_t status_code, int64_t now_ms);
		void RecordMonsterKilled(uint64_t exp_gained, int64_t now_ms);
		void RecordItemLooted(int32_t item_type, int64_t now_ms);
		void RecordZenLooted(uint64_t amount, int64_t now_ms);
		void RecordPotionUsed(int32_t slot_index, int64_t now_ms);
		void RecordBuffCast(int32_t skill_id, int64_t now_ms);
		void RecordHuntStopped(int32_t stop_reason_code, int64_t now_ms);
		void RecordHeroDied(int64_t now_ms);

		const TelemetryCounters& GetCounters() const;
		const CombatHistoryRing& GetHistory() const;

		std::string ExportSummaryToString(int64_t now_ms) const;
		bool ExportSummaryToFile(const char* path, int64_t now_ms) const;

	private:
		void PushEvent(TelemetryEventType type, uint64_t value, int32_t code, int64_t now_ms);

		TelemetryCounters counters_;
		CombatHistoryRing history_;
	};
} // namespace telemetry
} // namespace platform

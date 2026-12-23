#include "Platform/Telemetry/CombatTelemetry.h"
#include "Platform/Combat/CombatProfileStore.h"

#include <cstdio>

namespace platform
{
namespace telemetry
{
	void CombatTelemetry::ResetSession(int64_t now_ms)
	{
		counters_ = TelemetryCounters{};
		counters_.session_start_ms = now_ms;
		history_.Clear();
	}

	void CombatTelemetry::PushEvent(TelemetryEventType type, uint64_t value, int32_t code, int64_t now_ms)
	{
		TelemetryEvent ev;
		ev.type = type;
		ev.timestamp_ms = now_ms;
		ev.value = value;
		ev.code = code;
		history_.Push(ev);
	}

	void CombatTelemetry::RecordDamageDealt(uint64_t amount, int64_t now_ms)
	{
		counters_.damage_dealt += amount;
		PushEvent(TelemetryEventType::DamageDealt, amount, 0, now_ms);
	}

	void CombatTelemetry::RecordDamageTaken(uint64_t amount, int64_t now_ms)
	{
		counters_.damage_taken += amount;
		PushEvent(TelemetryEventType::DamageTaken, amount, 0, now_ms);
	}

	void CombatTelemetry::RecordSkillExecuted(int32_t skill_id, int64_t now_ms)
	{
		++counters_.skills_executed;
		PushEvent(TelemetryEventType::SkillExecuted, 1, skill_id, now_ms);
	}

	void CombatTelemetry::RecordSkillRejected(int32_t status_code, int64_t now_ms)
	{
		++counters_.skills_rejected;
		PushEvent(TelemetryEventType::SkillRejected, 1, status_code, now_ms);
	}

	void CombatTelemetry::RecordMonsterKilled(uint64_t exp_gained, int64_t now_ms)
	{
		++counters_.monsters_killed;
		counters_.exp_gained += exp_gained;
		PushEvent(TelemetryEventType::MonsterKilled, exp_gained, 0, now_ms);
	}

	void CombatTelemetry::RecordItemLooted(int32_t item_type, int64_t now_ms)
	{
		++counters_.items_looted;
		PushEvent(TelemetryEventType::ItemLooted, 1, item_type, now_ms);
	}

	void CombatTelemetry::RecordZenLooted(uint64_t amount, int64_t now_ms)
	{
		counters_.zen_looted += amount;
		PushEvent(TelemetryEventType::ZenLooted, amount, 0, now_ms);
	}

	void CombatTelemetry::RecordPotionUsed(int32_t slot_index, int64_t now_ms)
	{
		++counters_.potions_used;
		PushEvent(TelemetryEventType::PotionUsed, 1, slot_index, now_ms);
	}

	void CombatTelemetry::RecordBuffCast(int32_t skill_id, int64_t now_ms)
	{
		++counters_.buffs_cast;
		PushEvent(TelemetryEventType::BuffCast, 1, skill_id, now_ms);
	}

	void CombatTelemetry::RecordHuntStopped(int32_t stop_reason_code, int64_t now_ms)
	{
		++counters_.hunt_stops;
		PushEvent(TelemetryEventType::HuntStopped, 1, stop_reason_code, now_ms);
	}

	void CombatTelemetry::RecordHeroDied(int64_t now_ms)
	{
		++counters_.hero_deaths;
		PushEvent(TelemetryEventType::HeroDied, 1, 0, now_ms);
	}

	const TelemetryCounters& CombatTelemetry::GetCounters() const
	{
		return counters_;
	}

	const CombatHistoryRing& CombatTelemetry::GetHistory() const
	{
		return history_;
	}

	std::string CombatTelemetry::ExportSummaryToString(int64_t now_ms) const
	{
		const int64_t elapsed_ms = (now_ms >= counters_.session_start_ms)
			? (now_ms - counters_.session_start_ms)
			: 0;
		char buf[512];
		std::snprintf(
			buf,
			sizeof(buf),
			"ElapsedMs=%lld\n"
			"DamageDealt=%llu\n"
			"DamageTaken=%llu\n"
			"SkillsExecuted=%u\n"
			"SkillsRejected=%u\n"
			"MonstersKilled=%u\n"
			"ExpGained=%llu\n"
			"ItemsLooted=%u\n"
			"ZenLooted=%llu\n"
			"PotionsUsed=%u\n"
			"BuffsCast=%u\n"
			"HuntStops=%u\n"
			"HeroDeaths=%u\n"
			"HistoryCount=%u\n"
			"HistoryTotal=%llu\n",
			static_cast<long long>(elapsed_ms),
			static_cast<unsigned long long>(counters_.damage_dealt),
			static_cast<unsigned long long>(counters_.damage_taken),
			static_cast<unsigned>(counters_.skills_executed),
			static_cast<unsigned>(counters_.skills_rejected),
			static_cast<unsigned>(counters_.monsters_killed),
			static_cast<unsigned long long>(counters_.exp_gained),
			static_cast<unsigned>(counters_.items_looted),
			static_cast<unsigned long long>(counters_.zen_looted),
			static_cast<unsigned>(counters_.potions_used),
			static_cast<unsigned>(counters_.buffs_cast),
			static_cast<unsigned>(counters_.hunt_stops),
			static_cast<unsigned>(counters_.hero_deaths),
			static_cast<unsigned>(history_.GetCount()),
			static_cast<unsigned long long>(history_.GetTotalPushed()));
		return std::string(buf);
	}

	bool CombatTelemetry::ExportSummaryToFile(const char* path, int64_t now_ms) const
	{
		if (path == nullptr || path[0] == '\0'
			|| platform::combat::CombatProfileStore::IsProtectedPath(path))
		{
			return false;
		}
		const std::string content = ExportSummaryToString(now_ms);
		const std::string tmp_path = std::string(path) + ".tmp";

		std::FILE* fp = std::fopen(tmp_path.c_str(), "wb");
		if (fp == nullptr)
		{
			return false;
		}
		const size_t written = std::fwrite(content.data(), 1, content.size(), fp);
		const int flush_rc = std::fflush(fp);
		const int close_rc = std::fclose(fp);
		if (written != content.size() || flush_rc != 0 || close_rc != 0)
		{
			std::remove(tmp_path.c_str());
			return false;
		}
		if (std::rename(tmp_path.c_str(), path) != 0)
		{
			std::remove(path);
			if (std::rename(tmp_path.c_str(), path) != 0)
			{
				std::remove(tmp_path.c_str());
				return false;
			}
		}
		return true;
	}
} // namespace telemetry
} // namespace platform

#pragma once

#include <cstdint>

namespace platform
{
namespace telemetry
{
	enum class TelemetryEventType : uint8_t
	{
		DamageDealt = 0,
		DamageTaken,
		SkillExecuted,
		SkillRejected,
		MonsterKilled,
		ItemLooted,
		ZenLooted,
		PotionUsed,
		BuffCast,
		HuntStopped,
		HeroDied
	};

	struct TelemetryEvent
	{
		TelemetryEventType type = TelemetryEventType::DamageDealt;
		int64_t timestamp_ms = 0;
		uint64_t value = 0;
		int32_t code = 0;
	};

	struct TelemetryCounters
	{
		uint64_t damage_dealt = 0;
		uint64_t damage_taken = 0;
		uint32_t skills_executed = 0;
		uint32_t skills_rejected = 0;
		uint32_t monsters_killed = 0;
		uint64_t exp_gained = 0;
		uint32_t items_looted = 0;
		uint64_t zen_looted = 0;
		uint32_t potions_used = 0;
		uint32_t buffs_cast = 0;
		uint32_t hunt_stops = 0;
		uint32_t hero_deaths = 0;
		int64_t session_start_ms = 0;
	};
} // namespace telemetry
} // namespace platform

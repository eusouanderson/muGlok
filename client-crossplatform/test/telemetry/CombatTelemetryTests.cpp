#include "Platform/Telemetry/CombatTelemetry.h"

#include <cstdio>
#include <cstring>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool cond, const char* label)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL: %s\n", label);
		}
	}

	using platform::telemetry::CombatHistoryRing;
	using platform::telemetry::CombatTelemetry;
	using platform::telemetry::kCombatHistoryCapacity;
	using platform::telemetry::TelemetryEvent;
	using platform::telemetry::TelemetryEventType;

	void TestRingBufferWrap()
	{
		CombatHistoryRing ring;
		for (uint64_t i = 0; i < 300; ++i)
		{
			TelemetryEvent e;
			e.type = TelemetryEventType::DamageDealt;
			e.value = i;
			ring.Push(e);
		}
		Check(ring.GetCount() == kCombatHistoryCapacity, "ring count capped at 256");
		Check(ring.GetTotalPushed() == 300, "ring tracks total pushed");

		TelemetryEvent oldest;
		Check(ring.GetAtOldest(0, &oldest) && oldest.value == 44, "oldest event after wrap is 44");
		TelemetryEvent newest;
		Check(ring.GetAtOldest(kCombatHistoryCapacity - 1, &newest) && newest.value == 299, "newest event is 299");
		Check(!ring.GetAtOldest(kCombatHistoryCapacity, &newest), "out-of-bounds read returns false");

		ring.Clear();
		Check(ring.GetCount() == 0 && ring.GetTotalPushed() == 0, "Clear resets ring");
	}

	void TestTelemetryCountersAndExport()
	{
		CombatTelemetry tel;
		tel.ResetSession(1000);
		tel.RecordDamageDealt(1200, 1100);
		tel.RecordDamageTaken(350, 1200);
		tel.RecordSkillExecuted(41, 1250);
		tel.RecordSkillRejected(5, 1300);
		tel.RecordMonsterKilled(900, 1400);
		tel.RecordItemLooted(7181, 1500);
		tel.RecordZenLooted(25000, 1600);
		tel.RecordPotionUsed(0, 1700);
		tel.RecordBuffCast(48, 1800);
		tel.RecordHuntStopped(3, 1900);
		tel.RecordHeroDied(2000);

		const auto& c = tel.GetCounters();
		Check(c.damage_dealt == 1200 && c.damage_taken == 350, "damage sums match");
		Check(c.skills_executed == 1 && c.skills_rejected == 1, "skill counts match");
		Check(c.monsters_killed == 1 && c.exp_gained == 900, "kill and exp match");
		Check(c.items_looted == 1 && c.zen_looted == 25000, "loot and zen match");
		Check(c.potions_used == 1 && c.buffs_cast == 1, "potion and buff match");
		Check(c.hunt_stops == 1 && c.hero_deaths == 1, "stop and death match");
		Check(tel.GetHistory().GetCount() == 11, "11 events stored in history");

		const std::string summary = tel.ExportSummaryToString(6000);
		Check(summary.find("ElapsedMs=5000") != std::string::npos, "summary contains elapsed ms");
		Check(summary.find("ZenLooted=25000") != std::string::npos, "summary contains zen looted");

		Check(!tel.ExportSummaryToFile("/tmp/client_runtime.ini", 6000), "refuses protected client_runtime.ini");

		const char* path = "/tmp/muglok-telemetry-test.txt";
		std::remove(path);
		Check(tel.ExportSummaryToFile(path, 6000), "atomic export succeeded");
		std::FILE* fp = std::fopen(path, "rb");
		Check(fp != nullptr, "exported file exists");
		if (fp != nullptr) std::fclose(fp);
		std::remove(path);
	}
} // namespace

int main()
{
	TestRingBufferWrap();
	TestTelemetryCountersAndExport();

	if (g_failures == 0)
	{
		std::printf("CombatTelemetryTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("CombatTelemetryTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

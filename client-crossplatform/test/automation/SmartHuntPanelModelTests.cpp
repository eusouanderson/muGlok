#include "Platform/Automation/SmartHuntPanelModel.h"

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

	using platform::automation::AutoPotionConfig;
	using platform::automation::SmartHuntConfig;
	using platform::automation::SmartHuntPanelModel;
	using platform::automation::SmartHuntPanelTab;
	using platform::automation::SmartHuntState;
	using platform::automation::SmartHuntStats;
	using platform::automation::SmartHuntStopReason;

	void TestLabelsVisibilityAndRealMetrics()
	{
		Check(std::strcmp(SmartHuntPanelModel::StateToShortLabel(SmartHuntState::Attacking), "ATTACKING") == 0, "Attacking label");
		Check(std::strcmp(SmartHuntPanelModel::StateToShortLabel(SmartHuntState::ReturningToAnchor), "LEASH") == 0, "Leash label");
		Check(std::strcmp(SmartHuntPanelModel::StopReasonToShortLabel(SmartHuntStopReason::EnteredSafeZone), "SAFE ZONE") == 0, "SafeZone stop label");
		Check(std::strcmp(SmartHuntPanelModel::StopReasonToShortLabel(SmartHuntStopReason::InventoryFull), "INV FULL") == 0, "InvFull stop label");

		SmartHuntPanelModel model;
		Check(!model.IsVisible(), "panel starts hidden");
		model.SetVisible(true);
		model.SetActiveTab(SmartHuntPanelTab::Survival);
		Check(model.IsVisible() && model.GetActiveTab() == SmartHuntPanelTab::Survival, "visibility and tab updated");

		SmartHuntConfig hcfg;
		hcfg.hunt_radius_tiles = 10.0f;
		AutoPotionConfig pcfg;
		pcfg.hp_threshold_percent = 65;
		pcfg.mp_threshold_percent = 30;
		SmartHuntStats stats;
		stats.kills = 12;
		stats.items_looted = 4;
		stats.zen_looted = 15000;
		stats.potions_used = 3;
		stats.active_time_ms = 85000; // 01:25

		const bool updated = model.UpdateFromRealState(
			SmartHuntState::Attacking, SmartHuntStopReason::None, hcfg, pcfg, stats, 1000, 500);
		Check(updated, "initial real state update applied");
		Check(std::strcmp(model.GetView().header_line, "HUNT: ATTACKING (01:25)") == 0, "header matches real state/time");
		Check(std::strcmp(model.GetView().stats_line, "K:12 I:4 Z:15000 P:3") == 0, "stats match real counters");
		Check(std::strcmp(model.GetView().status_line, "R:10t HP:65% MP:30%") == 0, "status matches real thresholds");

		const uint32_t rev1 = model.GetView().revision;
		// Throttled within 500ms
		Check(!model.UpdateFromRealState(SmartHuntState::Looting, SmartHuntStopReason::None, hcfg, pcfg, stats, 1200, 500),
			"throttled within 500ms");

		// Identical values after throttle do NOT bump revision
		Check(!model.UpdateFromRealState(SmartHuntState::Attacking, SmartHuntStopReason::None, hcfg, pcfg, stats, 1600, 500),
			"identical values skip revision bump");
		Check(model.GetView().revision == rev1, "revision unchanged");

		// Paused stop reason shown explicitly
		Check(model.UpdateFromRealState(SmartHuntState::PausedInterrupted, SmartHuntStopReason::EnteredSafeZone, hcfg, pcfg, stats, 2200, 500),
			"pause state updates view");
		Check(std::strcmp(model.GetView().status_line, "STOP: SAFE ZONE") == 0, "stop reason shown");
		Check(!model.GetView().hunt_active, "hunt_active false when paused");

		model.Reset();
		Check(!model.IsVisible() && model.GetView().revision == 0, "Reset clears view and revision");
	}
} // namespace

int main()
{
	TestLabelsVisibilityAndRealMetrics();

	if (g_failures == 0)
	{
		std::printf("SmartHuntPanelModelTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("SmartHuntPanelModelTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

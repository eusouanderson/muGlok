#pragma once

#include "Platform/Automation/AutoPotionController.h"
#include "Platform/Automation/SmartHuntTypes.h"

#include <cstdint>

namespace platform
{
namespace automation
{
	enum class SmartHuntPanelTab : uint8_t
	{
		General = 0,
		Combat,
		Survival,
		Loot,
		Monitor
	};

	struct SmartHuntPanelView
	{
		bool visible = false;
		bool hunt_active = false;
		SmartHuntPanelTab active_tab = SmartHuntPanelTab::Monitor;
		char header_line[48] = {};
		char stats_line[64] = {};
		char status_line[48] = {};
		uint32_t revision = 0;
	};

	class SmartHuntPanelModel
	{
	public:
		static const char* StateToShortLabel(SmartHuntState state);
		static const char* StopReasonToShortLabel(SmartHuntStopReason reason);

		void SetVisible(bool visible);
		bool IsVisible() const;

		void SetActiveTab(SmartHuntPanelTab tab);
		SmartHuntPanelTab GetActiveTab() const;

		bool UpdateFromRealState(
			SmartHuntState state,
			SmartHuntStopReason stop_reason,
			const SmartHuntConfig& hunt_cfg,
			const AutoPotionConfig& pot_cfg,
			const SmartHuntStats& stats,
			int64_t now_ms,
			int64_t min_interval_ms = 500);

		const SmartHuntPanelView& GetView() const;
		void Reset();

	private:
		SmartHuntPanelView view_;
		int64_t last_update_ms_ = 0;
		bool has_updated_ = false;
	};
} // namespace automation
} // namespace platform

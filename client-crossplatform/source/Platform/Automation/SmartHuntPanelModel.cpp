#include "Platform/Automation/SmartHuntPanelModel.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace platform
{
namespace automation
{
	const char* SmartHuntPanelModel::StateToShortLabel(SmartHuntState state)
	{
		switch (state)
		{
		case SmartHuntState::Idle: return "IDLE";
		case SmartHuntState::SearchingTarget: return "SEARCH";
		case SmartHuntState::MovingToTarget: return "MOVE";
		case SmartHuntState::Attacking: return "ATTACKING";
		case SmartHuntState::Looting: return "LOOT";
		case SmartHuntState::RecoveringSurvival: return "SURVIVAL";
		case SmartHuntState::ReturningToAnchor: return "LEASH";
		case SmartHuntState::ReturningToTown: return "TOWN";
		case SmartHuntState::PausedInterrupted: return "PAUSED";
		default: return "IDLE";
		}
	}

	const char* SmartHuntPanelModel::StopReasonToShortLabel(SmartHuntStopReason reason)
	{
		switch (reason)
		{
		case SmartHuntStopReason::None: return "NONE";
		case SmartHuntStopReason::UserStopped: return "STOPPED";
		case SmartHuntStopReason::ManualInput: return "MANUAL";
		case SmartHuntStopReason::HeroDied: return "DEAD";
		case SmartHuntStopReason::MapChanged: return "MAP CHG";
		case SmartHuntStopReason::EnteredSafeZone: return "SAFE ZONE";
		case SmartHuntStopReason::OutOfPotions: return "NO POT";
		case SmartHuntStopReason::InventoryFull: return "INV FULL";
		case SmartHuntStopReason::ReturningToTownRequested: return "RETURN";
		case SmartHuntStopReason::NoValidSkill: return "NO SKILL";
		default: return "NONE";
		}
	}

	void SmartHuntPanelModel::SetVisible(bool visible)
	{
		if (view_.visible != visible)
		{
			view_.visible = visible;
			++view_.revision;
		}
	}

	bool SmartHuntPanelModel::IsVisible() const
	{
		return view_.visible;
	}

	void SmartHuntPanelModel::SetActiveTab(SmartHuntPanelTab tab)
	{
		if (view_.active_tab != tab)
		{
			view_.active_tab = tab;
			++view_.revision;
		}
	}

	SmartHuntPanelTab SmartHuntPanelModel::GetActiveTab() const
	{
		return view_.active_tab;
	}

	bool SmartHuntPanelModel::UpdateFromRealState(
		SmartHuntState state,
		SmartHuntStopReason stop_reason,
		const SmartHuntConfig& hunt_cfg,
		const AutoPotionConfig& pot_cfg,
		const SmartHuntStats& stats,
		int64_t now_ms,
		int64_t min_interval_ms)
	{
		if (has_updated_
			&& min_interval_ms > 0
			&& now_ms >= last_update_ms_
			&& (now_ms - last_update_ms_) < min_interval_ms)
		{
			return false;
		}
		last_update_ms_ = now_ms;
		has_updated_ = true;

		SmartHuntPanelView next = view_;
		next.hunt_active = (state != SmartHuntState::Idle
			&& state != SmartHuntState::PausedInterrupted);

		const int64_t total_sec = stats.active_time_ms > 0 ? (stats.active_time_ms / 1000) : 0;
		const unsigned mins = static_cast<unsigned>((total_sec / 60) % 100);
		const unsigned secs = static_cast<unsigned>(total_sec % 60);
		std::snprintf(
			next.header_line,
			sizeof(next.header_line),
			"HUNT: %s (%02u:%02u)",
			StateToShortLabel(state),
			mins,
			secs);

		std::snprintf(
			next.stats_line,
			sizeof(next.stats_line),
			"K:%u I:%u Z:%llu P:%u",
			static_cast<unsigned>(stats.kills),
			static_cast<unsigned>(stats.items_looted),
			static_cast<unsigned long long>(stats.zen_looted),
			static_cast<unsigned>(stats.potions_used));

		if (stop_reason != SmartHuntStopReason::None && !next.hunt_active)
		{
			std::snprintf(
				next.status_line,
				sizeof(next.status_line),
				"STOP: %s",
				StopReasonToShortLabel(stop_reason));
		}
		else
		{
			const int radius_int = static_cast<int>(std::lround(hunt_cfg.hunt_radius_tiles));
			std::snprintf(
				next.status_line,
				sizeof(next.status_line),
				"R:%dt HP:%d%% MP:%d%%",
				radius_int,
				static_cast<int>(pot_cfg.hp_threshold_percent),
				static_cast<int>(pot_cfg.mp_threshold_percent));
		}

		const bool changed = (next.hunt_active != view_.hunt_active)
			|| (std::strcmp(next.header_line, view_.header_line) != 0)
			|| (std::strcmp(next.stats_line, view_.stats_line) != 0)
			|| (std::strcmp(next.status_line, view_.status_line) != 0);

		if (changed)
		{
			next.revision = view_.revision + 1;
			view_ = next;
			return true;
		}
		return false;
	}

	const SmartHuntPanelView& SmartHuntPanelModel::GetView() const
	{
		return view_;
	}

	void SmartHuntPanelModel::Reset()
	{
		view_ = SmartHuntPanelView{};
		last_update_ms_ = 0;
		has_updated_ = false;
	}
} // namespace automation
} // namespace platform

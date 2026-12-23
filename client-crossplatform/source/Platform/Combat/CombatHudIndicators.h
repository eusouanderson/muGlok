#pragma once

#include "Platform/Combat/CombatTypes.h"

#include <cstdint>

namespace platform
{
namespace combat
{
	struct CombatHudSnapshot
	{
		bool has_target = false;
		bool target_locked = false;
		char target_name[32] = {};
		float target_distance_tiles = 0.0f;
		int32_t skill_cooldown_ms[4] = { 0, 0, 0, 0 };
		int32_t active_buff_count = 0;
		int32_t active_debuff_count = 0;
		bool hero_stunned = false;
		bool hero_sleeping = false;
		SkillCastStatus last_cast_status = SkillCastStatus::Ready;
		CombatMode active_mode = CombatMode::PvE;
		int32_t combo_step_index = 0;
		int32_t combo_length = 0;
	};

	struct CombatHudFormattedView
	{
		bool has_banner = false;
		char target_line[64] = {};
		char buff_line[32] = {};
		char status_line[32] = {};
		char skill_cd_labels[4][8] = {};
		uint32_t revision = 0;
	};

	class CombatHudIndicators
	{
	public:
		static const char* FormatCastStatusShort(SkillCastStatus status);

		bool Update(
			const CombatHudSnapshot& snap,
			int64_t now_ms,
			int64_t min_interval_ms = 120);

		const CombatHudFormattedView& GetView() const;
		void Reset();

	private:
		CombatHudFormattedView view_;
		int64_t last_update_ms_ = 0;
		bool has_updated_ = false;
	};
} // namespace combat
} // namespace platform

#include "Platform/Combat/CombatHudIndicators.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace platform
{
namespace combat
{
	namespace
	{
		int32_t CooldownSecondsCeil(int32_t ms)
		{
			if (ms <= 0)
			{
				return 0;
			}
			const int32_t sec = (ms + 999) / 1000;
			return sec > 99 ? 99 : sec;
		}
	} // namespace

	const char* CombatHudIndicators::FormatCastStatusShort(SkillCastStatus status)
	{
		switch (status)
		{
		case SkillCastStatus::Ready: return "";
		case SkillCastStatus::InvalidSkill: return "NO SKILL";
		case SkillCastStatus::HeroDead: return "DEAD";
		case SkillCastStatus::Incapacitated: return "STUN";
		case SkillCastStatus::SafeZoneBlocked: return "SAFE";
		case SkillCastStatus::OnCooldown: return "CD";
		case SkillCastStatus::NoMana: return "NO MP";
		case SkillCastStatus::NoStamina: return "NO AG";
		case SkillCastStatus::MissingWeapon: return "WEAPON";
		case SkillCastStatus::MissingAmmo: return "AMMO";
		case SkillCastStatus::RequirementsNotMet: return "REQ";
		case SkillCastStatus::ConditionBlocked: return "BLOCK";
		case SkillCastStatus::InvalidTarget: return "TARGET";
		case SkillCastStatus::OutOfRange: return "RANGE";
		default: return "";
		}
	}

	bool CombatHudIndicators::Update(
		const CombatHudSnapshot& snap,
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

		CombatHudFormattedView next;
		next.revision = view_.revision;

		// Target line
		if (snap.has_target)
		{
			const int dist_int = snap.target_distance_tiles > 0.0f
				? static_cast<int>(std::lround(snap.target_distance_tiles))
				: 0;
			const char* name = (snap.target_name[0] != '\0') ? snap.target_name : "Target";
			if (snap.target_locked)
			{
				std::snprintf(next.target_line, sizeof(next.target_line), "[LOCK] %.24s (%dt)", name, dist_int);
			}
			else
			{
				std::snprintf(next.target_line, sizeof(next.target_line), "%.28s (%dt)", name, dist_int);
			}
		}

		// Buff/debuff counts (NO fabricated durations!)
		const int32_t buffs = snap.active_buff_count > 0 ? snap.active_buff_count : 0;
		const int32_t debuffs = snap.active_debuff_count > 0 ? snap.active_debuff_count : 0;
		if (snap.hero_stunned)
		{
			std::snprintf(next.buff_line, sizeof(next.buff_line), "B:%d STUN", buffs);
		}
		else if (snap.hero_sleeping)
		{
			std::snprintf(next.buff_line, sizeof(next.buff_line), "B:%d SLEEP", buffs);
		}
		else if (buffs > 0 || debuffs > 0)
		{
			std::snprintf(next.buff_line, sizeof(next.buff_line), "B:%d D:%d", buffs, debuffs);
		}

		// Status / combo line
		const char* status_short = FormatCastStatusShort(snap.last_cast_status);
		if (status_short[0] != '\0')
		{
			std::snprintf(next.status_line, sizeof(next.status_line), "%s", status_short);
		}
		else if (snap.combo_length > 0 && snap.combo_step_index >= 0)
		{
			const int step = snap.combo_step_index + 1 <= snap.combo_length
				? (snap.combo_step_index + 1)
				: snap.combo_length;
			std::snprintf(next.status_line, sizeof(next.status_line), "COMBO %d/%d", step, snap.combo_length);
		}

		// Real skill cooldown labels (seconds rounded up)
		for (int i = 0; i < 4; ++i)
		{
			const int32_t sec = CooldownSecondsCeil(snap.skill_cooldown_ms[i]);
			if (sec > 0)
			{
				const unsigned sec_bounded = sec > 99 ? 99u : static_cast<unsigned>(sec);
				std::snprintf(next.skill_cd_labels[i], sizeof(next.skill_cd_labels[i]), "%us", sec_bounded);
			}
		}

		next.has_banner = (next.target_line[0] != '\0')
			|| (next.buff_line[0] != '\0')
			|| (next.status_line[0] != '\0');

		bool changed = (next.has_banner != view_.has_banner)
			|| (std::strcmp(next.target_line, view_.target_line) != 0)
			|| (std::strcmp(next.buff_line, view_.buff_line) != 0)
			|| (std::strcmp(next.status_line, view_.status_line) != 0);
		for (int i = 0; i < 4 && !changed; ++i)
		{
			changed = (std::strcmp(next.skill_cd_labels[i], view_.skill_cd_labels[i]) != 0);
		}

		if (changed)
		{
			next.revision = view_.revision + 1;
			view_ = next;
			return true;
		}
		return false;
	}

	const CombatHudFormattedView& CombatHudIndicators::GetView() const
	{
		return view_;
	}

	void CombatHudIndicators::Reset()
	{
		view_ = CombatHudFormattedView{};
		last_update_ms_ = 0;
		has_updated_ = false;
	}
} // namespace combat
} // namespace platform

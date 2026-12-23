#include "Platform/Combat/CombatHudIndicators.h"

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

	using platform::combat::CombatHudFormattedView;
	using platform::combat::CombatHudIndicators;
	using platform::combat::CombatHudSnapshot;
	using platform::combat::SkillCastStatus;

	void TestAllStatusLabels()
	{
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::Ready), "") == 0, "Ready label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::InvalidSkill), "NO SKILL") == 0, "InvalidSkill label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::HeroDead), "DEAD") == 0, "HeroDead label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::Incapacitated), "STUN") == 0, "Incapacitated label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::SafeZoneBlocked), "SAFE") == 0, "SafeZoneBlocked label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::OnCooldown), "CD") == 0, "OnCooldown label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::NoMana), "NO MP") == 0, "NoMana label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::NoStamina), "NO AG") == 0, "NoStamina label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::MissingWeapon), "WEAPON") == 0, "MissingWeapon label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::MissingAmmo), "AMMO") == 0, "MissingAmmo label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::RequirementsNotMet), "REQ") == 0, "RequirementsNotMet label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::ConditionBlocked), "BLOCK") == 0, "ConditionBlocked label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::InvalidTarget), "TARGET") == 0, "InvalidTarget label");
		Check(std::strcmp(CombatHudIndicators::FormatCastStatusShort(SkillCastStatus::OutOfRange), "RANGE") == 0, "OutOfRange label");
	}

	void TestQuantizationThrottleAndCooldowns()
	{
		CombatHudIndicators ind;
		CombatHudSnapshot idle;
		Check(!ind.Update(idle, 1000, 120), "idle snapshot produces no banner change");
		Check(!ind.GetView().has_banner, "banner hidden when idle");

		CombatHudSnapshot s;
		s.has_target = true;
		s.target_locked = true;
		std::strncpy(s.target_name, "Budge Dragon", sizeof(s.target_name) - 1);
		s.target_distance_tiles = 3.2f;
		s.active_buff_count = 2;
		s.active_debuff_count = 1;
		s.skill_cooldown_ms[0] = 0;
		s.skill_cooldown_ms[1] = 1;     // ceil -> 1s
		s.skill_cooldown_ms[2] = 1500;  // ceil -> 2s
		s.skill_cooldown_ms[3] = 120000;// clamped 99s
		s.combo_step_index = 1;
		s.combo_length = 3;

		// Blocked by throttle (1000 -> 1050 < 120ms)
		Check(!ind.Update(s, 1050, 120), "throttled within 120ms");

		// Passes throttle
		Check(ind.Update(s, 1150, 120), "update accepted after throttle");
		const CombatHudFormattedView& v = ind.GetView();
		Check(v.has_banner, "banner visible");
		Check(v.revision == 1, "revision incremented to 1");
		Check(std::strcmp(v.target_line, "[LOCK] Budge Dragon (3t)") == 0, "formatted locked target line");
		Check(std::strcmp(v.buff_line, "B:2 D:1") == 0, "formatted buff/debuff count without fake timers");
		Check(std::strcmp(v.status_line, "COMBO 2/3") == 0, "formatted combo progress");
		Check(std::strcmp(v.skill_cd_labels[0], "") == 0, "0ms -> empty label");
		Check(std::strcmp(v.skill_cd_labels[1], "1s") == 0, "1ms -> 1s ceil");
		Check(std::strcmp(v.skill_cd_labels[2], "2s") == 0, "1500ms -> 2s ceil");
		Check(std::strcmp(v.skill_cd_labels[3], "99s") == 0, "120000ms -> 99s clamp");

		// Tiny distance change that rounds to same integer (3.2 -> 3.4) does NOT bump revision
		s.target_distance_tiles = 3.4f;
		Check(!ind.Update(s, 1300, 120), "quantized identical view skips revision bump");
		Check(ind.GetView().revision == 1, "revision stayed 1");

		// Stun overrides buff_line
		s.hero_stunned = true;
		s.last_cast_status = SkillCastStatus::Incapacitated;
		Check(ind.Update(s, 1500, 120), "stun triggers view update");
		Check(std::strcmp(ind.GetView().buff_line, "B:2 STUN") == 0, "STUN shown");
		Check(std::strcmp(ind.GetView().status_line, "STUN") == 0, "STUN status shown");
		Check(ind.GetView().revision == 2, "revision incremented to 2");

		// Reset clears everything
		ind.Reset();
		Check(!ind.GetView().has_banner && ind.GetView().revision == 0, "Reset clears view and revision");
	}
} // namespace

int main()
{
	TestAllStatusLabels();
	TestQuantizationThrottleAndCooldowns();

	if (g_failures == 0)
	{
		std::printf("CombatHudIndicatorsTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("CombatHudIndicatorsTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

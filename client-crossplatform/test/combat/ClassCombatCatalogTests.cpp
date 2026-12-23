#include "Platform/Combat/ClassCombatCatalog.h"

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

	using platform::combat::BaseClassId;
	using platform::combat::ClassCombatCatalog;
	using platform::combat::ClassCombatSpec;
	using platform::combat::CombatMode;
	using platform::combat::CombatProfile;

	struct LearnedSet
	{
		int32_t ids[6];
		size_t count;
	};

	bool HasSkill(void* ctx, int32_t skill_id)
	{
		auto* s = static_cast<LearnedSet*>(ctx);
		for (size_t i = 0; i < s->count; ++i)
		{
			if (s->ids[i] == skill_id) return true;
		}
		return false;
	}

	void TestAll16ClassesMetadata()
	{
		for (uint8_t i = 0; i < 16; ++i)
		{
			const ClassCombatSpec* spec = ClassCombatCatalog::FindByRawIndex(i);
			Check(spec != nullptr, "FindByRawIndex valid for 0..15");
			Check(spec->code != nullptr && spec->code[0] != '\0', "class code non-empty");
			Check(spec->available_on_android == (i < 7), "Android availability strictly 0..6");
			Check(spec->primary_pve_skills[0] > 0, "primary PvE skill is positive real ID");
			Check(spec->fallback_skill_id > 0, "fallback skill is positive real ID");
		}
		Check(ClassCombatCatalog::FindByRawIndex(16) == nullptr, "out-of-range class returns null");
		Check(ClassCombatCatalog::GetSpec(BaseClassId::FairyElf).uses_ammo, "Elf uses ammo");
		Check(!ClassCombatCatalog::GetSpec(BaseClassId::DarkKnight).uses_ammo, "DK does not use ammo");
		Check(ClassCombatCatalog::GetSpec(BaseClassId::DarkLord).uses_charisma, "DL uses charisma");
		Check(!ClassCombatCatalog::GetSpec(BaseClassId::RageFighter).uses_charisma, "RF does not use charisma");
	}

	void TestLearnedSkillFilteringAndProfiles()
	{
		LearnedSet dk_skills = { { 19, 41, 43 }, 3 };
		const CombatProfile dk_pvp = ClassCombatCatalog::BuildRecommendedProfile(
			BaseClassId::DarkKnight, CombatMode::PvP, HasSkill, &dk_skills);
		Check(dk_pvp.quick_skill_ids[0] == 19 && dk_pvp.quick_skill_ids[1] == 41 && dk_pvp.quick_skill_ids[2] == 43,
			"DK PvP profile keeps learned skills");
		Check(dk_pvp.quick_skill_ids[3] == -1, "unlearned skill 232 excluded");
		Check(dk_pvp.combo.length == 3 && dk_pvp.combo.skill_ids[2] == 43, "DK combo built from learned skills");
		Check(!dk_pvp.auto_target_enabled, "PvP defaults auto-target off");

		LearnedSet dw_skills = { { 9 }, 1 };
		const CombatProfile dw_pve = ClassCombatCatalog::BuildRecommendedProfile(
			BaseClassId::DarkWizard, CombatMode::PvE, HasSkill, &dw_skills);
		Check(dw_pve.quick_skill_ids[0] == 9 && dw_pve.quick_skill_ids[1] == -1,
			"DW PvE profile only recommends learned Evil Spirit");
		Check(dw_pve.auto_target_enabled, "PvE defaults auto-target on");
	}
} // namespace

int main()
{
	TestAll16ClassesMetadata();
	TestLearnedSkillFilteringAndProfiles();

	if (g_failures == 0)
	{
		std::printf("ClassCombatCatalogTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("ClassCombatCatalogTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

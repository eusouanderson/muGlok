#pragma once

#include "Platform/Combat/CombatProfileStore.h"

#include <cstddef>
#include <cstdint>

namespace platform
{
namespace combat
{
	constexpr size_t kTotalCharacterClasses = 16;

	enum class BaseClassId : uint8_t
	{
		DarkWizard = 0,
		DarkKnight = 1,
		FairyElf = 2,
		MagicGladiator = 3,
		DarkLord = 4,
		Summoner = 5,
		RageFighter = 6,
		GrowLancer = 7,
		RuneWizard = 8,
		Slayer = 9,
		GunCrusher = 10,
		WhiteWizard = 11,
		MageLemuria = 12,
		IllusionKnight = 13,
		Alchemist = 14,
		Crusader = 15
	};

	enum class CombatArchetype : uint8_t
	{
		Melee = 0,
		Ranged,
		Magic,
		Hybrid,
		Support
	};

	struct ClassCombatSpec
	{
		BaseClassId class_id;
		const char* code;
		CombatArchetype archetype;
		bool available_on_android;
		bool uses_ammo;
		bool uses_charisma;
		bool auto_hunt_compatible;
		int32_t primary_pve_skills[4];
		int32_t primary_pvp_skills[4];
		int32_t buff_skills[4];
		int32_t combo_pvp_skills[3];
		size_t combo_length;
		int32_t fallback_skill_id;
	};

	using HasLearnedSkillFn = bool (*)(void* ctx, int32_t skill_id);

	class ClassCombatCatalog
	{
	public:
		static const ClassCombatSpec& GetSpec(BaseClassId id);
		static const ClassCombatSpec* FindByRawIndex(uint8_t base_class_index);

		static size_t FilterLearnedSkills(
			const int32_t* candidates,
			size_t count,
			HasLearnedSkillFn has_skill,
			void* ctx,
			int32_t* out_skills,
			size_t max_out);

		static CombatProfile BuildRecommendedProfile(
			BaseClassId id,
			CombatMode mode,
			HasLearnedSkillFn has_skill,
			void* ctx);
	};
} // namespace combat
} // namespace platform

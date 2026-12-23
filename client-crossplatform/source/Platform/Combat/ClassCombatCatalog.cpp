#include "Platform/Combat/ClassCombatCatalog.h"

namespace platform
{
namespace combat
{
	namespace
	{
		// Strictly aligned with docs/SKILLS_16_CLASSES_MAP.md (zero fabricated skill IDs).
		constexpr ClassCombatSpec kClassCatalog[kTotalCharacterClasses] = {
			// #1 Dark Wizard (0)
			{ BaseClassId::DarkWizard, "DW", CombatArchetype::Magic, true, false, false, true,
				{ 9, 39, 38, 10 }, { 39, 13, 40, 6 }, { 16, 233, -1, -1 }, { -1, -1, -1 }, 0, 17 },
			// #2 Dark Knight (1)
			{ BaseClassId::DarkKnight, "DK", CombatArchetype::Melee, true, false, false, true,
				{ 41, 42, 232, 43 }, { 19, 41, 43, 232 }, { 48, 18, -1, -1 }, { 19, 41, 43 }, 3, 19 },
			// #3 Fairy Elf (2)
			{ BaseClassId::FairyElf, "ELF", CombatArchetype::Ranged, true, true, false, true,
				{ 235, 24, 52, 51 }, { 51, 52, 235, 24 }, { 27, 28, 77, 26 }, { -1, -1, -1 }, 0, 24 },
			// #4 Magic Gladiator (3)
			{ BaseClassId::MagicGladiator, "MG", CombatArchetype::Hybrid, true, false, false, true,
				{ 9, 237, 236, 41 }, { 236, 55, 56, 237 }, { 18, -1, -1, -1 }, { -1, -1, -1 }, 0, 17 },
			// #5 Dark Lord (4)
			{ BaseClassId::DarkLord, "DL", CombatArchetype::Hybrid, true, false, true, true,
				{ 78, 238, 61, 65 }, { 78, 61, 62, 65 }, { 64, 18, -1, -1 }, { -1, -1, -1 }, 0, 66 },
			// #6 Summoner (5)
			{ BaseClassId::Summoner, "SUM", CombatArchetype::Magic, true, false, false, true,
				{ 230, 215, 214, 223 }, { 215, 214, 219, 230 }, { 218, 217, 221, 222 }, { -1, -1, -1 }, 0, 11 },
			// #7 Rage Fighter (6)
			{ BaseClassId::RageFighter, "RF", CombatArchetype::Melee, true, false, false, true,
				{ 264, 263, 262, 270 }, { 262, 265, 263, 260 }, { 266, 267, 268, -1 }, { -1, -1, -1 }, 0, 260 },
			// #8 Grow Lancer (7) — PC only until TASK-184 Android activation
			{ BaseClassId::GrowLancer, "GL", CombatArchetype::Melee, false, false, false, true,
				{ 41, 42, 232, 47 }, { 47, 232, 265, 43 }, { 48, 266, 267, 268 }, { -1, -1, -1 }, 0, 19 },
			// #9 Rune Wizard (8)
			{ BaseClassId::RuneWizard, "RW", CombatArchetype::Magic, false, false, false, true,
				{ 9, 39, 230, 237 }, { 39, 215, 230, 6 }, { 16, 233, 18, -1 }, { -1, -1, -1 }, 0, 17 },
			// #10 Slayer (9)
			{ BaseClassId::Slayer, "SL", CombatArchetype::Melee, false, false, false, true,
				{ 41, 232, 262, 263 }, { 262, 263, 232, 43 }, { 266, 218, -1, -1 }, { -1, -1, -1 }, 0, 19 },
			// #11 Gun Crusher (10)
			{ BaseClassId::GunCrusher, "GC", CombatArchetype::Ranged, false, false, false, true,
				{ 235, 78, 238, 237 }, { 78, 51, 235, 61 }, { -1, -1, -1, -1 }, { -1, -1, -1 }, 0, 24 },
			// #12 White Wizard (11)
			{ BaseClassId::WhiteWizard, "WW", CombatArchetype::Support, false, false, false, true,
				{ 10, 14, 13, 40 }, { 13, 40, 219, 6 }, { 16, 233, 27, 28 }, { -1, -1, -1 }, 0, 17 },
			// #13 Mage / Lemuria (12)
			{ BaseClassId::MageLemuria, "LM", CombatArchetype::Magic, false, false, false, true,
				{ 9, 39, 230, 237 }, { 39, 215, 230, 6 }, { 16, 233, 26, 234 }, { -1, -1, -1 }, 0, 17 },
			// #14 Illusion Knight (13)
			{ BaseClassId::IllusionKnight, "IK", CombatArchetype::Melee, false, false, false, true,
				{ 41, 232, 262, 265 }, { 262, 265, 263, 232 }, { 266, -1, -1, -1 }, { -1, -1, -1 }, 0, 19 },
			// #15 Alchemist (14)
			{ BaseClassId::Alchemist, "AL", CombatArchetype::Support, false, false, false, true,
				{ 38, 10, 14, 214 }, { 214, 219, 221, 222 }, { 217, 218, 27, 28 }, { -1, -1, -1 }, 0, 17 },
			// #16 Crusader (15)
			{ BaseClassId::Crusader, "CR", CombatArchetype::Hybrid, false, false, false, true,
				{ 41, 42, 232, 264 }, { 264, 61, 65, 232 }, { 48, 267, 268, 27 }, { -1, -1, -1 }, 0, 19 }
		};

		bool IsPvpStyleMode(CombatMode mode)
		{
			return mode == CombatMode::PvP
				|| mode == CombatMode::Arena
				|| mode == CombatMode::GuildWar
				|| mode == CombatMode::CastleSiege;
		}
	} // namespace

	const ClassCombatSpec& ClassCombatCatalog::GetSpec(BaseClassId id)
	{
		const size_t idx = static_cast<size_t>(id);
		return kClassCatalog[idx < kTotalCharacterClasses ? idx : 0];
	}

	const ClassCombatSpec* ClassCombatCatalog::FindByRawIndex(uint8_t base_class_index)
	{
		if (base_class_index >= kTotalCharacterClasses)
		{
			return nullptr;
		}
		return &kClassCatalog[base_class_index];
	}

	size_t ClassCombatCatalog::FilterLearnedSkills(
		const int32_t* candidates,
		size_t count,
		HasLearnedSkillFn has_skill,
		void* ctx,
		int32_t* out_skills,
		size_t max_out)
	{
		if (candidates == nullptr || out_skills == nullptr || max_out == 0)
		{
			return 0;
		}
		size_t written = 0;
		for (size_t i = 0; i < count && written < max_out; ++i)
		{
			const int32_t skill_id = candidates[i];
			if (skill_id < 0)
			{
				continue;
			}
			if (has_skill == nullptr || has_skill(ctx, skill_id))
			{
				out_skills[written++] = skill_id;
			}
		}
		return written;
	}

	CombatProfile ClassCombatCatalog::BuildRecommendedProfile(
		BaseClassId id,
		CombatMode mode,
		HasLearnedSkillFn has_skill,
		void* ctx)
	{
		const ClassCombatSpec& spec = GetSpec(id);
		CombatProfile profile;
		profile.mode = mode;

		const bool is_pvp = IsPvpStyleMode(mode);
		const int32_t* src = is_pvp ? spec.primary_pvp_skills : spec.primary_pve_skills;
		FilterLearnedSkills(src, 4, has_skill, ctx, profile.quick_skill_ids, kProfileQuickSkillCount);

		profile.auto_target_enabled = !is_pvp;
		profile.lock_manual_target = true;
		profile.scan_range_tiles = is_pvp ? 8.0f : 12.0f;

		if (spec.combo_length > 0)
		{
			int32_t learned_combo[kMaxComboSequenceLength] = { -1, -1, -1 };
			const size_t combo_n = FilterLearnedSkills(
				spec.combo_pvp_skills,
				spec.combo_length,
				has_skill,
				ctx,
				learned_combo,
				kMaxComboSequenceLength);
			for (size_t i = 0; i < combo_n; ++i)
			{
				profile.combo.skill_ids[i] = learned_combo[i];
			}
			profile.combo.length = combo_n;
		}

		return profile;
	}
} // namespace combat
} // namespace platform

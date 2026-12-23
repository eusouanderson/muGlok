#pragma once

#include <cstdint>

namespace platform
{
namespace combat
{
	constexpr float kTerrainScale = 100.0f;

	enum class CombatMode : uint8_t
	{
		PvE = 0,
		PvP,
		Arena,
		GuildWar,
		CastleSiege,
		BossHunt
	};

	enum class EntityKind : uint8_t
	{
		Unknown = 0,
		Monster,
		Player,
		Npc
	};

	struct CombatEntitySnapshot
	{
		int32_t index = -1;
		EntityKind kind = EntityKind::Unknown;
		float world_x = 0.0f;
		float world_y = 0.0f;
		bool live = false;
		bool visible = false;
		bool in_safe_zone = false;
		bool is_boss = false;
		bool is_party_member = false;
		bool is_guild_ally = false;
		int32_t hp = 0;
		int32_t max_hp = 0;
	};

	struct HeroCombatSnapshot
	{
		int32_t index = -1;
		float world_x = 0.0f;
		float world_y = 0.0f;
		bool live = true;
		bool in_safe_zone = false;
		bool stunned = false;
		bool sleeping = false;
		bool has_dark_horse = false;
		int32_t mana = 0;
		int32_t stamina = 0;
		int32_t strength = 0;
		int32_t dexterity = 0;
		int32_t vitality = 0;
		int32_t energy = 0;
		int32_t charisma = 0;
		int32_t level = 1;
		bool weapon_compatible = true;
		bool has_required_ammo = true;
	};

	struct SkillSpecSnapshot
	{
		int32_t skill_id = -1;
		float base_range_tiles = 0.0f;
		int32_t mana_cost = 0;
		int32_t stamina_cost = 0;
		int32_t delay_remaining_ms = 0;
		bool is_hostile = true;
		bool requires_target = true;
		bool allow_in_safe_zone = false;
		bool requires_weapon = false;
		bool requires_ammo = false;
		int32_t req_strength = 0;
		int32_t req_dexterity = 0;
		int32_t req_vitality = 0;
		int32_t req_energy = 0;
		int32_t req_charisma = 0;
		int32_t req_level = 1;
		bool check_charisma = false;
		bool condition_ok = true;
	};

	enum class SkillCastStatus : uint8_t
	{
		Ready = 0,
		InvalidSkill,
		HeroDead,
		Incapacitated,
		SafeZoneBlocked,
		OnCooldown,
		NoMana,
		NoStamina,
		MissingWeapon,
		MissingAmmo,
		RequirementsNotMet,
		ConditionBlocked,
		InvalidTarget,
		OutOfRange
	};

	struct SkillCastDecision
	{
		SkillCastStatus status = SkillCastStatus::InvalidSkill;
		float effective_range_tiles = 0.0f;
		float target_distance_tiles = 0.0f;

		bool CanCast() const
		{
			return status == SkillCastStatus::Ready;
		}
	};

	struct QueuedSkillCommand
	{
		int32_t skill_id = -1;
		int32_t target_index = -1;
		int64_t enqueued_at_ms = 0;
		bool active = false;
	};
} // namespace combat
} // namespace platform

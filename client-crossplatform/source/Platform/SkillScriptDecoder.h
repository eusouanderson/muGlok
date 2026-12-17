#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace muglok
{
	constexpr std::size_t kSkillRecordSizeSeason6 = 88;
	constexpr std::uint8_t kSkillBuxKey[3] = { 0xFC, 0xCF, 0xAB };

	inline void BuxConvertSkillRecord(std::uint8_t* data, std::size_t size)
	{
		if (data == nullptr)
		{
			return;
		}
		for (std::size_t i = 0; i < size; ++i)
		{
			data[i] ^= kSkillBuxKey[i % 3];
		}
	}

	inline bool IsValidAsciiSkillName(const std::uint8_t* name32)
	{
		if (name32 == nullptr)
		{
			return false;
		}
		std::size_t len = 0;
		bool foundNull = false;
		for (std::size_t i = 0; i < 32; ++i)
		{
			const std::uint8_t ch = name32[i];
			if (ch == 0)
			{
				foundNull = true;
				break;
			}
			if (ch < 0x20 || ch > 0x7E)
			{
				return false;
			}
			++len;
		}
		return foundNull && len >= 2;
	}

	// Season 6 Ep3 Skill_eng.bmd has 650 x 88 = 57,200 payload bytes, which is also
	// divisible by 80 (715 x 80 = 57,200). Always probe record #1 (e.g. "Poison")
	// at offset 88 before falling back to legacyStructSize (80).
	inline std::size_t DetectSkillRecordSize(
		const std::uint8_t* payload,
		std::size_t payloadSize,
		std::size_t legacyStructSize)
	{
		if (payload == nullptr || payloadSize == 0)
		{
			return 0;
		}

		if (payloadSize >= (2 * kSkillRecordSizeSeason6) && (payloadSize % kSkillRecordSizeSeason6) == 0)
		{
			std::uint8_t probeName[32];
			std::memcpy(probeName, payload + kSkillRecordSizeSeason6, sizeof(probeName));
			BuxConvertSkillRecord(probeName, sizeof(probeName));
			if (IsValidAsciiSkillName(probeName))
			{
				return kSkillRecordSizeSeason6;
			}
		}

		if (legacyStructSize > 0 && payloadSize >= legacyStructSize && (payloadSize % legacyStructSize) == 0)
		{
			if (payloadSize >= (2 * legacyStructSize))
			{
				std::uint8_t probeName[32];
				std::memcpy(probeName, payload + legacyStructSize, sizeof(probeName));
				BuxConvertSkillRecord(probeName, sizeof(probeName));
				if (IsValidAsciiSkillName(probeName))
				{
					return legacyStructSize;
				}
			}
			return legacyStructSize;
		}

		if (payloadSize >= kSkillRecordSizeSeason6 && (payloadSize % kSkillRecordSizeSeason6) == 0)
		{
			return kSkillRecordSizeSeason6;
		}

		return 0;
	}

	template <typename TSkillAttr>
	inline void DecodeSeason6SkillRecord88(const std::uint8_t* raw88, TSkillAttr& dst)
	{
		std::memset(&dst, 0, sizeof(TSkillAttr));
		if (raw88 == nullptr)
		{
			return;
		}

		std::memcpy(dst.Name, raw88, 32);
		dst.Name[31] = '\0';
		dst.Level = raw88[32];
		std::memcpy(&dst.Damage, raw88 + 34, sizeof(std::uint16_t));
		std::memcpy(&dst.Mana, raw88 + 36, sizeof(std::uint16_t));
		std::memcpy(&dst.AbilityGuage, raw88 + 38, sizeof(std::uint16_t));
		dst.Distance = raw88[40];
		std::memcpy(&dst.Delay, raw88 + 44, sizeof(std::int32_t));
		std::memcpy(&dst.Energy, raw88 + 48, sizeof(std::int32_t));
		std::memcpy(&dst.Charisma, raw88 + 52, sizeof(std::uint16_t));
		dst.MasteryType = raw88[54];
		dst.SkillUseType = raw88[55];

		std::uint32_t brand = 0;
		std::memcpy(&brand, raw88 + 56, sizeof(std::uint32_t));
		dst.SkillBrand = static_cast<std::uint8_t>(brand <= 0xFFu ? brand : 0u);

		dst.KillCount = raw88[60];
		std::memcpy(dst.RequireDutyClass, raw88 + 61, 3);

		constexpr std::size_t kCopyClasses = (sizeof(dst.RequireClass) < 7) ? sizeof(dst.RequireClass) : 7;
		std::memcpy(dst.RequireClass, raw88 + 64, kCopyClasses);

		// raw88[71] is SkillRank (Master Skill Tree rank), not present in legacy 80B SKILL_ATTRIBUTE.
		std::memcpy(&dst.Magic_Icon, raw88 + 72, sizeof(std::uint16_t));
		dst.TypeSkill = raw88[74];
		std::memcpy(&dst.Strength, raw88 + 76, sizeof(std::int32_t));
		std::memcpy(&dst.Dexterity, raw88 + 80, sizeof(std::int32_t));
		// raw88[84..87] are ItemSkill, IsDamage, and Effect (S6 Ep3 extras).
	}
}

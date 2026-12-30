#pragma once

namespace platform
{
	static constexpr int kItemPotionBase = 14 * 512; // ITEM_POTION
	static constexpr unsigned char kPotionHotkeyUnassignedByte = 0xFF;

	// OpenMU previously initialized Character.KeyConfiguration = new byte[30] (all 0x00).
	// When decoded literally, 0x00 + ITEM_POTION becomes Apple (ITEM_POTION + 0), which
	// belongs to the Health Potion group and overrides Q, W, E, and R with Health Potions.
	inline bool IsAllZeroLegacyPotionConfig(
		unsigned char q,
		unsigned char w,
		unsigned char e,
		unsigned char r)
	{
		return q == 0 && w == 0 && e == 0 && r == 0;
	}

	inline int DecodePotionHotkeyByte(unsigned char raw_byte, bool all_zero_legacy)
	{
		if (all_zero_legacy || raw_byte == kPotionHotkeyUnassignedByte)
		{
			return -1;
		}
		return kItemPotionBase + static_cast<int>(raw_byte);
	}

	inline unsigned char EncodePotionHotkeyItemType(int item_type)
	{
		if (item_type < kItemPotionBase || item_type >= (kItemPotionBase + 0xFF))
		{
			return kPotionHotkeyUnassignedByte;
		}
		return static_cast<unsigned char>(item_type - kItemPotionBase);
	}
}

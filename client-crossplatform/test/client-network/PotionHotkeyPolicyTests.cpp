#include <cassert>
#include <cstdio>

#include "Platform/PotionHotkeyPolicy.h"

int main()
{
	int passed = 0;

	// 1. All-zero legacy OpenMU KeyConfiguration[21..25] => unassigned (-1) so defaults Q=HP, W=MP, E=Antidote, R=SD apply
	assert(platform::IsAllZeroLegacyPotionConfig(0, 0, 0, 0));
	++passed;
	assert(platform::DecodePotionHotkeyByte(0, true) == -1);
	++passed;

	// 2. Non-zero mix preserves explicit Apple (+0) if user intentionally bound it
	assert(!platform::IsAllZeroLegacyPotionConfig(0, 6, 8, 37));
	++passed;
	assert(platform::DecodePotionHotkeyByte(0, false) == platform::kItemPotionBase + 0);
	++passed;

	// 3. 0xFF sentinel always decodes to unassigned (-1)
	assert(platform::DecodePotionHotkeyByte(0xFF, false) == -1);
	++passed;

	// 4. Explicit potion assignments decode accurately
	assert(platform::DecodePotionHotkeyByte(3, false) == platform::kItemPotionBase + 3);  // Large Healing
	assert(platform::DecodePotionHotkeyByte(6, false) == platform::kItemPotionBase + 6);  // Large Mana
	assert(platform::DecodePotionHotkeyByte(8, false) == platform::kItemPotionBase + 8);  // Antidote
	assert(platform::DecodePotionHotkeyByte(37, false) == platform::kItemPotionBase + 37); // Large SD
	++passed;

	// 5. Encode round-trip (-1 => 0xFF, valid => offset, out-of-range => 0xFF)
	assert(platform::EncodePotionHotkeyItemType(-1) == 0xFF);
	assert(platform::EncodePotionHotkeyItemType(0) == 0xFF);
	assert(platform::EncodePotionHotkeyItemType(platform::kItemPotionBase + 6) == 6);
	assert(platform::EncodePotionHotkeyItemType(platform::kItemPotionBase + 37) == 37);
	assert(platform::EncodePotionHotkeyItemType(platform::kItemPotionBase + 255) == 0xFF);
	++passed;

	std::printf("PotionHotkeyPolicyTests: %d/%d PASS\n", passed, passed);
	return 0;
}

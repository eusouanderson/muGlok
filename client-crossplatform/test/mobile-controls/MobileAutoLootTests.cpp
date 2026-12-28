#include "Platform/MobileControls/MobileAutoLoot.h"

#include <cstdio>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool cond, const char* msg)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL: %s\n", msg);
		}
	}
}

int main()
{
	using namespace platform::mobile;

	// Zen
	Check(ShouldAutoLootItem(kAutoLootZen, 14 * 512 + 15, 0, 0), "zen matches kAutoLootZen");
	Check(!ShouldAutoLootItem(kAutoLootJewels, 14 * 512 + 15, 0, 0), "zen rejected when only jewels enabled");

	// Jewels (Bless, Soul, Chaos, Life, Creation, Harmony)
	Check(ShouldAutoLootItem(kAutoLootJewels, 14 * 512 + 13, 0, 0), "Bless matches jewels");
	Check(ShouldAutoLootItem(kAutoLootJewels, 14 * 512 + 14, 0, 0), "Soul matches jewels");
	Check(ShouldAutoLootItem(kAutoLootJewels, 12 * 512 + 15, 0, 0), "Chaos matches jewels");
	Check(ShouldAutoLootItem(kAutoLootJewels, 14 * 512 + 16, 0, 0), "Life matches jewels");
	Check(ShouldAutoLootItem(kAutoLootJewels, 14 * 512 + 22, 0, 0), "Creation matches jewels");
	Check(ShouldAutoLootItem(kAutoLootJewels, 14 * 512 + 42, 0, 0), "Harmony matches jewels");

	// Excellent & Ancient
	Check(ShouldAutoLootItem(kAutoLootExcellent, 0 * 512 + 5, 0x04, 0), "excellent sword matches kAutoLootExcellent");
	Check(!ShouldAutoLootItem(kAutoLootExcellent, 0 * 512 + 5, 0, 0), "normal sword rejected when only excellent enabled");
	Check(ShouldAutoLootItem(kAutoLootAncient, 7 * 512 + 1, 0, 0x05), "ancient helm matches kAutoLootAncient");

	// Potions, Equipment, Books, Event, All
	Check(ShouldAutoLootItem(kAutoLootPotions, 14 * 512 + 3, 0, 0), "large HP potion matches potions");
	Check(ShouldAutoLootItem(kAutoLootEquipment, 0 * 512 + 10, 0, 0), "sword matches equipment");
	Check(ShouldAutoLootItem(kAutoLootBooksOrbs, 15 * 512 + 1, 0, 0), "scroll matches books/orbs");
	Check(ShouldAutoLootItem(kAutoLootEventQuest, 14 * 512 + 11, 0, 0), "Box of Luck matches event/box");
	Check(ShouldAutoLootItem(kAutoLootAll, 9 * 512 + 2, 0, 0), "Pegar Tudo matches any item");
	Check(!ShouldAutoLootItem(0u, 14 * 512 + 13, 0, 0), "empty mask picks nothing");

	// Candidate selection respects range, space (except Zen), and nearest distance
	AutoLootDropCandidate drops[3];
	drops[0] = { 10, 14 * 512 + 13, 0, 0, "Jewel of Bless", 90000.0f, false };  // Bless but inventory full -> skip
	drops[1] = { 11, 14 * 512 + 15, 0, 0, "Zen", 120000.0f, false };            // Zen with inventory full -> allowed!
	drops[2] = { 12, 14 * 512 + 14, 0, 0, "Jewel of Soul", 400000.0f, true };   // Soul out of 6-tile range -> skip

	const int picked = PickBestAutoLootKey(kAutoLootZen | kAutoLootJewels, drops, 3);
	Check(picked == 11, "picks Zen even when inventory full and skips full-inv Bless / out-of-range Soul");

	// Level-independent custom item name filter (TASK-229)
	Check(NormalizeItemNameForFilter("Dragon Armor +13") == "dragon armor", "strips +13 level suffix");
	Check(NormalizeItemNameForFilter("  Box of Kundun +5 ") == "box of kundun", "strips +5 and trims");
	std::vector<std::string> customNames = { "Dragon Armor", "Box of Kundun +1", "Feather" };
	Check(MatchesCustomItemNameFilter("Dragon Armor +0", customNames), "matches +0 regardless of level");
	Check(MatchesCustomItemNameFilter("Dragon Armor +15", customNames), "matches +15 regardless of level");
	Check(MatchesCustomItemNameFilter("Box of Kundun +5", customNames), "matches Box of Kundun +5 even if filter had +1");
	Check(MatchesCustomItemNameFilter("Loch's Feather", customNames), "substring matches Feather");
	Check(!MatchesCustomItemNameFilter("Leather Boots +9", customNames), "rejects non-matching item");

	AutoLootDropCandidate namedDrops[2];
	namedDrops[0] = { 20, 8 * 512 + 1, 0, 0, "Leather Armor +7", 40000.0f, true };
	namedDrops[1] = { 21, 8 * 512 + 16, 0, 0, "Dragon Armor +11", 50000.0f, true };
	const int pickedByName = PickBestAutoLootKey(0u, namedDrops, 2, 360000.0f, &customNames);
	Check(pickedByName == 21, "picks item matching custom name filter with mask=0 regardless of +11 level");

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

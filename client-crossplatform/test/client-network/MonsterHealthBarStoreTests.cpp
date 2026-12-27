#include "Platform/MonsterHealthBarStore.h"

#include <cmath>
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

	void WriteU16LE(uint8_t* p, uint16_t v)
	{
		p[0] = static_cast<uint8_t>(v & 0xFF);
		p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
	}

	void WriteU32LE(uint8_t* p, uint32_t v)
	{
		p[0] = static_cast<uint8_t>(v & 0xFF);
		p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
		p[2] = static_cast<uint8_t>((v >> 16) & 0xFF);
		p[3] = static_cast<uint8_t>((v >> 24) & 0xFF);
	}

	void BuildPacket(uint8_t* buf, uint16_t key, uint16_t level, uint32_t cur, uint32_t max)
	{
		std::memset(buf, 0, platform::kMonsterHealthPacketSize);
		buf[0] = 0xC1;
		buf[1] = static_cast<uint8_t>(platform::kMonsterHealthPacketSize);
		buf[2] = 0xF3;
		buf[3] = 0xE2;
		WriteU16LE(buf + 4, key);
		WriteU16LE(buf + 6, level);
		WriteU32LE(buf + 8, cur);
		WriteU32LE(buf + 12, max);
	}

	void TestParseAndClamp()
	{
		uint8_t pkt[18];
		BuildPacket(pkt, 0x8123, 42, 350, 500);

		platform::MonsterHealthEntry e;
		Check(platform::MonsterHealthBarStore::ParsePacket(pkt, sizeof(pkt), &e), "valid packet parses");
		Check(e.key == 0x0123, "high bit masked from key");
		Check(e.level == 42, "level parsed LE");
		Check(e.current_hp == 350 && e.max_hp == 500, "hp parsed LE");

		// Invalid header/size rejected
		Check(!platform::MonsterHealthBarStore::ParsePacket(pkt, 17, &e), "truncated packet rejected");
		Check(!platform::MonsterHealthBarStore::ParsePacket(nullptr, 18, &e), "null packet rejected");
		pkt[2] = 0xF1;
		Check(!platform::MonsterHealthBarStore::ParsePacket(pkt, sizeof(pkt), &e), "wrong head code rejected");

		// Zero maxHp & cur > maxHp clamped
		BuildPacket(pkt, 7, 1, 900, 0);
		Check(platform::MonsterHealthBarStore::ParsePacket(pkt, sizeof(pkt), &e), "zero maxHp packet still parses");
		Check(e.max_hp == 1 && e.current_hp == 1, "zero maxHp clamped to 1 and cur clamped to max");
	}

	void TestStoreLifecycle()
	{
		platform::MonsterHealthBarStore store;
		uint8_t pkt[18];
		BuildPacket(pkt, 100, 15, 80, 100);
		Check(store.HandlePacket(pkt, sizeof(pkt)), "HandlePacket inserts");

		platform::MonsterHealthEntry found;
		Check(store.Find(100, &found) && found.current_hp == 80 && found.level == 15, "Find retrieves entry");
		Check(store.Find(0x8064, &found), "Find masks high bit");

		// Update existing key
		BuildPacket(pkt, 100, 15, 25, 100);
		Check(store.HandlePacket(pkt, sizeof(pkt)), "HandlePacket updates");
		Check(store.Find(100, &found) && found.current_hp == 25, "updated HP stored");

		store.Remove(100);
		Check(!store.Find(100, &found), "Remove deletes entry");

		BuildPacket(pkt, 200, 99, 1000, 2000);
		store.HandlePacket(pkt, sizeof(pkt));
		store.Clear();
		Check(!store.Find(200, &found), "Clear removes all entries");
	}

	void TestRatioAndFormatting()
	{
		Check(std::fabs(platform::MonsterHealthBarStore::ComputeRatio(50, 200) - 0.25f) < 0.001f, "ratio 50/200");
		Check(std::fabs(platform::MonsterHealthBarStore::ComputeRatio(300, 200) - 1.0f) < 0.001f, "ratio clamped 1.0");
		Check(std::fabs(platform::MonsterHealthBarStore::ComputeRatio(10, 0)) < 0.001f, "ratio zero maxHp is 0");

		char title[64];
		platform::MonsterHealthBarStore::FormatTargetTitle("Spider", 2, title, sizeof(title));
		Check(std::strcmp(title, "Spider  [Lv.2]") == 0, "FormatTargetTitle with level");
		platform::MonsterHealthBarStore::FormatTargetTitle("Spider", 0, title, sizeof(title));
		Check(std::strcmp(title, "Spider") == 0, "FormatTargetTitle without level");

		char hp_text[64];
		platform::MonsterHealthBarStore::FormatHpText(120, 120, hp_text, sizeof(hp_text));
		Check(std::strcmp(hp_text, "120 / 120 (100%)") == 0, "FormatHpText full");
		platform::MonsterHealthBarStore::FormatHpText(1, 4, hp_text, sizeof(hp_text));
		Check(std::strcmp(hp_text, "1 / 4 (25%)") == 0, "FormatHpText quarter");
	}
} // namespace

int main()
{
	TestParseAndClamp();
	TestStoreLifecycle();
	TestRatioAndFormatting();

	if (g_failures == 0)
	{
		std::printf("MonsterHealthBarStoreTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "MonsterHealthBarStoreTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

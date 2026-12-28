#include "Platform/InfiniteLevelStore.h"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace
{
	void WriteU32LE(uint8_t* p, uint32_t v)
	{
		p[0] = static_cast<uint8_t>(v & 0xFFu);
		p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
		p[2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
		p[3] = static_cast<uint8_t>((v >> 24) & 0xFFu);
	}

	void WriteU64LE(uint8_t* p, uint64_t v)
	{
		WriteU32LE(p, static_cast<uint32_t>(v & 0xFFFFFFFFULL));
		WriteU32LE(p + 4, static_cast<uint32_t>((v >> 32) & 0xFFFFFFFFULL));
	}

	std::vector<uint8_t> BuildSyncPacket(
		uint32_t level,
		uint32_t points,
		uint64_t expIn,
		uint64_t expNeeded,
		uint32_t str,
		uint32_t agi,
		uint32_t vit,
		uint32_t ene,
		uint32_t cmd,
		uint32_t maxHp,
		uint32_t maxMp,
		uint32_t flags)
	{
		std::vector<uint8_t> pkt(platform::infinite_level::kPacketLength, 0);
		pkt[0] = 0xC1;
		pkt[1] = static_cast<uint8_t>(platform::infinite_level::kPacketLength);
		pkt[2] = platform::infinite_level::kHeadCode;
		pkt[3] = platform::infinite_level::kSubCodeSync;
		WriteU32LE(pkt.data() + 4, level);
		WriteU32LE(pkt.data() + 8, points);
		WriteU64LE(pkt.data() + 12, expIn);
		WriteU64LE(pkt.data() + 20, expNeeded);
		WriteU32LE(pkt.data() + 28, str);
		WriteU32LE(pkt.data() + 32, agi);
		WriteU32LE(pkt.data() + 36, vit);
		WriteU32LE(pkt.data() + 40, ene);
		WriteU32LE(pkt.data() + 44, cmd);
		WriteU32LE(pkt.data() + 48, maxHp);
		WriteU32LE(pkt.data() + 52, maxMp);
		WriteU32LE(pkt.data() + 56, flags);
		return pkt;
	}

	void TestValidBigValues()
	{
		platform::infinite_level::InfiniteLevelStore store;
		assert(!store.IsSynced());

		const uint64_t expIn = 5000000000ULL;    // > 4 GB
		const uint64_t expNeed = 10000000000ULL; // 10 GB
		const auto pkt = BuildSyncPacket(
			70000u, 350000u, expIn, expNeed,
			80000u, 75000u, 66000u, 90000u, 70000u,
			250000u, 180000u,
			platform::infinite_level::kFlagInfiniteEnabled | platform::infinite_level::kFlagMasterClass);

		assert(store.HandlePacket(pkt.data(), pkt.size()));
		assert(store.IsSynced());
		const auto& s = store.Snapshot();
		assert(s.level == 70000u);
		assert(s.level_up_points == 350000u);
		assert(s.exp_in_level == expIn);
		assert(s.exp_needed_in_level == expNeed);
		assert(s.strength == 80000u);
		assert(s.agility == 75000u);
		assert(s.vitality == 66000u);
		assert(s.energy == 90000u);
		assert(s.leadership == 70000u);
		assert(s.max_health == 250000u);
		assert(s.max_mana == 180000u);
		assert((s.flags & platform::infinite_level::kFlagInfiniteEnabled) != 0);
		assert((s.flags & platform::infinite_level::kFlagMasterClass) != 0);

		assert(std::fabs(store.ProgressRatio01() - 0.5) < 1e-9);
		assert(store.SegmentIndex0To9() == 5);
		assert(std::fabs(store.SegmentFill01() - 0.0) < 1e-9);
	}

	void TestSegmentsAndClamping()
	{
		platform::infinite_level::InfiniteLevelStore store;

		// exp_in > exp_needed clamps to 1.0, level 0 clamps to 1, exp_needed 0 clamps to 1
		auto badZero = BuildSyncPacket(0u, 0u, 100ULL, 0ULL, 10u, 10u, 10u, 10u, 0u, 100u, 50u, 1u);
		assert(store.HandlePacket(badZero.data(), badZero.size()));
		assert(store.Snapshot().level == 1u);
		assert(store.Snapshot().exp_needed_in_level == 1ULL);
		assert(store.Snapshot().exp_in_level == 1ULL);
		assert(std::fabs(store.ProgressRatio01() - 1.0) < 1e-9);
		assert(store.SegmentIndex0To9() == 9);
		assert(std::fabs(store.SegmentFill01() - 1.0) < 1e-9);

		// 35% -> segment 3, fill 0.5
		auto p35 = BuildSyncPacket(1000000u, 5000000u, 350ULL, 1000ULL, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u);
		assert(store.HandlePacket(p35.data(), p35.size()));
		assert(store.Snapshot().level == 1000000u);
		assert(store.SegmentIndex0To9() == 3);
		assert(std::fabs(store.SegmentFill01() - 0.5) < 1e-9);

		store.Clear();
		assert(!store.IsSynced());
		assert(store.Snapshot().level == 1u);
		assert(std::fabs(store.ProgressRatio01() - 0.0) < 1e-9);
	}

	void TestInvalidPacketsRejected()
	{
		platform::infinite_level::InfiniteLevelStore store;
		assert(!store.HandlePacket(nullptr, 60));

		auto pkt = BuildSyncPacket(401u, 5u, 10ULL, 100ULL, 1u, 1u, 1u, 1u, 0u, 1u, 1u, 1u);
		assert(!store.HandlePacket(pkt.data(), 59));

		pkt[0] = 0xC2;
		assert(!store.HandlePacket(pkt.data(), pkt.size()));
		pkt[0] = 0xC1;

		pkt[1] = 50;
		assert(!store.HandlePacket(pkt.data(), pkt.size()));
		pkt[1] = 60;

		pkt[2] = 0xF4;
		assert(!store.HandlePacket(pkt.data(), pkt.size()));
		pkt[2] = 0xF3;

		pkt[3] = 0xE6;
		assert(!store.HandlePacket(pkt.data(), pkt.size()));
		assert(!store.IsSynced());
	}

	void TestFormatCompact()
	{
		char buf[32] = {};
		platform::infinite_level::InfiniteLevelStore::FormatCompact(9500ULL, buf, sizeof(buf));
		assert(std::strcmp(buf, "9500") == 0);

		platform::infinite_level::InfiniteLevelStore::FormatCompact(15000ULL, buf, sizeof(buf));
		assert(std::strcmp(buf, "15.0K") == 0);

		platform::infinite_level::InfiniteLevelStore::FormatCompact(2500000ULL, buf, sizeof(buf));
		assert(std::strcmp(buf, "2.50M") == 0);

		platform::infinite_level::InfiniteLevelStore::FormatCompact(3400000000ULL, buf, sizeof(buf));
		assert(std::strcmp(buf, "3.40B") == 0);

		platform::infinite_level::InfiniteLevelStore::FormatCompact(1200000000000ULL, buf, sizeof(buf));
		assert(std::strcmp(buf, "1.20T") == 0);
	}
}

int main()
{
	TestValidBigValues();
	TestSegmentsAndClamping();
	TestInvalidPacketsRejected();
	TestFormatCompact();
	std::cout << "InfiniteLevelStoreTests: PASS (4/4)\n";
	return 0;
}

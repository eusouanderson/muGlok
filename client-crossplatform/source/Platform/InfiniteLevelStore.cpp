#include "InfiniteLevelStore.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace platform
{
namespace infinite_level
{
namespace
{
	uint32_t ReadU32LE(const uint8_t* p)
	{
		return static_cast<uint32_t>(p[0])
			| (static_cast<uint32_t>(p[1]) << 8)
			| (static_cast<uint32_t>(p[2]) << 16)
			| (static_cast<uint32_t>(p[3]) << 24);
	}

	uint64_t ReadU64LE(const uint8_t* p)
	{
		return static_cast<uint64_t>(ReadU32LE(p))
			| (static_cast<uint64_t>(ReadU32LE(p + 4)) << 32);
	}
}

void InfiniteLevelStore::Clear()
{
	m_snapshot = InfiniteLevelSnapshot{};
}

bool InfiniteLevelStore::HandlePacket(const uint8_t* data, size_t size)
{
	if (data == nullptr || size < kPacketLength)
	{
		return false;
	}
	if (data[0] != 0xC1 || data[1] < kPacketLength || data[2] != kHeadCode || data[3] != kSubCodeSync)
	{
		return false;
	}

	InfiniteLevelSnapshot next;
	next.synced = true;
	next.level = std::max<uint32_t>(1u, ReadU32LE(data + 4));
	next.level_up_points = ReadU32LE(data + 8);
	const uint64_t exp_in = ReadU64LE(data + 12);
	const uint64_t exp_needed = std::max<uint64_t>(1ULL, ReadU64LE(data + 20));
	next.exp_in_level = std::min<uint64_t>(exp_in, exp_needed);
	next.exp_needed_in_level = exp_needed;
	next.strength = ReadU32LE(data + 28);
	next.agility = ReadU32LE(data + 32);
	next.vitality = ReadU32LE(data + 36);
	next.energy = ReadU32LE(data + 40);
	next.leadership = ReadU32LE(data + 44);
	next.max_health = ReadU32LE(data + 48);
	next.max_mana = ReadU32LE(data + 52);
	next.flags = ReadU32LE(data + 56);

	m_snapshot = next;
	return true;
}

double InfiniteLevelStore::ProgressRatio01() const
{
	if (!m_snapshot.synced || m_snapshot.exp_needed_in_level == 0)
	{
		return 0.0;
	}
	const double ratio = static_cast<double>(m_snapshot.exp_in_level)
		/ static_cast<double>(m_snapshot.exp_needed_in_level);
	if (ratio < 0.0)
	{
		return 0.0;
	}
	if (ratio > 1.0)
	{
		return 1.0;
	}
	return ratio;
}

int InfiniteLevelStore::SegmentIndex0To9() const
{
	const int seg = static_cast<int>(ProgressRatio01() * 10.0);
	return std::max(0, std::min(seg, 9));
}

double InfiniteLevelStore::SegmentFill01() const
{
	const double scaled = ProgressRatio01() * 10.0;
	if (scaled >= 10.0)
	{
		return 1.0;
	}
	const double frac = scaled - std::floor(scaled);
	return std::max(0.0, std::min(frac, 1.0));
}

void InfiniteLevelStore::FormatCompact(uint64_t value, char* out, size_t out_size)
{
	if (out == nullptr || out_size == 0)
	{
		return;
	}

	if (value < 10000ULL)
	{
		std::snprintf(out, out_size, "%llu", static_cast<unsigned long long>(value));
	}
	else if (value < 1000000ULL)
	{
		std::snprintf(out, out_size, "%.1fK", static_cast<double>(value) / 1000.0);
	}
	else if (value < 1000000000ULL)
	{
		std::snprintf(out, out_size, "%.2fM", static_cast<double>(value) / 1000000.0);
	}
	else if (value < 1000000000000ULL)
	{
		std::snprintf(out, out_size, "%.2fB", static_cast<double>(value) / 1000000000.0);
	}
	else
	{
		std::snprintf(out, out_size, "%.2fT", static_cast<double>(value) / 1000000000000.0);
	}
}

InfiniteLevelStore& GetInfiniteLevelStore()
{
	static InfiniteLevelStore s_store;
	return s_store;
}
}
}

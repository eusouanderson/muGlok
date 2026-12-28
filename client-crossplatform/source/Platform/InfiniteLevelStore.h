#pragma once

#include <cstddef>
#include <cstdint>

namespace platform
{
namespace infinite_level
{
	static constexpr uint8_t kHeadCode = 0xF3;
	static constexpr uint8_t kSubCodeSync = 0xE7;
	static constexpr size_t kPacketLength = 60;

	static constexpr uint32_t kFlagInfiniteEnabled = 1u;
	static constexpr uint32_t kFlagMasterClass = 2u;

	struct InfiniteLevelSnapshot
	{
		bool synced = false;
		uint32_t level = 1;
		uint32_t level_up_points = 0;
		uint64_t exp_in_level = 0;
		uint64_t exp_needed_in_level = 1;
		uint32_t strength = 0;
		uint32_t agility = 0;
		uint32_t vitality = 0;
		uint32_t energy = 0;
		uint32_t leadership = 0;
		uint32_t max_health = 0;
		uint32_t max_mana = 0;
		uint32_t flags = 0;
	};

	class InfiniteLevelStore
	{
	public:
		void Clear();
		bool HandlePacket(const uint8_t* data, size_t size);

		bool IsSynced() const { return m_snapshot.synced; }
		const InfiniteLevelSnapshot& Snapshot() const { return m_snapshot; }

		double ProgressRatio01() const;
		int SegmentIndex0To9() const;
		double SegmentFill01() const;

		static void FormatCompact(uint64_t value, char* out, size_t out_size);

	private:
		InfiniteLevelSnapshot m_snapshot;
	};

	InfiniteLevelStore& GetInfiniteLevelStore();
}
}

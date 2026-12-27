#pragma once

#include <cstddef>
#include <cstdint>

namespace platform
{
	constexpr size_t kMaxMonsterHealthEntries = 512;
	constexpr size_t kMonsterHealthPacketSize = 18;

	struct MonsterHealthEntry
	{
		uint16_t key = 0;
		uint16_t level = 0;
		uint32_t current_hp = 0;
		uint32_t max_hp = 1;
		bool valid = false;
	};

	class MonsterHealthBarStore
	{
	public:
		MonsterHealthBarStore();

		static bool ParsePacket(const uint8_t* data, size_t size, MonsterHealthEntry* out);
		static float ComputeRatio(uint32_t current_hp, uint32_t max_hp);
		static void FormatTargetTitle(const char* name, uint16_t level, char* out, size_t out_size);
		static void FormatHpText(uint32_t current_hp, uint32_t max_hp, char* out, size_t out_size);

		bool HandlePacket(const uint8_t* data, size_t size);
		void Upsert(const MonsterHealthEntry& entry);
		void Remove(uint16_t key);
		void Clear();
		bool Find(uint16_t key, MonsterHealthEntry* out) const;

	private:
		MonsterHealthEntry entries_[kMaxMonsterHealthEntries];
		size_t next_evict_ = 0;
	};

	MonsterHealthBarStore& GetMonsterHealthBarStore();
} // namespace platform

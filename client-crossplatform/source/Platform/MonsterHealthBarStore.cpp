#include "Platform/MonsterHealthBarStore.h"

#include <cstdio>

namespace platform
{
	namespace
	{
		uint16_t ReadU16LE(const uint8_t* p)
		{
			return static_cast<uint16_t>(p[0])
				| (static_cast<uint16_t>(p[1]) << 8);
		}

		uint32_t ReadU32LE(const uint8_t* p)
		{
			return static_cast<uint32_t>(p[0])
				| (static_cast<uint32_t>(p[1]) << 8)
				| (static_cast<uint32_t>(p[2]) << 16)
				| (static_cast<uint32_t>(p[3]) << 24);
		}
	} // namespace

	MonsterHealthBarStore::MonsterHealthBarStore()
		: entries_{}
	{
	}

	bool MonsterHealthBarStore::ParsePacket(const uint8_t* data, size_t size, MonsterHealthEntry* out)
	{
		if (data == nullptr || out == nullptr || size < kMonsterHealthPacketSize)
		{
			return false;
		}
		if (data[0] != 0xC1 || data[1] < kMonsterHealthPacketSize || data[2] != 0xF3 || data[3] != 0xE2)
		{
			return false;
		}

		const uint16_t key = static_cast<uint16_t>(ReadU16LE(data + 4) & 0x7FFF);
		const uint16_t level = ReadU16LE(data + 6);
		uint32_t current_hp = ReadU32LE(data + 8);
		uint32_t max_hp = ReadU32LE(data + 12);
		if (max_hp == 0)
		{
			max_hp = 1;
		}
		if (current_hp > max_hp)
		{
			current_hp = max_hp;
		}

		out->key = key;
		out->level = level;
		out->current_hp = current_hp;
		out->max_hp = max_hp;
		out->valid = true;
		return true;
	}

	float MonsterHealthBarStore::ComputeRatio(uint32_t current_hp, uint32_t max_hp)
	{
		if (max_hp == 0)
		{
			return 0.0f;
		}
		if (current_hp >= max_hp)
		{
			return 1.0f;
		}
		return static_cast<float>(current_hp) / static_cast<float>(max_hp);
	}

	void MonsterHealthBarStore::FormatTargetTitle(const char* name, uint16_t level, char* out, size_t out_size)
	{
		if (out == nullptr || out_size == 0)
		{
			return;
		}
		const char* safe_name = (name != nullptr && name[0] != '\0') ? name : "Monster";
		if (level > 0)
		{
			std::snprintf(out, out_size, "%s  [Lv.%u]", safe_name, static_cast<unsigned>(level));
		}
		else
		{
			std::snprintf(out, out_size, "%s", safe_name);
		}
	}

	void MonsterHealthBarStore::FormatHpText(uint32_t current_hp, uint32_t max_hp, char* out, size_t out_size)
	{
		if (out == nullptr || out_size == 0)
		{
			return;
		}
		const uint32_t safe_max = (max_hp == 0) ? 1 : max_hp;
		const uint32_t safe_cur = (current_hp > safe_max) ? safe_max : current_hp;
		const unsigned pct = static_cast<unsigned>((static_cast<uint64_t>(safe_cur) * 100u) / safe_max);
		std::snprintf(out, out_size, "%u / %u (%u%%)", safe_cur, safe_max, pct);
	}

	bool MonsterHealthBarStore::HandlePacket(const uint8_t* data, size_t size)
	{
		MonsterHealthEntry entry;
		if (!ParsePacket(data, size, &entry))
		{
			return false;
		}
		Upsert(entry);
		return true;
	}

	void MonsterHealthBarStore::Upsert(const MonsterHealthEntry& raw)
	{
		MonsterHealthEntry entry = raw;
		entry.key = static_cast<uint16_t>(raw.key & 0x7FFF);
		if (entry.max_hp == 0) entry.max_hp = 1;
		if (entry.current_hp > entry.max_hp) entry.current_hp = entry.max_hp;
		entry.valid = true;

		size_t free_slot = kMaxMonsterHealthEntries;
		for (size_t i = 0; i < kMaxMonsterHealthEntries; ++i)
		{
			if (entries_[i].valid)
			{
				if (entries_[i].key == entry.key)
				{
					entries_[i] = entry;
					return;
				}
			}
			else if (free_slot == kMaxMonsterHealthEntries)
			{
				free_slot = i;
			}
		}

		if (free_slot < kMaxMonsterHealthEntries)
		{
			entries_[free_slot] = entry;
			return;
		}

		entries_[next_evict_] = entry;
		next_evict_ = (next_evict_ + 1) % kMaxMonsterHealthEntries;
	}

	void MonsterHealthBarStore::Remove(uint16_t key)
	{
		const uint16_t masked = static_cast<uint16_t>(key & 0x7FFF);
		for (size_t i = 0; i < kMaxMonsterHealthEntries; ++i)
		{
			if (entries_[i].valid && entries_[i].key == masked)
			{
				entries_[i].valid = false;
				return;
			}
		}
	}

	void MonsterHealthBarStore::Clear()
	{
		for (size_t i = 0; i < kMaxMonsterHealthEntries; ++i)
		{
			entries_[i].valid = false;
		}
		next_evict_ = 0;
	}

	bool MonsterHealthBarStore::Find(uint16_t key, MonsterHealthEntry* out) const
	{
		const uint16_t masked = static_cast<uint16_t>(key & 0x7FFF);
		for (size_t i = 0; i < kMaxMonsterHealthEntries; ++i)
		{
			if (entries_[i].valid && entries_[i].key == masked)
			{
				if (out != nullptr)
				{
					*out = entries_[i];
				}
				return true;
			}
		}
		return false;
	}

	MonsterHealthBarStore& GetMonsterHealthBarStore()
	{
		static MonsterHealthBarStore instance;
		return instance;
	}
} // namespace platform

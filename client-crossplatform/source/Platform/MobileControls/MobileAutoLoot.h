#pragma once

#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace platform
{
namespace mobile
{
	enum AutoLootCategoryBit : uint32_t
	{
		kAutoLootZen        = 1u << 0, // 0x001
		kAutoLootJewels     = 1u << 1, // 0x002
		kAutoLootExcellent  = 1u << 2, // 0x004
		kAutoLootAncient    = 1u << 3, // 0x008
		kAutoLootPotions    = 1u << 4, // 0x010
		kAutoLootEquipment  = 1u << 5, // 0x020
		kAutoLootBooksOrbs  = 1u << 6, // 0x040
		kAutoLootEventQuest = 1u << 7, // 0x080
		kAutoLootAll        = 1u << 8, // 0x100
	};

	static constexpr int kAutoLootCategoryCount = 9;

	inline const char* GetAutoLootCategoryLabel(int index)
	{
		static const char* kLabels[kAutoLootCategoryCount] = {
			"Zen",
			"Joias",
			"Excelentes",
			"Ancient",
			"Pocoes",
			"Equipamentos",
			"Livros/Orbs",
			"Evento/Box",
			"Pegar Tudo"
		};
		if (index < 0 || index >= kAutoLootCategoryCount)
		{
			return "";
		}
		return kLabels[index];
	}

	inline uint32_t GetAutoLootCategoryBit(int index)
	{
		if (index < 0 || index >= kAutoLootCategoryCount)
		{
			return 0u;
		}
		return (1u << static_cast<uint32_t>(index));
	}

	// MU Online item group constants (512 items per group: group = item_type / 512, id = item_type % 512)
	inline bool IsAutoLootZen(int item_type)
	{
		return item_type == (14 * 512 + 15); // ITEM_POTION + 15
	}

	inline bool IsAutoLootJewel(int item_type)
	{
		const int group = item_type / 512;
		const int id = item_type % 512;
		if (group == 12 && id == 15) return true; // Jewel of Chaos
		if (group == 14)
		{
			// Bless(13), Soul(14), Life(16), Creation(22), Guardian(31), Gemstone(41), Harmony(42), Refining(43,44)
			return id == 13 || id == 14 || id == 16 || id == 22 || id == 31
				|| id == 41 || id == 42 || id == 43 || id == 44;
		}
		return false;
	}

	inline bool IsAutoLootPotion(int item_type)
	{
		const int group = item_type / 512;
		const int id = item_type % 512;
		if (group != 14) return false;
		// Apple(0), HP(1..3), MP(4..6), TownPortal/Antidote/Alcohol(7..10), SD(35..37), AG(38..40)
		return (id >= 0 && id <= 10) || (id >= 35 && id <= 40);
	}

	inline bool IsAutoLootEquipment(int item_type)
	{
		const int group = item_type / 512;
		const int id = item_type % 512;
		if (group >= 0 && group <= 11) return true; // Weapons, Shields, Armor sets
		if (group == 12 && (id <= 6 || (id >= 36 && id <= 50))) return true; // Wings & Capes
		if (group == 13 && (id == 8 || id == 9 || id == 12 || id == 13 || (id >= 21 && id <= 28))) return true; // Rings & Pendants
		return false;
	}

	inline bool IsAutoLootBookOrOrb(int item_type)
	{
		const int group = item_type / 512;
		const int id = item_type % 512;
		if (group == 15) return true; // Magic Scrolls (ITEM_ETC)
		if (group == 12 && ((id >= 7 && id <= 14) || (id >= 16 && id <= 24) || id == 35 || (id >= 44 && id <= 48))) return true; // Orbs & Parchments
		return false;
	}

	inline bool IsAutoLootEventOrBox(int item_type)
	{
		const int group = item_type / 512;
		const int id = item_type % 512;
		if (group == 14 && (id == 11 || id == 12 || (id >= 17 && id <= 21) || (id >= 23 && id <= 29) || id == 32 || id == 33 || id == 34 || id == 45 || id == 52))
		{
			return true; // Box of Luck, Hearts, Devil's Eye/Key, Rena, Stone, Star, Boxes
		}
		if (group == 13 && (id == 14 || id == 15 || id == 16 || id == 17 || id == 18 || id == 19 || id == 29 || id == 49 || id == 50 || id == 51))
		{
			return true; // Loch's Feather, Crest of Monarch, Blood Castle / Chaos Castle / Illusion Temple invites
		}
		return false;
	}

	inline bool ShouldAutoLootItem(uint32_t mask, int item_type, int option1, int ext_option)
	{
		if (mask == 0u || item_type < 0)
		{
			return false;
		}
		if ((mask & kAutoLootAll) != 0u)
		{
			return true;
		}
		if ((mask & kAutoLootZen) != 0u && IsAutoLootZen(item_type))
		{
			return true;
		}
		if ((mask & kAutoLootJewels) != 0u && IsAutoLootJewel(item_type))
		{
			return true;
		}
		if ((mask & kAutoLootExcellent) != 0u && (option1 & 0x3F) != 0)
		{
			return true;
		}
		if ((mask & kAutoLootAncient) != 0u && (ext_option & 0x0F) != 0)
		{
			return true;
		}
		if ((mask & kAutoLootPotions) != 0u && IsAutoLootPotion(item_type))
		{
			return true;
		}
		if ((mask & kAutoLootEquipment) != 0u && IsAutoLootEquipment(item_type))
		{
			return true;
		}
		if ((mask & kAutoLootBooksOrbs) != 0u && IsAutoLootBookOrOrb(item_type))
		{
			return true;
		}
		if ((mask & kAutoLootEventQuest) != 0u && IsAutoLootEventOrBox(item_type))
		{
			return true;
		}
		return false;
	}

	// Normalizes an item name by lowercasing ASCII, trimming whitespace,
	// and stripping any trailing "+N" enhancement level suffix (e.g. "Dragon Armor +13" -> "dragon armor").
	inline std::string NormalizeItemNameForFilter(const char* raw)
	{
		if (raw == nullptr)
		{
			return std::string();
		}
		std::string s;
		while (*raw != '\0')
		{
			const unsigned char ch = static_cast<unsigned char>(*raw);
			s.push_back(static_cast<char>(std::tolower(ch)));
			++raw;
		}
		// Trim leading/trailing spaces
		size_t a = 0;
		while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
		size_t b = s.size();
		while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
		s = s.substr(a, b - a);

		// Strip trailing "+N" level suffix if present (e.g. "+0" .. "+15")
		const size_t plus_pos = s.rfind('+');
		if (plus_pos != std::string::npos && plus_pos + 1 < s.size())
		{
			bool all_digits = true;
			for (size_t i = plus_pos + 1; i < s.size(); ++i)
			{
				if (!std::isdigit(static_cast<unsigned char>(s[i])))
				{
					all_digits = false;
					break;
				}
			}
			if (all_digits)
			{
				size_t end_pos = plus_pos;
				while (end_pos > 0 && std::isspace(static_cast<unsigned char>(s[end_pos - 1]))) --end_pos;
				s.resize(end_pos);
			}
		}
		return s;
	}

	inline bool MatchesCustomItemNameFilter(
		const char* item_name,
		const std::vector<std::string>& custom_names)
	{
		if (item_name == nullptr || item_name[0] == '\0' || custom_names.empty())
		{
			return false;
		}
		const std::string norm_item = NormalizeItemNameForFilter(item_name);
		if (norm_item.empty())
		{
			return false;
		}
		for (size_t i = 0; i < custom_names.size(); ++i)
		{
			const std::string norm_filter = NormalizeItemNameForFilter(custom_names[i].c_str());
			if (!norm_filter.empty() && norm_item.find(norm_filter) != std::string::npos)
			{
				return true;
			}
		}
		return false;
	}

	inline bool ShouldAutoLootItemWithNames(
		uint32_t mask,
		int item_type,
		int option1,
		int ext_option,
		const char* item_name,
		const std::vector<std::string>& custom_names)
	{
		if (ShouldAutoLootItem(mask, item_type, option1, ext_option))
		{
			return true;
		}
		return MatchesCustomItemNameFilter(item_name, custom_names);
	}

	struct AutoLootDropCandidate
	{
		int item_key = -1;
		int item_type = -1;
		int option1 = 0;
		int ext_option = 0;
		const char* item_name = nullptr;
		float dist_sq = 0.0f;
		bool has_inventory_space = true;
	};

	inline int PickBestAutoLootKey(
		uint32_t mask,
		const AutoLootDropCandidate* candidates,
		int count,
		float max_dist_sq = 360000.0f, // 6 tiles (600 units)^2
		const std::vector<std::string>* custom_names = nullptr)
	{
		if ((mask == 0u && (custom_names == nullptr || custom_names->empty()))
			|| candidates == nullptr || count <= 0)
		{
			return -1;
		}
		int best_key = -1;
		float best_dist_sq = max_dist_sq + 1.0f;
		for (int i = 0; i < count; ++i)
		{
			const AutoLootDropCandidate& c = candidates[i];
			if (c.item_key < 0 || c.dist_sq > max_dist_sq)
			{
				continue;
			}
			if (!c.has_inventory_space && !IsAutoLootZen(c.item_type))
			{
				continue;
			}
			const bool match_cat = ShouldAutoLootItem(mask, c.item_type, c.option1, c.ext_option);
			const bool match_name = (custom_names != nullptr)
				&& MatchesCustomItemNameFilter(c.item_name, *custom_names);
			if (!match_cat && !match_name)
			{
				continue;
			}
			if (c.dist_sq < best_dist_sq)
			{
				best_dist_sq = c.dist_sq;
				best_key = c.item_key;
			}
		}
		return best_key;
	}
} // namespace mobile
} // namespace platform

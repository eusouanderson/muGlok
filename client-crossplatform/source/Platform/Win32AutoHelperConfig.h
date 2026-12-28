#pragma once

#include "Platform/MobileControls/MobileAutoLoot.h"

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace platform
{
namespace win32_helper
{
	struct Win32AutoHelperConfig
	{
		// Auto Attack settings
		bool auto_attack_enabled = false;
		int attack_range_tiles = 8;      // 3..12
		bool use_selected_skill = true;
		bool pvp_attack_players = false;
		bool auto_potion_hp = false;
		int auto_potion_hp_pct = 60;     // 20..90
		bool auto_potion_mp = false;
		int auto_potion_mp_pct = 35;     // 15..85

		// Auto Loot settings
		bool auto_loot_enabled = false;
		int loot_range_tiles = 6;        // 2..10
		uint32_t loot_mask =
			platform::mobile::kAutoLootZen
			| platform::mobile::kAutoLootJewels
			| platform::mobile::kAutoLootExcellent
			| platform::mobile::kAutoLootAncient
			| platform::mobile::kAutoLootPotions;
		std::vector<std::string> custom_item_names;
	};

	static constexpr size_t kMaxCustomLootNames = 24;

	inline int ClampInt(int v, int lo, int hi)
	{
		if (v < lo) return lo;
		if (v > hi) return hi;
		return v;
	}

	inline Win32AutoHelperConfig SanitizeConfig(const Win32AutoHelperConfig& in)
	{
		Win32AutoHelperConfig c = in;
		c.attack_range_tiles = ClampInt(c.attack_range_tiles, 3, 12);
		c.auto_potion_hp_pct = ClampInt(c.auto_potion_hp_pct, 20, 90);
		c.auto_potion_mp_pct = ClampInt(c.auto_potion_mp_pct, 15, 85);
		c.loot_range_tiles = ClampInt(c.loot_range_tiles, 2, 10);
		c.loot_mask &= 0x1FFu;
		if (c.custom_item_names.size() > kMaxCustomLootNames)
		{
			c.custom_item_names.resize(kMaxCustomLootNames);
		}
		return c;
	}

	inline bool AddCustomLootName(Win32AutoHelperConfig* cfg, const char* raw_name)
	{
		if (cfg == nullptr || raw_name == nullptr)
		{
			return false;
		}
		// Clean printable ASCII, trim spaces, strip optional +level suffix
		std::string cleaned;
		for (const char* p = raw_name; *p != '\0' && cleaned.size() < 36; ++p)
		{
			const unsigned char ch = static_cast<unsigned char>(*p);
			if (ch >= 32 && ch <= 126 && ch != '|' && ch != '\r' && ch != '\n')
			{
				cleaned.push_back(static_cast<char>(ch));
			}
		}
		size_t a = 0;
		while (a < cleaned.size() && std::isspace(static_cast<unsigned char>(cleaned[a]))) ++a;
		size_t b = cleaned.size();
		while (b > a && std::isspace(static_cast<unsigned char>(cleaned[b - 1]))) --b;
		cleaned = cleaned.substr(a, b - a);
		if (cleaned.empty() || cfg->custom_item_names.size() >= kMaxCustomLootNames)
		{
			return false;
		}
		const std::string norm_new = platform::mobile::NormalizeItemNameForFilter(cleaned.c_str());
		if (norm_new.empty())
		{
			return false;
		}
		for (size_t i = 0; i < cfg->custom_item_names.size(); ++i)
		{
			if (platform::mobile::NormalizeItemNameForFilter(cfg->custom_item_names[i].c_str()) == norm_new)
			{
				return false; // Already exists
			}
		}
		cfg->custom_item_names.push_back(cleaned);
		return true;
	}

	inline bool RemoveCustomLootName(Win32AutoHelperConfig* cfg, size_t index)
	{
		if (cfg == nullptr || index >= cfg->custom_item_names.size())
		{
			return false;
		}
		cfg->custom_item_names.erase(cfg->custom_item_names.begin() + static_cast<std::ptrdiff_t>(index));
		return true;
	}

	inline std::string SerializeConfigToIni(const Win32AutoHelperConfig& raw)
	{
		const Win32AutoHelperConfig c = SanitizeConfig(raw);
		std::string out = "[AutoHelper]\n";
		char buf[128];
		std::snprintf(buf, sizeof(buf), "AutoAttackEnabled=%d\n", c.auto_attack_enabled ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "AttackRangeTiles=%d\n", c.attack_range_tiles); out += buf;
		std::snprintf(buf, sizeof(buf), "UseSelectedSkill=%d\n", c.use_selected_skill ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "PvpAttackPlayers=%d\n", c.pvp_attack_players ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "AutoPotionHp=%d\n", c.auto_potion_hp ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "AutoPotionHpPct=%d\n", c.auto_potion_hp_pct); out += buf;
		std::snprintf(buf, sizeof(buf), "AutoPotionMp=%d\n", c.auto_potion_mp ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "AutoPotionMpPct=%d\n", c.auto_potion_mp_pct); out += buf;
		std::snprintf(buf, sizeof(buf), "AutoLootEnabled=%d\n", c.auto_loot_enabled ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "LootRangeTiles=%d\n", c.loot_range_tiles); out += buf;
		std::snprintf(buf, sizeof(buf), "LootMask=%u\n", static_cast<unsigned int>(c.loot_mask)); out += buf;
		out += "CustomItemNames=";
		for (size_t i = 0; i < c.custom_item_names.size(); ++i)
		{
			if (i > 0) out += "|";
			out += c.custom_item_names[i];
		}
		out += "\n";
		return out;
	}

	inline Win32AutoHelperConfig ParseConfigFromIni(const std::string& content)
	{
		Win32AutoHelperConfig c;
		size_t pos = 0;
		while (pos < content.size())
		{
			size_t nl = content.find('\n', pos);
			if (nl == std::string::npos) nl = content.size();
			std::string line = content.substr(pos, nl - pos);
			if (!line.empty() && line.back() == '\r') line.pop_back();
			pos = nl + 1;

			if (line.empty() || line[0] == '[' || line[0] == ';' || line[0] == '#') continue;
			const size_t eq = line.find('=');
			if (eq == std::string::npos) continue;
			const std::string key = line.substr(0, eq);
			const std::string val = line.substr(eq + 1);

			if (key == "AutoAttackEnabled") c.auto_attack_enabled = (val == "1");
			else if (key == "AttackRangeTiles") c.attack_range_tiles = std::atoi(val.c_str());
			else if (key == "UseSelectedSkill") c.use_selected_skill = (val == "1");
			else if (key == "PvpAttackPlayers") c.pvp_attack_players = (val == "1");
			else if (key == "AutoPotionHp") c.auto_potion_hp = (val == "1");
			else if (key == "AutoPotionHpPct") c.auto_potion_hp_pct = std::atoi(val.c_str());
			else if (key == "AutoPotionMp") c.auto_potion_mp = (val == "1");
			else if (key == "AutoPotionMpPct") c.auto_potion_mp_pct = std::atoi(val.c_str());
			else if (key == "AutoLootEnabled") c.auto_loot_enabled = (val == "1");
			else if (key == "LootRangeTiles") c.loot_range_tiles = std::atoi(val.c_str());
			else if (key == "LootMask") c.loot_mask = static_cast<uint32_t>(std::strtoul(val.c_str(), nullptr, 10));
			else if (key == "CustomItemNames")
			{
				c.custom_item_names.clear();
				size_t p = 0;
				while (p < val.size())
				{
					size_t sep = val.find('|', p);
					if (sep == std::string::npos) sep = val.size();
					const std::string token = val.substr(p, sep - p);
					AddCustomLootName(&c, token.c_str());
					p = sep + 1;
				}
			}
		}
		return SanitizeConfig(c);
	}

	inline bool LoadConfigFromFile(const char* path, Win32AutoHelperConfig* out_cfg)
	{
		if (path == nullptr || path[0] == '\0' || out_cfg == nullptr) return false;
		std::FILE* fp = std::fopen(path, "rb");
		if (fp == nullptr)
		{
			*out_cfg = Win32AutoHelperConfig{};
			return false;
		}
		std::string data;
		char buf[512];
		size_t n = 0;
		while ((n = std::fread(buf, 1, sizeof(buf), fp)) > 0)
		{
			data.append(buf, n);
			if (data.size() > 65536) break;
		}
		std::fclose(fp);
		*out_cfg = ParseConfigFromIni(data);
		return true;
	}

	inline bool SaveConfigToFile(const char* path, const Win32AutoHelperConfig& cfg)
	{
		if (path == nullptr || path[0] == '\0') return false;
		std::FILE* fp = std::fopen(path, "wb");
		if (fp == nullptr) return false;
		const std::string text = SerializeConfigToIni(cfg);
		const size_t written = std::fwrite(text.data(), 1, text.size(), fp);
		std::fclose(fp);
		return written == text.size();
	}
} // namespace win32_helper
} // namespace platform

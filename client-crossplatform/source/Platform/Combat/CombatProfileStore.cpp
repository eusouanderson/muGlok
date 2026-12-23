#include "Platform/Combat/CombatProfileStore.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace platform
{
namespace combat
{
	namespace
	{
		float ClampFloat(float v, float lo, float hi)
		{
			if (v < lo) return lo;
			if (v > hi) return hi;
			return v;
		}

		bool EqualsIgnoreCase(const char* a, const char* b)
		{
			if (a == nullptr || b == nullptr)
			{
				return false;
			}
			while (*a != '\0' && *b != '\0')
			{
				if (std::tolower(static_cast<unsigned char>(*a))
					!= std::tolower(static_cast<unsigned char>(*b)))
				{
					return false;
				}
				++a;
				++b;
			}
			return *a == '\0' && *b == '\0';
		}

		std::string Trim(const std::string& s)
		{
			size_t start = 0;
			while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
			{
				++start;
			}
			size_t end = s.size();
			while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
			{
				--end;
			}
			return s.substr(start, end - start);
		}

		bool ParseBool(const std::string& s, bool* out_val)
		{
			if (s == "1" || EqualsIgnoreCase(s.c_str(), "true"))
			{
				*out_val = true;
				return true;
			}
			if (s == "0" || EqualsIgnoreCase(s.c_str(), "false"))
			{
				*out_val = false;
				return true;
			}
			return false;
		}

		bool ParseInt32(const std::string& s, int32_t* out_val)
		{
			if (s.empty()) return false;
			char* end = nullptr;
			const long v = std::strtol(s.c_str(), &end, 10);
			if (end == s.c_str() || *end != '\0') return false;
			*out_val = static_cast<int32_t>(v);
			return true;
		}

		bool ParseInt64(const std::string& s, int64_t* out_val)
		{
			if (s.empty()) return false;
			char* end = nullptr;
			const long long v = std::strtoll(s.c_str(), &end, 10);
			if (end == s.c_str() || *end != '\0') return false;
			*out_val = static_cast<int64_t>(v);
			return true;
		}

		bool ParseFloat(const std::string& s, float* out_val)
		{
			if (s.empty()) return false;
			char* end = nullptr;
			const float v = std::strtof(s.c_str(), &end);
			if (end == s.c_str() || *end != '\0') return false;
			*out_val = v;
			return true;
		}
	} // namespace

	CombatProfileStore::CombatProfileStore()
	{
		ResetDefaults();
	}

	size_t CombatProfileStore::ModeIndex(CombatMode mode)
	{
		const size_t idx = static_cast<size_t>(mode);
		return idx < kCombatModeCount ? idx : 0;
	}

	CombatProfile CombatProfileStore::SanitizeProfile(const CombatProfile& profile)
	{
		CombatProfile p = profile;
		p.scan_range_tiles = ClampFloat(p.scan_range_tiles, 1.0f, 30.0f);
		p.hud_scale = ClampFloat(p.hud_scale, 0.65f, 1.35f);
		p.hud_opacity = ClampFloat(p.hud_opacity, 0.25f, 1.0f);
		if (p.combo.length > kMaxComboSequenceLength)
		{
			p.combo.length = kMaxComboSequenceLength;
		}
		if (p.combo.step_timeout_ms < 0)
		{
			p.combo.step_timeout_ms = 0;
		}
		return p;
	}

	void CombatProfileStore::ResetDefaults()
	{
		for (size_t i = 0; i < kCombatModeCount; ++i)
		{
			CombatProfile p;
			p.mode = static_cast<CombatMode>(i);
			profiles_[i] = p;
		}
		active_mode_ = CombatMode::PvE;
		character_key_[0] = '\0';
	}

	const CombatProfile& CombatProfileStore::GetProfile(CombatMode mode) const
	{
		return profiles_[ModeIndex(mode)];
	}

	void CombatProfileStore::SetProfile(const CombatProfile& profile)
	{
		const size_t idx = ModeIndex(profile.mode);
		profiles_[idx] = SanitizeProfile(profile);
		profiles_[idx].mode = static_cast<CombatMode>(idx);
	}

	void CombatProfileStore::SetActiveMode(CombatMode mode)
	{
		active_mode_ = static_cast<CombatMode>(ModeIndex(mode));
	}

	CombatMode CombatProfileStore::GetActiveMode() const
	{
		return active_mode_;
	}

	void CombatProfileStore::SetCharacterKey(const char* key)
	{
		if (key == nullptr)
		{
			character_key_[0] = '\0';
			return;
		}
		std::strncpy(character_key_, key, sizeof(character_key_) - 1);
		character_key_[sizeof(character_key_) - 1] = '\0';
	}

	const char* CombatProfileStore::GetCharacterKey() const
	{
		return character_key_;
	}

	const char* CombatProfileStore::ModeToString(CombatMode mode)
	{
		switch (mode)
		{
		case CombatMode::PvE: return "PvE";
		case CombatMode::PvP: return "PvP";
		case CombatMode::Arena: return "Arena";
		case CombatMode::GuildWar: return "GuildWar";
		case CombatMode::CastleSiege: return "CastleSiege";
		case CombatMode::BossHunt: return "BossHunt";
		default: return "PvE";
		}
	}

	bool CombatProfileStore::ModeFromString(const char* name, CombatMode* out_mode)
	{
		if (name == nullptr || out_mode == nullptr)
		{
			return false;
		}
		for (size_t i = 0; i < kCombatModeCount; ++i)
		{
			const CombatMode m = static_cast<CombatMode>(i);
			if (EqualsIgnoreCase(name, ModeToString(m)))
			{
				*out_mode = m;
				return true;
			}
		}
		return false;
	}

	bool CombatProfileStore::IsProtectedPath(const char* path)
	{
		if (path == nullptr || path[0] == '\0')
		{
			return false;
		}
		const char* base = path;
		for (const char* p = path; *p != '\0'; ++p)
		{
			if (*p == '/' || *p == '\\')
			{
				base = p + 1;
			}
		}
		return EqualsIgnoreCase(base, "client_runtime.ini");
	}

	std::string CombatProfileStore::SerializeToString() const
	{
		std::string out;
		out.reserve(1024);
		char line[160];

		out += "[Meta]\n";
		std::snprintf(line, sizeof(line), "ActiveMode=%s\n", ModeToString(active_mode_));
		out += line;
		std::snprintf(line, sizeof(line), "CharacterKey=%s\n\n", character_key_);
		out += line;

		for (size_t i = 0; i < kCombatModeCount; ++i)
		{
			const CombatProfile& p = profiles_[i];
			std::snprintf(line, sizeof(line), "[Profile.%s]\n", ModeToString(p.mode));
			out += line;
			std::snprintf(
				line,
				sizeof(line),
				"QuickSkills=%d,%d,%d,%d\n",
				p.quick_skill_ids[0],
				p.quick_skill_ids[1],
				p.quick_skill_ids[2],
				p.quick_skill_ids[3]);
			out += line;
			std::snprintf(line, sizeof(line), "AutoTarget=%d\n", p.auto_target_enabled ? 1 : 0);
			out += line;
			std::snprintf(line, sizeof(line), "LockManual=%d\n", p.lock_manual_target ? 1 : 0);
			out += line;
			std::snprintf(line, sizeof(line), "ScanRange=%.2f\n", p.scan_range_tiles);
			out += line;
			std::snprintf(line, sizeof(line), "HudScale=%.2f\n", p.hud_scale);
			out += line;
			std::snprintf(line, sizeof(line), "HudOpacity=%.2f\n", p.hud_opacity);
			out += line;
			std::snprintf(
				line,
				sizeof(line),
				"ComboSkills=%d,%d,%d\n",
				p.combo.skill_ids[0],
				p.combo.skill_ids[1],
				p.combo.skill_ids[2]);
			out += line;
			std::snprintf(line, sizeof(line), "ComboLength=%u\n", static_cast<unsigned>(p.combo.length));
			out += line;
			std::snprintf(
				line,
				sizeof(line),
				"ComboTimeoutMs=%lld\n",
				static_cast<long long>(p.combo.step_timeout_ms));
			out += line;
			std::snprintf(line, sizeof(line), "ComboPvE=%d\n", p.combo.enabled_in_pve ? 1 : 0);
			out += line;
			std::snprintf(line, sizeof(line), "ComboPvP=%d\n", p.combo.enabled_in_pvp ? 1 : 0);
			out += line;
			std::snprintf(line, sizeof(line), "ComboRepeatHeld=%d\n\n", p.combo.repeat_while_held ? 1 : 0);
			out += line;
		}
		return out;
	}

	bool CombatProfileStore::DeserializeFromString(const char* data, size_t len)
	{
		if (data == nullptr || len == 0)
		{
			return false;
		}

		bool recognized_any = false;
		bool in_meta = false;
		bool in_profile = false;
		CombatMode section_mode = CombatMode::PvE;

		size_t pos = 0;
		while (pos < len)
		{
			size_t line_end = pos;
			while (line_end < len && data[line_end] != '\n' && data[line_end] != '\r')
			{
				++line_end;
			}
			const std::string raw(data + pos, line_end - pos);
			pos = line_end;
			while (pos < len && (data[pos] == '\n' || data[pos] == '\r'))
			{
				++pos;
			}

			const std::string line = Trim(raw);
			if (line.empty() || line[0] == ';' || line[0] == '#')
			{
				continue;
			}

			if (line.front() == '[' && line.back() == ']')
			{
				const std::string section = Trim(line.substr(1, line.size() - 2));
				if (EqualsIgnoreCase(section.c_str(), "Meta"))
				{
					in_meta = true;
					in_profile = false;
					recognized_any = true;
				}
				else if (section.size() > 8 && EqualsIgnoreCase(section.substr(0, 8).c_str(), "Profile."))
				{
					CombatMode parsed_mode = CombatMode::PvE;
					if (ModeFromString(section.substr(8).c_str(), &parsed_mode))
					{
						in_meta = false;
						in_profile = true;
						section_mode = parsed_mode;
						recognized_any = true;
					}
					else
					{
						in_meta = false;
						in_profile = false;
					}
				}
				else
				{
					in_meta = false;
					in_profile = false;
				}
				continue;
			}

			const size_t eq = line.find('=');
			if (eq == std::string::npos)
			{
				continue;
			}
			const std::string key = Trim(line.substr(0, eq));
			const std::string val = Trim(line.substr(eq + 1));

			if (in_meta)
			{
				if (EqualsIgnoreCase(key.c_str(), "ActiveMode"))
				{
					CombatMode m = CombatMode::PvE;
					if (ModeFromString(val.c_str(), &m))
					{
						active_mode_ = m;
						recognized_any = true;
					}
				}
				else if (EqualsIgnoreCase(key.c_str(), "CharacterKey"))
				{
					SetCharacterKey(val.c_str());
					recognized_any = true;
				}
			}
			else if (in_profile)
			{
				CombatProfile& p = profiles_[ModeIndex(section_mode)];
				bool b = false;
				int32_t i32 = 0;
				int64_t i64 = 0;
				float f = 0.0f;

				if (EqualsIgnoreCase(key.c_str(), "QuickSkills"))
				{
					int32_t a0 = -1, a1 = -1, a2 = -1, a3 = -1;
					if (std::sscanf(val.c_str(), "%d,%d,%d,%d", &a0, &a1, &a2, &a3) == 4)
					{
						p.quick_skill_ids[0] = a0;
						p.quick_skill_ids[1] = a1;
						p.quick_skill_ids[2] = a2;
						p.quick_skill_ids[3] = a3;
						recognized_any = true;
					}
				}
				else if (EqualsIgnoreCase(key.c_str(), "AutoTarget") && ParseBool(val, &b))
				{
					p.auto_target_enabled = b;
					recognized_any = true;
				}
				else if (EqualsIgnoreCase(key.c_str(), "LockManual") && ParseBool(val, &b))
				{
					p.lock_manual_target = b;
					recognized_any = true;
				}
				else if (EqualsIgnoreCase(key.c_str(), "ScanRange") && ParseFloat(val, &f))
				{
					p.scan_range_tiles = f;
					recognized_any = true;
				}
				else if (EqualsIgnoreCase(key.c_str(), "HudScale") && ParseFloat(val, &f))
				{
					p.hud_scale = f;
					recognized_any = true;
				}
				else if (EqualsIgnoreCase(key.c_str(), "HudOpacity") && ParseFloat(val, &f))
				{
					p.hud_opacity = f;
					recognized_any = true;
				}
				else if (EqualsIgnoreCase(key.c_str(), "ComboSkills"))
				{
					int32_t s0 = -1, s1 = -1, s2 = -1;
					if (std::sscanf(val.c_str(), "%d,%d,%d", &s0, &s1, &s2) == 3)
					{
						p.combo.skill_ids[0] = s0;
						p.combo.skill_ids[1] = s1;
						p.combo.skill_ids[2] = s2;
						recognized_any = true;
					}
				}
				else if (EqualsIgnoreCase(key.c_str(), "ComboLength") && ParseInt32(val, &i32))
				{
					if (i32 >= 0)
					{
						p.combo.length = static_cast<size_t>(i32);
						recognized_any = true;
					}
				}
				else if (EqualsIgnoreCase(key.c_str(), "ComboTimeoutMs") && ParseInt64(val, &i64))
				{
					p.combo.step_timeout_ms = i64;
					recognized_any = true;
				}
				else if (EqualsIgnoreCase(key.c_str(), "ComboPvE") && ParseBool(val, &b))
				{
					p.combo.enabled_in_pve = b;
					recognized_any = true;
				}
				else if (EqualsIgnoreCase(key.c_str(), "ComboPvP") && ParseBool(val, &b))
				{
					p.combo.enabled_in_pvp = b;
					recognized_any = true;
				}
				else if (EqualsIgnoreCase(key.c_str(), "ComboRepeatHeld") && ParseBool(val, &b))
				{
					p.combo.repeat_while_held = b;
					recognized_any = true;
				}
			}
		}

		for (size_t i = 0; i < kCombatModeCount; ++i)
		{
			profiles_[i] = SanitizeProfile(profiles_[i]);
			profiles_[i].mode = static_cast<CombatMode>(i);
		}
		return recognized_any;
	}

	bool CombatProfileStore::SaveToFile(const char* path) const
	{
		if (path == nullptr || path[0] == '\0' || IsProtectedPath(path))
		{
			return false;
		}

		const std::string content = SerializeToString();
		const std::string tmp_path = std::string(path) + ".tmp";

		std::FILE* fp = std::fopen(tmp_path.c_str(), "wb");
		if (fp == nullptr)
		{
			return false;
		}

		const size_t written = std::fwrite(content.data(), 1, content.size(), fp);
		const int flush_rc = std::fflush(fp);
		const int close_rc = std::fclose(fp);
		if (written != content.size() || flush_rc != 0 || close_rc != 0)
		{
			std::remove(tmp_path.c_str());
			return false;
		}

		if (std::rename(tmp_path.c_str(), path) != 0)
		{
			std::remove(path);
			if (std::rename(tmp_path.c_str(), path) != 0)
			{
				std::remove(tmp_path.c_str());
				return false;
			}
		}
		return true;
	}

	bool CombatProfileStore::LoadFromFile(const char* path)
	{
		if (path == nullptr || path[0] == '\0')
		{
			return false;
		}

		std::FILE* fp = std::fopen(path, "rb");
		if (fp == nullptr)
		{
			return false;
		}

		std::string content;
		char buf[512];
		size_t n = 0;
		while ((n = std::fread(buf, 1, sizeof(buf), fp)) > 0)
		{
			content.append(buf, n);
			if (content.size() > 65536)
			{
				std::fclose(fp);
				return false;
			}
		}
		std::fclose(fp);

		return DeserializeFromString(content.data(), content.size());
	}
} // namespace combat
} // namespace platform

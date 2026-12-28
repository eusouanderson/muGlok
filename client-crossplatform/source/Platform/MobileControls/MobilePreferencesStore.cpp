#include "Platform/MobileControls/MobilePreferencesStore.h"
#include "Platform/Combat/CombatProfileStore.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace platform
{
namespace mobile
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
			if (a == nullptr || b == nullptr) return false;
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
			size_t a = 0;
			while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
			size_t b = s.size();
			while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
			return s.substr(a, b - a);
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

		bool ParseFloat(const std::string& s, float* out_val)
		{
			if (s.empty()) return false;
			char* end = nullptr;
			const float v = std::strtof(s.c_str(), &end);
			if (end == s.c_str() || *end != '\0') return false;
			*out_val = v;
			return true;
		}

		std::string FormatKeyValue(const char* key, const std::string& value)
		{
			return std::string(key) + "=" + value;
		}

		std::string FormatFloat(float v)
		{
			char buf[32];
			std::snprintf(buf, sizeof(buf), "%.2f", v);
			return std::string(buf);
		}

		std::string FormatUint(uint32_t v)
		{
			char buf[32];
			std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned int>(v));
			return std::string(buf);
		}

		bool ParseUint(const std::string& s, uint32_t* out_val)
		{
			if (s.empty()) return false;
			char* end = nullptr;
			const unsigned long v = std::strtoul(s.c_str(), &end, 10);
			if (end == s.c_str() || *end != '\0') return false;
			*out_val = static_cast<uint32_t>(v);
			return true;
		}

		std::string SanitizeSingleLine(const std::string& s, size_t max_len)
		{
			std::string out;
			out.reserve(s.size() < max_len ? s.size() : max_len);
			for (size_t i = 0; i < s.size() && out.size() < max_len; ++i)
			{
				const unsigned char ch = static_cast<unsigned char>(s[i]);
				if (ch >= 32 && ch <= 126 && ch != '\r' && ch != '\n')
				{
					out.push_back(static_cast<char>(ch));
				}
			}
			return out;
		}

		std::vector<std::string> SplitLines(const std::string& text)
		{
			std::vector<std::string> lines;
			size_t pos = 0;
			while (pos <= text.size())
			{
				const size_t nl = text.find('\n', pos);
				if (nl == std::string::npos)
				{
					if (pos < text.size())
					{
						std::string line = text.substr(pos);
						if (!line.empty() && line.back() == '\r') line.pop_back();
						lines.push_back(line);
					}
					break;
				}
				std::string line = text.substr(pos, nl - pos);
				if (!line.empty() && line.back() == '\r') line.pop_back();
				lines.push_back(line);
				pos = nl + 1;
			}
			return lines;
		}
	} // namespace

	MobilePreferences MobilePreferencesStore::Sanitize(const MobilePreferences& prefs)
	{
		MobilePreferences p = prefs;
		p.hud_scale = ClampFloat(p.hud_scale, 0.70f, 1.35f);
		p.hud_font_scale = ClampFloat(p.hud_font_scale, 0.70f, 1.60f);
		p.hud_opacity = ClampFloat(p.hud_opacity, 0.20f, 1.00f);
		p.ui_zoom = ClampFloat(p.ui_zoom, 1.00f, 1.35f);
		p.hud_color_theme = SanitizeHudColorTheme(static_cast<int>(p.hud_color_theme));
		p.saved_login_user = SanitizeSingleLine(p.saved_login_user, 16);
		p.saved_login_pass = SanitizeSingleLine(p.saved_login_pass, 20);
		if (!p.remember_login)
		{
			p.saved_login_user.clear();
			p.saved_login_pass.clear();
		}
		p.auto_loot_mask &= 0x1FFu;
		p.enhanced = platform::enhanced::SanitizeEnhancedSettings(p.enhanced);
		return p;
	}

	MobilePreferences MobilePreferencesStore::LoadFromIniString(const std::string& content)
	{
		MobilePreferences prefs;
		const std::vector<std::string> lines = SplitLines(content);
		for (size_t i = 0; i < lines.size(); ++i)
		{
			const std::string trimmed = Trim(lines[i]);
			if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#' || trimmed[0] == '[')
			{
				continue;
			}
			const size_t eq = trimmed.find('=');
			if (eq == std::string::npos)
			{
				continue;
			}
			const std::string key = Trim(trimmed.substr(0, eq));
			const std::string val = Trim(trimmed.substr(eq + 1));

			bool b = false;
			float f = 0.0f;
			if (EqualsIgnoreCase(key.c_str(), "MobileHudEnabled") && ParseBool(val, &b))
			{
				prefs.hud_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileHudScale") && ParseFloat(val, &f))
			{
				prefs.hud_scale = f;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileHudFontScale") && ParseFloat(val, &f))
			{
				prefs.hud_font_scale = f;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileHudOpacity") && ParseFloat(val, &f))
			{
				prefs.hud_opacity = f;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileUiZoom") && ParseFloat(val, &f))
			{
				prefs.ui_zoom = f;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileRememberLogin") && ParseBool(val, &b))
			{
				prefs.remember_login = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileSavedLoginUser"))
			{
				prefs.saved_login_user = val;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileSavedLoginPass"))
			{
				prefs.saved_login_pass = val;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileAutoLootEnabled") && ParseBool(val, &b))
			{
				prefs.auto_loot_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileAutoLootMask"))
			{
				uint32_t mask = 0;
				if (ParseUint(val, &mask))
				{
					prefs.auto_loot_mask = mask;
				}
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileEnhancedRemaster") && ParseBool(val, &b))
			{
				prefs.enhanced.remaster_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileEnhancedHudStyle"))
			{
				prefs.enhanced.hud_style = static_cast<platform::enhanced::EnhancedHudStyle>(std::atoi(val.c_str()));
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileEnhancedFogMode"))
			{
				prefs.enhanced.fog_mode = static_cast<platform::enhanced::EnhancedFogMode>(std::atoi(val.c_str()));
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileEnhancedSmoke") && ParseBool(val, &b))
			{
				prefs.enhanced.smoke_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileEnhancedParticles"))
			{
				prefs.enhanced.particles_quality = static_cast<platform::enhanced::EnhancedParticlesQuality>(std::atoi(val.c_str()));
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileEnhancedGlow") && ParseBool(val, &b))
			{
				prefs.enhanced.equipment_glow_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileEnhancedFpsOverlay") && ParseBool(val, &b))
			{
				prefs.enhanced.fps_overlay_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileJoystickFloating") && ParseBool(val, &b))
			{
				prefs.joystick_floating = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileAutoHidePhysicalInput") && ParseBool(val, &b))
			{
				prefs.auto_hide_on_physical_input = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileManualHudOverride") && ParseBool(val, &b))
			{
				prefs.manual_hud_override = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileActiveCombatMode"))
			{
				platform::combat::CombatMode mode = platform::combat::CombatMode::PvE;
				if (platform::combat::CombatProfileStore::ModeFromString(val.c_str(), &mode))
				{
					prefs.active_combat_mode = mode;
				}
			}
			else if (EqualsIgnoreCase(key.c_str(), "MobileHudColorTheme"))
			{
				HudColorTheme theme = HudColorTheme::ObsidianGold;
				if (HudColorThemeFromString(val.c_str(), &theme))
				{
					prefs.hud_color_theme = theme;
				}
			}
		}
		return Sanitize(prefs);
	}

	bool MobilePreferencesStore::LoadFromIniFile(const char* path, MobilePreferences* out_prefs)
	{
		if (path == nullptr || path[0] == '\0' || out_prefs == nullptr)
		{
			return false;
		}
		std::FILE* fp = std::fopen(path, "rb");
		if (fp == nullptr)
		{
			*out_prefs = MobilePreferences{};
			return false;
		}
		std::string content;
		char buf[512];
		size_t n = 0;
		while ((n = std::fread(buf, 1, sizeof(buf), fp)) > 0)
		{
			content.append(buf, n);
			if (content.size() > 131072)
			{
				std::fclose(fp);
				return false;
			}
		}
		std::fclose(fp);
		*out_prefs = LoadFromIniString(content);
		return true;
	}

	std::string MobilePreferencesStore::MergeIntoIniString(
		const std::string& existing_ini,
		const MobilePreferences& raw_prefs)
	{
		const MobilePreferences prefs = Sanitize(raw_prefs);
		constexpr size_t kKeyCount = 22;
		const char* kKeys[kKeyCount] = {
			"MobileHudEnabled",
			"MobileHudScale",
			"MobileHudFontScale",
			"MobileHudOpacity",
			"MobileUiZoom",
			"MobileJoystickFloating",
			"MobileAutoHidePhysicalInput",
			"MobileManualHudOverride",
			"MobileActiveCombatMode",
			"MobileHudColorTheme",
			"MobileRememberLogin",
			"MobileSavedLoginUser",
			"MobileSavedLoginPass",
			"MobileAutoLootEnabled",
			"MobileAutoLootMask",
			"MobileEnhancedRemaster",
			"MobileEnhancedHudStyle",
			"MobileEnhancedFogMode",
			"MobileEnhancedSmoke",
			"MobileEnhancedParticles",
			"MobileEnhancedGlow",
			"MobileEnhancedFpsOverlay"
		};
		const std::string kValues[kKeyCount] = {
			prefs.hud_enabled ? "1" : "0",
			FormatFloat(prefs.hud_scale),
			FormatFloat(prefs.hud_font_scale),
			FormatFloat(prefs.hud_opacity),
			FormatFloat(prefs.ui_zoom),
			prefs.joystick_floating ? "1" : "0",
			prefs.auto_hide_on_physical_input ? "1" : "0",
			prefs.manual_hud_override ? "1" : "0",
			platform::combat::CombatProfileStore::ModeToString(prefs.active_combat_mode),
			HudColorThemeToString(prefs.hud_color_theme),
			prefs.remember_login ? "1" : "0",
			prefs.saved_login_user,
			prefs.saved_login_pass,
			prefs.auto_loot_enabled ? "1" : "0",
			FormatUint(prefs.auto_loot_mask),
			prefs.enhanced.remaster_enabled ? "1" : "0",
			FormatUint(static_cast<uint32_t>(prefs.enhanced.hud_style)),
			FormatUint(static_cast<uint32_t>(prefs.enhanced.fog_mode)),
			prefs.enhanced.smoke_enabled ? "1" : "0",
			FormatUint(static_cast<uint32_t>(prefs.enhanced.particles_quality)),
			prefs.enhanced.equipment_glow_enabled ? "1" : "0",
			prefs.enhanced.fps_overlay_enabled ? "1" : "0"
		};
		bool replaced[kKeyCount] = {
			false, false, false, false, false,
			false, false, false, false, false,
			false, false, false, false, false,
			false, false, false, false, false,
			false, false
		};

		std::vector<std::string> lines = SplitLines(existing_ini);
		for (size_t i = 0; i < lines.size(); ++i)
		{
			const std::string trimmed = Trim(lines[i]);
			const size_t eq = trimmed.find('=');
			if (eq == std::string::npos || trimmed[0] == ';' || trimmed[0] == '#' || trimmed[0] == '[')
			{
				continue;
			}
			const std::string key = Trim(trimmed.substr(0, eq));
			for (size_t k = 0; k < kKeyCount; ++k)
			{
				if (EqualsIgnoreCase(key.c_str(), kKeys[k]))
				{
					lines[i] = FormatKeyValue(kKeys[k], kValues[k]);
					replaced[k] = true;
					break;
				}
			}
		}

		for (size_t k = 0; k < kKeyCount; ++k)
		{
			if (!replaced[k])
			{
				lines.push_back(FormatKeyValue(kKeys[k], kValues[k]));
			}
		}

		std::string out;
		for (size_t i = 0; i < lines.size(); ++i)
		{
			out += lines[i];
			out += "\n";
		}
		return out;
	}

	bool MobilePreferencesStore::SavePreservingIniFile(
		const char* path,
		const MobilePreferences& prefs)
	{
		if (path == nullptr || path[0] == '\0')
		{
			return false;
		}
		std::string existing;
		std::FILE* rfp = std::fopen(path, "rb");
		if (rfp != nullptr)
		{
			char buf[512];
			size_t n = 0;
			while ((n = std::fread(buf, 1, sizeof(buf), rfp)) > 0)
			{
				existing.append(buf, n);
				if (existing.size() > 131072)
				{
					std::fclose(rfp);
					return false;
				}
			}
			std::fclose(rfp);
		}

		const std::string merged = MergeIntoIniString(existing, prefs);
		const std::string tmp_path = std::string(path) + ".tmp";
		std::FILE* wfp = std::fopen(tmp_path.c_str(), "wb");
		if (wfp == nullptr)
		{
			return false;
		}
		const size_t written = std::fwrite(merged.data(), 1, merged.size(), wfp);
		const int flush_rc = std::fflush(wfp);
		const int close_rc = std::fclose(wfp);
		if (written != merged.size() || flush_rc != 0 || close_rc != 0)
		{
			std::remove(tmp_path.c_str());
			return false;
		}
		if (std::rename(tmp_path.c_str(), path) != 0)
		{
			std::remove(path);
			if (std::rename(tmp_path.c_str(), path) != 0)
			{
				// Fallback to direct write on filesystems where cross-rename fails.
				std::remove(tmp_path.c_str());
				std::FILE* dfp = std::fopen(path, "wb");
				if (dfp == nullptr)
				{
					return false;
				}
				const size_t dw = std::fwrite(merged.data(), 1, merged.size(), dfp);
				const int df = std::fflush(dfp);
				const int dc = std::fclose(dfp);
				if (dw != merged.size() || df != 0 || dc != 0)
				{
					return false;
				}
			}
		}
		return true;
	}
} // namespace mobile
} // namespace platform

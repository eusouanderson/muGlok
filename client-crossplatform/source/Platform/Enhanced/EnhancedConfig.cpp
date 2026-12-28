#include "Platform/Enhanced/EnhancedConfig.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace platform
{
namespace enhanced
{
	namespace
	{
		const char* kDefaultWin32Path = ".\\enhanced_config.ini";

		bool g_initialized = false;
		bool g_is_android = false;
		std::string g_config_path;
		EnhancedSettings g_settings;
		EnhancedSaveCallback g_save_cb = nullptr;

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
			if (s == "1" || EqualsIgnoreCase(s.c_str(), "true") || EqualsIgnoreCase(s.c_str(), "on"))
			{
				*out_val = true;
				return true;
			}
			if (s == "0" || EqualsIgnoreCase(s.c_str(), "false") || EqualsIgnoreCase(s.c_str(), "off"))
			{
				*out_val = false;
				return true;
			}
			return false;
		}
	} // namespace

	EnhancedSettings MakeDefaultEnhancedSettings(bool is_android)
	{
		EnhancedSettings s;
		s.remaster_enabled = false;
		s.hud_style = EnhancedHudStyle::Modern;
		s.fog_mode = EnhancedFogMode::Simple;
		s.smoke_enabled = !is_android;
		s.particles_quality = is_android ? EnhancedParticlesQuality::Low : EnhancedParticlesQuality::Medium;
		s.equipment_glow_enabled = true;
		s.fps_overlay_enabled = false;
		return s;
	}

	EnhancedSettings SanitizeEnhancedSettings(const EnhancedSettings& raw)
	{
		EnhancedSettings s = raw;
		const int hud = static_cast<int>(s.hud_style);
		if (hud < 0 || hud > 1) s.hud_style = EnhancedHudStyle::Modern;
		const int fog = static_cast<int>(s.fog_mode);
		if (fog < 0 || fog > 2) s.fog_mode = EnhancedFogMode::Simple;
		const int pq = static_cast<int>(s.particles_quality);
		if (pq < 0 || pq > 3) s.particles_quality = EnhancedParticlesQuality::Medium;
		return s;
	}

	std::string SerializeEnhancedSettingsToIni(const EnhancedSettings& raw)
	{
		const EnhancedSettings s = SanitizeEnhancedSettings(raw);
		std::string out = "[Enhanced]\n";
		char buf[128];
		std::snprintf(buf, sizeof(buf), "RemasterEnabled=%d\n", s.remaster_enabled ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "HudStyle=%d\n", static_cast<int>(s.hud_style)); out += buf;
		std::snprintf(buf, sizeof(buf), "FogMode=%d\n", static_cast<int>(s.fog_mode)); out += buf;
		std::snprintf(buf, sizeof(buf), "SmokeEnabled=%d\n", s.smoke_enabled ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "ParticlesQuality=%d\n", static_cast<int>(s.particles_quality)); out += buf;
		std::snprintf(buf, sizeof(buf), "EquipmentGlowEnabled=%d\n", s.equipment_glow_enabled ? 1 : 0); out += buf;
		std::snprintf(buf, sizeof(buf), "FpsOverlayEnabled=%d\n", s.fps_overlay_enabled ? 1 : 0); out += buf;
		return out;
	}

	EnhancedSettings ParseEnhancedSettingsFromIni(const std::string& content, bool is_android)
	{
		EnhancedSettings s = MakeDefaultEnhancedSettings(is_android);
		size_t pos = 0;
		while (pos < content.size())
		{
			size_t nl = content.find('\n', pos);
			if (nl == std::string::npos) nl = content.size();
			std::string line = Trim(content.substr(pos, nl - pos));
			pos = nl + 1;

			if (line.empty() || line[0] == '[' || line[0] == ';' || line[0] == '#') continue;
			const size_t eq = line.find('=');
			if (eq == std::string::npos) continue;
			const std::string key = Trim(line.substr(0, eq));
			const std::string val = Trim(line.substr(eq + 1));

			bool b = false;
			if (EqualsIgnoreCase(key.c_str(), "RemasterEnabled") && ParseBool(val, &b))
			{
				s.remaster_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "HudStyle"))
			{
				if (EqualsIgnoreCase(val.c_str(), "classic")) s.hud_style = EnhancedHudStyle::Classic;
				else if (EqualsIgnoreCase(val.c_str(), "modern")) s.hud_style = EnhancedHudStyle::Modern;
				else s.hud_style = static_cast<EnhancedHudStyle>(std::atoi(val.c_str()));
			}
			else if (EqualsIgnoreCase(key.c_str(), "FogMode"))
			{
				if (EqualsIgnoreCase(val.c_str(), "off")) s.fog_mode = EnhancedFogMode::Off;
				else if (EqualsIgnoreCase(val.c_str(), "simple")) s.fog_mode = EnhancedFogMode::Simple;
				else if (EqualsIgnoreCase(val.c_str(), "enhanced")) s.fog_mode = EnhancedFogMode::Enhanced;
				else s.fog_mode = static_cast<EnhancedFogMode>(std::atoi(val.c_str()));
			}
			else if (EqualsIgnoreCase(key.c_str(), "SmokeEnabled") && ParseBool(val, &b))
			{
				s.smoke_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "ParticlesQuality"))
			{
				if (EqualsIgnoreCase(val.c_str(), "off")) s.particles_quality = EnhancedParticlesQuality::Off;
				else if (EqualsIgnoreCase(val.c_str(), "low")) s.particles_quality = EnhancedParticlesQuality::Low;
				else if (EqualsIgnoreCase(val.c_str(), "medium")) s.particles_quality = EnhancedParticlesQuality::Medium;
				else if (EqualsIgnoreCase(val.c_str(), "high")) s.particles_quality = EnhancedParticlesQuality::High;
				else s.particles_quality = static_cast<EnhancedParticlesQuality>(std::atoi(val.c_str()));
			}
			else if (EqualsIgnoreCase(key.c_str(), "EquipmentGlowEnabled") && ParseBool(val, &b))
			{
				s.equipment_glow_enabled = b;
			}
			else if (EqualsIgnoreCase(key.c_str(), "FpsOverlayEnabled") && ParseBool(val, &b))
			{
				s.fps_overlay_enabled = b;
			}
		}
		return SanitizeEnhancedSettings(s);
	}

	bool LoadEnhancedSettingsFromFile(const char* path, EnhancedSettings* out_settings, bool is_android)
	{
		if (path == nullptr || path[0] == '\0' || out_settings == nullptr)
		{
			return false;
		}
		std::FILE* fp = std::fopen(path, "rb");
		if (fp == nullptr)
		{
			*out_settings = MakeDefaultEnhancedSettings(is_android);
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
		*out_settings = ParseEnhancedSettingsFromIni(data, is_android);
		return true;
	}

	bool SaveEnhancedSettingsToFile(const char* path, const EnhancedSettings& settings)
	{
		if (path == nullptr || path[0] == '\0')
		{
			return false;
		}
		std::FILE* fp = std::fopen(path, "wb");
		if (fp == nullptr)
		{
			return false;
		}
		const std::string text = SerializeEnhancedSettingsToIni(settings);
		const size_t written = std::fwrite(text.data(), 1, text.size(), fp);
		std::fclose(fp);
		return written == text.size();
	}

	const char* HudStyleToLabel(EnhancedHudStyle style)
	{
		return (style == EnhancedHudStyle::Modern) ? "Modern" : "Classic";
	}

	const char* FogModeToLabel(EnhancedFogMode mode)
	{
		switch (mode)
		{
		case EnhancedFogMode::Off: return "OFF";
		case EnhancedFogMode::Simple: return "Simple";
		case EnhancedFogMode::Enhanced: return "Enhanced";
		default: return "Simple";
		}
	}

	const char* ParticlesQualityToLabel(EnhancedParticlesQuality q)
	{
		switch (q)
		{
		case EnhancedParticlesQuality::Off: return "OFF";
		case EnhancedParticlesQuality::Low: return "Low";
		case EnhancedParticlesQuality::Medium: return "Medium";
		case EnhancedParticlesQuality::High: return "High";
		default: return "Medium";
		}
	}

	EnhancedHudStyle CycleHudStyle(EnhancedHudStyle style)
	{
		return (style == EnhancedHudStyle::Classic) ? EnhancedHudStyle::Modern : EnhancedHudStyle::Classic;
	}

	EnhancedFogMode CycleFogMode(EnhancedFogMode mode)
	{
		const int next = (static_cast<int>(mode) + 1) % 3;
		return static_cast<EnhancedFogMode>(next);
	}

	EnhancedParticlesQuality CycleParticlesQuality(EnhancedParticlesQuality q)
	{
		const int next = (static_cast<int>(q) + 1) % 4;
		return static_cast<EnhancedParticlesQuality>(next);
	}

	void InitializeEnhancedSettings(const char* file_path, bool is_android)
	{
		g_is_android = is_android;
		g_config_path = (file_path != nullptr && file_path[0] != '\0') ? file_path : "";
		if (!g_config_path.empty())
		{
			LoadEnhancedSettingsFromFile(g_config_path.c_str(), &g_settings, is_android);
		}
		else
		{
			g_settings = MakeDefaultEnhancedSettings(is_android);
		}
		g_initialized = true;
	}

	void SetEnhancedSaveCallback(EnhancedSaveCallback cb)
	{
		g_save_cb = cb;
	}

	void ApplyEnhancedSettingsMemoryOnly(const EnhancedSettings& settings)
	{
		g_settings = SanitizeEnhancedSettings(settings);
		g_initialized = true;
	}

	const EnhancedSettings& GetEnhancedSettings()
	{
		if (!g_initialized)
		{
#if defined(__ANDROID__)
			g_is_android = true;
			g_settings = MakeDefaultEnhancedSettings(true);
			g_initialized = true;
#else
			InitializeEnhancedSettings(kDefaultWin32Path, false);
#endif
		}
		return g_settings;
	}

	void SetAndSaveEnhancedSettings(const EnhancedSettings& settings)
	{
		g_settings = SanitizeEnhancedSettings(settings);
		g_initialized = true;
#if !defined(__ANDROID__)
		const char* path = !g_config_path.empty() ? g_config_path.c_str() : kDefaultWin32Path;
		SaveEnhancedSettingsToFile(path, g_settings);
#else
		if (!g_config_path.empty())
		{
			SaveEnhancedSettingsToFile(g_config_path.c_str(), g_settings);
		}
#endif
		if (g_save_cb != nullptr)
		{
			g_save_cb(g_settings);
		}
	}
} // namespace enhanced
} // namespace platform

#pragma once

#include <cstdint>
#include <string>

namespace platform
{
namespace enhanced
{
	enum class EnhancedHudStyle : uint8_t
	{
		Classic = 0,
		Modern = 1
	};

	enum class EnhancedFogMode : uint8_t
	{
		Off = 0,
		Simple = 1,
		Enhanced = 2
	};

	enum class EnhancedParticlesQuality : uint8_t
	{
		Off = 0,
		Low = 1,
		Medium = 2,
		High = 3
	};

	struct EnhancedSettings
	{
		bool remaster_enabled = false;
		EnhancedHudStyle hud_style = EnhancedHudStyle::Modern;
		EnhancedFogMode fog_mode = EnhancedFogMode::Simple;
		bool smoke_enabled = true;
		EnhancedParticlesQuality particles_quality = EnhancedParticlesQuality::Medium;
		bool equipment_glow_enabled = true;
		bool fps_overlay_enabled = false;
	};

	EnhancedSettings MakeDefaultEnhancedSettings(bool is_android);
	EnhancedSettings SanitizeEnhancedSettings(const EnhancedSettings& settings);

	std::string SerializeEnhancedSettingsToIni(const EnhancedSettings& settings);
	EnhancedSettings ParseEnhancedSettingsFromIni(const std::string& content, bool is_android = false);

	bool LoadEnhancedSettingsFromFile(const char* path, EnhancedSettings* out_settings, bool is_android = false);
	bool SaveEnhancedSettingsToFile(const char* path, const EnhancedSettings& settings);

	const char* HudStyleToLabel(EnhancedHudStyle style);
	const char* FogModeToLabel(EnhancedFogMode mode);
	const char* ParticlesQualityToLabel(EnhancedParticlesQuality q);

	EnhancedHudStyle CycleHudStyle(EnhancedHudStyle style);
	EnhancedFogMode CycleFogMode(EnhancedFogMode mode);
	EnhancedParticlesQuality CycleParticlesQuality(EnhancedParticlesQuality q);

	using EnhancedSaveCallback = void (*)(const EnhancedSettings& settings);

	void InitializeEnhancedSettings(const char* file_path, bool is_android);
	void SetEnhancedSaveCallback(EnhancedSaveCallback cb);
	void ApplyEnhancedSettingsMemoryOnly(const EnhancedSettings& settings);
	const EnhancedSettings& GetEnhancedSettings();
	void SetAndSaveEnhancedSettings(const EnhancedSettings& settings);

	// ENH-004: Zero-overhead inline guards. When remaster_enabled == false,
	// all sub-modules short-circuit immediately with zero allocations or per-frame work.
	inline bool IsEnhancedActive()
	{
		return GetEnhancedSettings().remaster_enabled;
	}

	inline bool IsModernHudActive()
	{
		const EnhancedSettings& s = GetEnhancedSettings();
		return s.remaster_enabled && s.hud_style == EnhancedHudStyle::Modern;
	}

	inline bool IsEnhancedFogActive()
	{
		const EnhancedSettings& s = GetEnhancedSettings();
		return s.remaster_enabled && s.fog_mode != EnhancedFogMode::Off;
	}

	inline bool IsEnhancedSmokeActive()
	{
		const EnhancedSettings& s = GetEnhancedSettings();
		return s.remaster_enabled && s.smoke_enabled;
	}

	inline bool IsEnhancedParticlesActive()
	{
		const EnhancedSettings& s = GetEnhancedSettings();
		return s.remaster_enabled && s.particles_quality != EnhancedParticlesQuality::Off;
	}

	inline bool IsEnhancedEquipmentGlowActive()
	{
		const EnhancedSettings& s = GetEnhancedSettings();
		return s.remaster_enabled && s.equipment_glow_enabled;
	}

	inline bool IsFpsOverlayEnabled()
	{
		return GetEnhancedSettings().fps_overlay_enabled;
	}
} // namespace enhanced
} // namespace platform

#include "Platform/Enhanced/EnhancedConfig.h"

#include <cstdio>
#include <string>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool cond, const char* msg)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL: %s\n", msg);
		}
	}
}

int main()
{
	using namespace platform::enhanced;

	// Defaults PC vs Android
	const EnhancedSettings pc_def = MakeDefaultEnhancedSettings(false);
	Check(!pc_def.remaster_enabled, "PC default remaster_enabled=false for M0 baseline");
	Check(pc_def.smoke_enabled == true, "PC default smoke_enabled=true");
	Check(pc_def.particles_quality == EnhancedParticlesQuality::Medium, "PC default particles=Medium");

	const EnhancedSettings and_def = MakeDefaultEnhancedSettings(true);
	Check(!and_def.remaster_enabled, "Android default remaster_enabled=false for M0 baseline");
	Check(and_def.smoke_enabled == false, "Android default smoke_enabled=false (Q-02)");
	Check(and_def.particles_quality == EnhancedParticlesQuality::Low, "Android default particles=Low (Q-02)");

	// Zero-overhead guards when remaster_enabled == false
	EnhancedSettings off = pc_def;
	off.remaster_enabled = false;
	off.hud_style = EnhancedHudStyle::Modern;
	off.fog_mode = EnhancedFogMode::Enhanced;
	off.smoke_enabled = true;
	off.particles_quality = EnhancedParticlesQuality::High;
	off.equipment_glow_enabled = true;
	ApplyEnhancedSettingsMemoryOnly(off);
	Check(!IsEnhancedActive(), "IsEnhancedActive false when master off");
	Check(!IsModernHudActive(), "IsModernHudActive false when master off");
	Check(!IsEnhancedFogActive(), "IsEnhancedFogActive false when master off");
	Check(!IsEnhancedSmokeActive(), "IsEnhancedSmokeActive false when master off");
	Check(!IsEnhancedParticlesActive(), "IsEnhancedParticlesActive false when master off");
	Check(!IsEnhancedEquipmentGlowActive(), "IsEnhancedEquipmentGlowActive false when master off");

	// Active guards when remaster_enabled == true
	EnhancedSettings on = off;
	on.remaster_enabled = true;
	on.fps_overlay_enabled = true;
	ApplyEnhancedSettingsMemoryOnly(on);
	Check(IsEnhancedActive(), "IsEnhancedActive true when master on");
	Check(IsModernHudActive(), "IsModernHudActive true");
	Check(IsEnhancedFogActive(), "IsEnhancedFogActive true");
	Check(IsEnhancedSmokeActive(), "IsEnhancedSmokeActive true");
	Check(IsEnhancedParticlesActive(), "IsEnhancedParticlesActive true");
	Check(IsEnhancedEquipmentGlowActive(), "IsEnhancedEquipmentGlowActive true");
	Check(IsFpsOverlayEnabled(), "IsFpsOverlayEnabled true");

	// INI Round-trip
	const std::string ini = SerializeEnhancedSettingsToIni(on);
	const EnhancedSettings parsed = ParseEnhancedSettingsFromIni(ini, false);
	Check(parsed.remaster_enabled == true, "roundtrip remaster_enabled");
	Check(parsed.hud_style == EnhancedHudStyle::Modern, "roundtrip hud_style");
	Check(parsed.fog_mode == EnhancedFogMode::Enhanced, "roundtrip fog_mode");
	Check(parsed.smoke_enabled == true, "roundtrip smoke_enabled");
	Check(parsed.particles_quality == EnhancedParticlesQuality::High, "roundtrip particles_quality");
	Check(parsed.equipment_glow_enabled == true, "roundtrip equipment_glow_enabled");
	Check(parsed.fps_overlay_enabled == true, "roundtrip fps_overlay_enabled");

	// String tokens & out-of-range sanitize
	const EnhancedSettings txt = ParseEnhancedSettingsFromIni(
		"RemasterEnabled=on\nHudStyle=classic\nFogMode=99\nSmokeEnabled=off\nParticlesQuality=low\nEquipmentGlowEnabled=0\n",
		false);
	Check(txt.remaster_enabled == true, "parses 'on'");
	Check(txt.hud_style == EnhancedHudStyle::Classic, "parses 'classic'");
	Check(txt.fog_mode == EnhancedFogMode::Simple, "sanitizes out-of-range FogMode to Simple");
	Check(txt.smoke_enabled == false, "parses 'off'");
	Check(txt.particles_quality == EnhancedParticlesQuality::Low, "parses 'low'");
	Check(txt.equipment_glow_enabled == false, "parses '0'");

	// Cycle helpers
	Check(CycleHudStyle(EnhancedHudStyle::Classic) == EnhancedHudStyle::Modern, "cycle hud Classic->Modern");
	Check(CycleHudStyle(EnhancedHudStyle::Modern) == EnhancedHudStyle::Classic, "cycle hud Modern->Classic");
	Check(CycleFogMode(EnhancedFogMode::Enhanced) == EnhancedFogMode::Off, "cycle fog wraps to Off");
	Check(CycleParticlesQuality(EnhancedParticlesQuality::High) == EnhancedParticlesQuality::Off, "cycle particles wraps to Off");

	if (g_failures == 0)
	{
		std::printf("EnhancedConfigTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "EnhancedConfigTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

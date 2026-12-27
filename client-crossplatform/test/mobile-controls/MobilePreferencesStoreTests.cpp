#include "Platform/MobileControls/MobileInputDevicePolicy.h"
#include "Platform/MobileControls/MobilePreferencesStore.h"

#include <cmath>
#include <cstdio>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool cond, const char* label)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL: %s\n", label);
		}
	}

	using platform::combat::CombatMode;
	using platform::mobile::ActiveInputDevice;
	using platform::mobile::MobileInputDevicePolicy;
	using platform::mobile::MobilePreferences;
	using platform::mobile::MobilePreferencesStore;

	void TestInputDevicePolicy()
	{
		MobileInputDevicePolicy policy;
		Check(policy.GetLastDevice() == ActiveInputDevice::Touch, "defaults to Touch");
		Check(policy.ShouldShowTouchHud(true, true, false), "shows HUD on Touch");

		policy.OnPhysicalMouseInput();
		Check(policy.GetLastDevice() == ActiveInputDevice::PhysicalMouse, "switches to PhysicalMouse");
		Check(!policy.ShouldShowTouchHud(true, true, false), "auto-hides on mouse when enabled and no override");
		Check(policy.ShouldShowTouchHud(true, true, true), "manual override keeps HUD visible on mouse");
		Check(!policy.ShouldShowTouchHud(false, false, true), "disabled HUD stays hidden");

		policy.OnPhysicalKeyboardInput();
		Check(!policy.ShouldShowTouchHud(true, true, false), "auto-hides on physical keyboard");
		policy.OnTouchInput();
		Check(policy.ShouldShowTouchHud(true, true, false), "restores HUD on touch input");
	}

	void TestPreferencesPreserveServerKeys()
	{
		const std::string base_ini =
			"[Login]\n"
			"ProtocolProfile=openmu_s6\n"
			"ConnectServerHost=127.0.0.1\n"
			"ConnectServerPort=44405\n"
			"Resolution=13\n"
			"WindowMode=1\n";

		MobilePreferences prefs;
		prefs.hud_enabled = true;
		prefs.hud_scale = 5.0f;      // clamped 1.35
		prefs.hud_font_scale = 2.5f; // clamped 1.60
		prefs.hud_opacity = 0.0f;    // clamped 0.20
		prefs.joystick_floating = true;
		prefs.auto_hide_on_physical_input = true;
		prefs.manual_hud_override = false;
		prefs.active_combat_mode = CombatMode::BossHunt;
		prefs.hud_color_theme = platform::mobile::HudColorTheme::SapphireIce;

		const std::string merged = MobilePreferencesStore::MergeIntoIniString(base_ini, prefs);
		Check(merged.find("ProtocolProfile=openmu_s6") != std::string::npos, "ProtocolProfile preserved");
		Check(merged.find("ConnectServerHost=127.0.0.1") != std::string::npos, "ConnectServerHost preserved");
		Check(merged.find("ConnectServerPort=44405") != std::string::npos, "ConnectServerPort preserved");
		Check(merged.find("Resolution=13") != std::string::npos, "Resolution preserved");
		Check(merged.find("WindowMode=1") != std::string::npos, "WindowMode preserved");
		Check(merged.find("MobileHudColorTheme=sapphire") != std::string::npos, "MobileHudColorTheme written");
		Check(merged.find("MobileHudFontScale=1.60") != std::string::npos, "MobileHudFontScale clamped and written");

		const MobilePreferences parsed = MobilePreferencesStore::LoadFromIniString(merged);
		Check(std::fabs(parsed.hud_scale - 1.35f) < 0.01f, "hud_scale clamped max");
		Check(std::fabs(parsed.hud_font_scale - 1.60f) < 0.01f, "hud_font_scale clamped max");
		Check(std::fabs(parsed.hud_opacity - 0.20f) < 0.01f, "hud_opacity clamped min");

		const MobilePreferences lowFont = MobilePreferencesStore::LoadFromIniString("MobileHudFontScale=0.10\n");
		Check(std::fabs(lowFont.hud_font_scale - 0.70f) < 0.01f, "hud_font_scale clamped min 0.70");
		Check(parsed.joystick_floating && parsed.auto_hide_on_physical_input && !parsed.manual_hud_override, "booleans round-tripped");
		Check(parsed.active_combat_mode == CombatMode::BossHunt, "combat mode round-tripped");
		Check(parsed.hud_color_theme == platform::mobile::HudColorTheme::SapphireIce, "color theme round-tripped");

		const MobilePreferences unknownTheme = MobilePreferencesStore::LoadFromIniString("MobileHudColorTheme=unknown_xyz\n");
		Check(unknownTheme.hud_color_theme == platform::mobile::HudColorTheme::ObsidianGold, "unknown color theme falls back to ObsidianGold");

		for (int i = 0; i < platform::mobile::kHudColorThemeCount; ++i)
		{
			const auto t = static_cast<platform::mobile::HudColorTheme>(i);
			const auto& pal = platform::mobile::GetHudThemePalette(t);
			platform::mobile::HudColorTheme parsed_t = platform::mobile::HudColorTheme::ObsidianGold;
			Check(platform::mobile::HudColorThemeFromString(pal.config_name, &parsed_t) && parsed_t == t, "palette round-trip");
			Check(pal.display_name != nullptr && pal.display_name[0] != '\0', "palette display_name non-empty");
		}

		const char* path = "/tmp/muglok-prefs-test.ini";
		std::remove(path);
		std::FILE* seed = std::fopen(path, "wb");
		std::fwrite(base_ini.data(), 1, base_ini.size(), seed);
		std::fclose(seed);

		Check(MobilePreferencesStore::SavePreservingIniFile(path, prefs), "atomic save preserving INI succeeded");
		MobilePreferences loaded;
		Check(MobilePreferencesStore::LoadFromIniFile(path, &loaded), "load saved INI succeeded");
		Check(loaded.active_combat_mode == CombatMode::BossHunt, "file round-trip matches");
		Check(loaded.hud_color_theme == platform::mobile::HudColorTheme::SapphireIce, "file color theme round-trip matches");

		MobilePreferences missing;
		Check(!MobilePreferencesStore::LoadFromIniFile("/tmp/muglok-no-such-prefs.ini", &missing), "missing file returns false");
		std::remove(path);

		// Clean-install save (target file does not yet exist)
		const char* fresh_path = "/tmp/muglok-fresh-prefs-test.ini";
		std::remove(fresh_path);
		Check(MobilePreferencesStore::SavePreservingIniFile(fresh_path, prefs), "save creates file when absent");
		MobilePreferences fresh_loaded;
		Check(MobilePreferencesStore::LoadFromIniFile(fresh_path, &fresh_loaded), "load freshly created file succeeded");
		Check(fresh_loaded.hud_color_theme == platform::mobile::HudColorTheme::SapphireIce, "fresh file color theme matches");
		Check(std::fabs(fresh_loaded.hud_font_scale - 1.60f) < 0.01f, "fresh file font scale matches");
		Check(fresh_loaded.joystick_floating == true, "fresh file joystick_floating matches");
		std::remove(fresh_path);
	}
} // namespace

int main()
{
	TestInputDevicePolicy();
	TestPreferencesPreserveServerKeys();

	if (g_failures == 0)
	{
		std::printf("MobilePreferencesStoreTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("MobilePreferencesStoreTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

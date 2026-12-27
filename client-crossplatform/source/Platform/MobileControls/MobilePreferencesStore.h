#pragma once

#include "Platform/Combat/CombatTypes.h"
#include "Platform/MobileControls/MobileHudStyle.h"

#include <string>

namespace platform
{
namespace mobile
{
	struct MobilePreferences
	{
		bool hud_enabled = true;
		float hud_scale = 1.0f;
		float hud_font_scale = 1.0f;
		float hud_opacity = 0.72f;
		bool joystick_floating = false;
		bool auto_hide_on_physical_input = false;
		bool manual_hud_override = true;
		platform::combat::CombatMode active_combat_mode = platform::combat::CombatMode::PvE;
		HudColorTheme hud_color_theme = HudColorTheme::ObsidianGold;
	};

	class MobilePreferencesStore
	{
	public:
		static MobilePreferences Sanitize(const MobilePreferences& prefs);

		static MobilePreferences LoadFromIniString(const std::string& content);
		static bool LoadFromIniFile(const char* path, MobilePreferences* out_prefs);

		static std::string MergeIntoIniString(
			const std::string& existing_ini,
			const MobilePreferences& prefs);

		static bool SavePreservingIniFile(
			const char* path,
			const MobilePreferences& prefs);
	};
} // namespace mobile
} // namespace platform

#pragma once

#include <cctype>
#include <cstdint>

namespace platform
{
namespace mobile
{
	enum class HudColorTheme : uint8_t
	{
		ObsidianGold = 0,
		CrimsonBattle = 1,
		SapphireIce = 2,
		EmeraldForest = 3,
		AmethystRoyal = 4,
		StealthMono = 5
	};

	constexpr int kHudColorThemeCount = 6;

	struct HudRgba
	{
		float r = 0.0f;
		float g = 0.0f;
		float b = 0.0f;
		float a = 1.0f;
	};

	struct HudThemePalette
	{
		HudColorTheme id = HudColorTheme::ObsidianGold;
		const char* config_name = "obsidian_gold";
		const char* display_name = "Ouro";
		HudRgba swatch;
		HudRgba button_bg;
		HudRgba button_border;
		HudRgba attack_bg;
		HudRgba attack_border;
		HudRgba toggle_bg;
		HudRgba pressed_bg;
		HudRgba joy_base;
		HudRgba joy_ring;
		HudRgba joy_knob_idle;
		HudRgba joy_knob_moving;
		uint8_t text_r = 255;
		uint8_t text_g = 248;
		uint8_t text_b = 230;
	};

	inline HudColorTheme SanitizeHudColorTheme(int raw)
	{
		if (raw < 0 || raw >= kHudColorThemeCount)
		{
			return HudColorTheme::ObsidianGold;
		}
		return static_cast<HudColorTheme>(raw);
	}

	inline const HudThemePalette& GetHudThemePalette(HudColorTheme theme)
	{
		static const HudThemePalette kPalettes[kHudColorThemeCount] = {
			// ObsidianGold
			{
				HudColorTheme::ObsidianGold,
				"obsidian_gold",
				"Ouro",
				{ 0.85f, 0.67f, 0.25f, 1.00f },
				{ 0.09f, 0.10f, 0.14f, 0.82f },
				{ 0.78f, 0.62f, 0.24f, 0.92f },
				{ 0.56f, 0.15f, 0.13f, 0.88f },
				{ 0.92f, 0.72f, 0.26f, 0.96f },
				{ 0.22f, 0.48f, 0.26f, 0.90f },
				{ 0.90f, 0.74f, 0.30f, 0.95f },
				{ 0.08f, 0.09f, 0.13f, 0.58f },
				{ 0.78f, 0.62f, 0.24f, 0.78f },
				{ 0.68f, 0.60f, 0.42f, 0.82f },
				{ 0.94f, 0.76f, 0.30f, 0.96f },
				255, 245, 214
			},
			// CrimsonBattle
			{
				HudColorTheme::CrimsonBattle,
				"crimson",
				"Rubi",
				{ 0.86f, 0.22f, 0.24f, 1.00f },
				{ 0.19f, 0.07f, 0.09f, 0.84f },
				{ 0.86f, 0.24f, 0.24f, 0.92f },
				{ 0.72f, 0.24f, 0.10f, 0.90f },
				{ 0.98f, 0.48f, 0.22f, 0.96f },
				{ 0.64f, 0.18f, 0.18f, 0.92f },
				{ 0.96f, 0.38f, 0.22f, 0.95f },
				{ 0.15f, 0.06f, 0.08f, 0.60f },
				{ 0.86f, 0.26f, 0.26f, 0.80f },
				{ 0.76f, 0.36f, 0.34f, 0.82f },
				{ 0.96f, 0.32f, 0.28f, 0.96f },
				255, 232, 228
			},
			// SapphireIce
			{
				HudColorTheme::SapphireIce,
				"sapphire",
				"Azul",
				{ 0.22f, 0.68f, 0.96f, 1.00f },
				{ 0.06f, 0.12f, 0.22f, 0.84f },
				{ 0.28f, 0.74f, 0.98f, 0.92f },
				{ 0.14f, 0.34f, 0.74f, 0.90f },
				{ 0.46f, 0.86f, 1.00f, 0.96f },
				{ 0.16f, 0.50f, 0.76f, 0.92f },
				{ 0.34f, 0.82f, 0.98f, 0.95f },
				{ 0.05f, 0.10f, 0.19f, 0.60f },
				{ 0.30f, 0.76f, 0.98f, 0.80f },
				{ 0.38f, 0.66f, 0.84f, 0.82f },
				{ 0.32f, 0.84f, 1.00f, 0.96f },
				224, 246, 255
			},
			// EmeraldForest
			{
				HudColorTheme::EmeraldForest,
				"emerald",
				"Verde",
				{ 0.20f, 0.80f, 0.46f, 1.00f },
				{ 0.06f, 0.16f, 0.11f, 0.84f },
				{ 0.24f, 0.82f, 0.48f, 0.92f },
				{ 0.14f, 0.56f, 0.32f, 0.90f },
				{ 0.52f, 0.96f, 0.64f, 0.96f },
				{ 0.20f, 0.62f, 0.36f, 0.92f },
				{ 0.38f, 0.92f, 0.54f, 0.95f },
				{ 0.05f, 0.13f, 0.09f, 0.60f },
				{ 0.26f, 0.82f, 0.48f, 0.80f },
				{ 0.38f, 0.70f, 0.50f, 0.82f },
				{ 0.28f, 0.92f, 0.56f, 0.96f },
				226, 255, 236
			},
			// AmethystRoyal
			{
				HudColorTheme::AmethystRoyal,
				"amethyst",
				"Roxo",
				{ 0.72f, 0.38f, 0.96f, 1.00f },
				{ 0.15f, 0.08f, 0.22f, 0.84f },
				{ 0.74f, 0.42f, 0.98f, 0.92f },
				{ 0.56f, 0.18f, 0.66f, 0.90f },
				{ 0.90f, 0.60f, 1.00f, 0.96f },
				{ 0.46f, 0.24f, 0.72f, 0.92f },
				{ 0.84f, 0.50f, 1.00f, 0.95f },
				{ 0.12f, 0.06f, 0.18f, 0.60f },
				{ 0.74f, 0.42f, 0.98f, 0.80f },
				{ 0.64f, 0.48f, 0.78f, 0.82f },
				{ 0.82f, 0.46f, 1.00f, 0.96f },
				244, 230, 255
			},
			// StealthMono
			{
				HudColorTheme::StealthMono,
				"stealth",
				"Cinza",
				{ 0.72f, 0.75f, 0.80f, 1.00f },
				{ 0.11f, 0.12f, 0.14f, 0.78f },
				{ 0.64f, 0.67f, 0.72f, 0.86f },
				{ 0.26f, 0.28f, 0.32f, 0.86f },
				{ 0.88f, 0.90f, 0.94f, 0.94f },
				{ 0.36f, 0.40f, 0.46f, 0.88f },
				{ 0.84f, 0.86f, 0.90f, 0.92f },
				{ 0.09f, 0.10f, 0.12f, 0.54f },
				{ 0.62f, 0.66f, 0.72f, 0.74f },
				{ 0.56f, 0.60f, 0.66f, 0.78f },
				{ 0.88f, 0.90f, 0.94f, 0.94f },
				240, 242, 246
			}
		};

		const int idx = static_cast<int>(SanitizeHudColorTheme(static_cast<int>(theme)));
		return kPalettes[idx];
	}

	inline const char* HudColorThemeToString(HudColorTheme theme)
	{
		return GetHudThemePalette(theme).config_name;
	}

	inline bool HudColorThemeFromString(const char* text, HudColorTheme* out_theme)
	{
		if (text == nullptr || out_theme == nullptr)
		{
			return false;
		}
		for (int i = 0; i < kHudColorThemeCount; ++i)
		{
			const HudThemePalette& p = GetHudThemePalette(static_cast<HudColorTheme>(i));
			const char* a = text;
			const char* b = p.config_name;
			bool match = true;
			while (*a != '\0' && *b != '\0')
			{
				if (std::tolower(static_cast<unsigned char>(*a))
					!= std::tolower(static_cast<unsigned char>(*b)))
				{
					match = false;
					break;
				}
				++a;
				++b;
			}
			if (match && *a == '\0' && *b == '\0')
			{
				*out_theme = p.id;
				return true;
			}
		}
		return false;
	}
} // namespace mobile
} // namespace platform

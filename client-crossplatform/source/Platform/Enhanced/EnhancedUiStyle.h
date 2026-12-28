#pragma once

#include <cstdint>

namespace platform
{
namespace enhanced
{
	struct EnhancedRgba
	{
		float r = 1.0f;
		float g = 1.0f;
		float b = 1.0f;
		float a = 1.0f;
	};

	enum class UiRarity : uint8_t
	{
		Normal = 0,
		Excellent = 1,
		Ancient = 2,
		Socket = 3,
		Jewel = 4,
		Locked = 5
	};

	// Canonical Obsidian & Antique Gold tokens (docs/remaster/04-visual-design-system.md)
	namespace tokens
	{
		static constexpr EnhancedRgba kSurfacePanel{ 0.06f, 0.07f, 0.11f, 0.95f };
		static constexpr EnhancedRgba kSurfacePanelSoft{ 0.09f, 0.11f, 0.16f, 0.88f };
		static constexpr EnhancedRgba kSurfaceWell{ 0.03f, 0.04f, 0.06f, 0.96f };
		static constexpr EnhancedRgba kSurfaceRow{ 0.10f, 0.12f, 0.18f, 0.92f };
		static constexpr EnhancedRgba kSurfaceRowActive{ 0.23f, 0.18f, 0.08f, 0.96f };

		static constexpr EnhancedRgba kBorderGoldPrimary{ 0.84f, 0.66f, 0.25f, 0.98f };
		static constexpr EnhancedRgba kBorderGoldBright{ 0.96f, 0.81f, 0.43f, 1.00f };
		static constexpr EnhancedRgba kBorderGoldMuted{ 0.56f, 0.45f, 0.20f, 0.78f };
		static constexpr EnhancedRgba kBorderIron{ 0.31f, 0.33f, 0.40f, 0.82f };

		static constexpr EnhancedRgba kHpFill{ 0.82f, 0.18f, 0.19f, 0.96f };
		static constexpr EnhancedRgba kMpFill{ 0.15f, 0.44f, 0.86f, 0.96f };
		static constexpr EnhancedRgba kSdFill{ 0.90f, 0.72f, 0.24f, 0.96f };
		static constexpr EnhancedRgba kAgFill{ 0.55f, 0.32f, 0.84f, 0.96f };
		static constexpr EnhancedRgba kXpFill{ 0.86f, 0.64f, 0.18f, 0.96f };

		static constexpr EnhancedRgba kSuccessFill{ 0.14f, 0.48f, 0.25f, 0.95f };
		static constexpr EnhancedRgba kDangerFill{ 0.70f, 0.15f, 0.17f, 0.95f };
	} // namespace tokens

	// Pure testable helpers (no GL dependency)
	inline float ClampRatio01(float current, float max_val)
	{
		if (!(max_val > 0.0f) || !(current > 0.0f))
		{
			return 0.0f;
		}
		const float r = current / max_val;
		return (r > 1.0f) ? 1.0f : r;
	}

	inline UiRarity ClassifyItemRarity(int item_type, int option1, int ext_option)
	{
		if (item_type < 0)
		{
			return UiRarity::Normal;
		}
		// Ancient sets have ext_option low nibble set
		if ((ext_option & 0x0F) != 0)
		{
			return UiRarity::Ancient;
		}
		// Excellent items have option1 bits 0..5 set
		if ((option1 & 0x3F) != 0)
		{
			return UiRarity::Excellent;
		}
		// Jewels (Chaos 12/15, Bless 14/13, Soul 14/14, Life 14/16, Creation 14/22, Guardian 14/31, Gemstone 14/41, Harmony 14/42)
		const int group = item_type / 512;
		const int id = item_type % 512;
		if ((group == 12 && id == 15)
			|| (group == 14 && (id == 13 || id == 14 || id == 16 || id == 22 || id == 31 || id == 41 || id == 42 || id == 43 || id == 44)))
		{
			return UiRarity::Jewel;
		}
		return UiRarity::Normal;
	}

	inline EnhancedRgba GetRarityBorderRgba(UiRarity rarity)
	{
		switch (rarity)
		{
		case UiRarity::Excellent: return EnhancedRgba{ 0.18f, 0.80f, 0.44f, 0.92f };
		case UiRarity::Ancient:   return EnhancedRgba{ 0.23f, 0.56f, 0.96f, 0.92f };
		case UiRarity::Socket:    return EnhancedRgba{ 0.56f, 0.36f, 0.96f, 0.92f };
		case UiRarity::Jewel:     return tokens::kBorderGoldBright;
		case UiRarity::Locked:    return EnhancedRgba{ 0.72f, 0.15f, 0.17f, 0.92f };
		case UiRarity::Normal:
		default:                  return tokens::kBorderIron;
		}
	}

	struct ClampedPoint2D
	{
		float x = 0.0f;
		float y = 0.0f;
	};

	inline ClampedPoint2D ComputeTooltipClampedPos(
		float anchor_x,
		float anchor_y,
		float tip_w,
		float tip_h,
		float screen_w,
		float screen_h,
		float margin = 4.0f)
	{
		ClampedPoint2D p{ anchor_x, anchor_y };
		if (p.x + tip_w > screen_w - margin)
		{
			p.x = screen_w - margin - tip_w;
		}
		if (p.x < margin)
		{
			p.x = margin;
		}
		if (p.y + tip_h > screen_h - margin)
		{
			p.y = screen_h - margin - tip_h;
		}
		if (p.y < margin)
		{
			p.y = margin;
		}
		return p;
	}

	// Render helpers (implemented in EnhancedUiStyle.cpp, works on Win32 GL 1.1 & Android GLES 2.0)
	void DrawObsidianBox(
		float x,
		float y,
		float w,
		float h,
		const EnhancedRgba& fill,
		const EnhancedRgba& border,
		float radius = 4.0f,
		float border_pad = 1.2f);

	void DrawObsidianCard(float x, float y, float w, float h, float radius = 6.0f);

	void DrawObsidianBar(
		float x,
		float y,
		float w,
		float h,
		float ratio,
		const EnhancedRgba& fill,
		const EnhancedRgba& bg = tokens::kSurfaceWell,
		const EnhancedRgba& border = tokens::kBorderGoldMuted);

	void DrawGoldDivider(float x, float y, float w);
} // namespace enhanced
} // namespace platform

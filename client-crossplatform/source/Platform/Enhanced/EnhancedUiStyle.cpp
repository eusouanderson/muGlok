#include "stdafx.h"
#include "Platform/Enhanced/EnhancedUiStyle.h"
#include "Platform/RenderBackend.h"
#include "Platform/RenderColorCompat.h"
#include "ZzzOpenglUtil.h"

extern float g_fScreenRate_x;
extern float g_fScreenRate_y;

namespace platform
{
namespace enhanced
{
	namespace
	{
		void DrawFilled(float x, float y, float w, float h, const EnhancedRgba& c, float virtual_radius)
		{
			if (w <= 0.0f || h <= 0.0f)
			{
				return;
			}
			// Never pass Alpha > 0 to RenderColorRadius (it replaces current color with solid white/black).
			platform::GetRenderBackend().SetCurrentColor(c.r, c.g, c.b, c.a);
			if (virtual_radius <= 0.01f)
			{
				RenderColor(x, y, w, h, 0.0f, 0);
				return;
			}
			const float rx = (g_fScreenRate_x > 0.01f) ? g_fScreenRate_x : 1.0f;
			const float ry = (g_fScreenRate_y > 0.01f) ? g_fScreenRate_y : 1.0f;
			const float rate_min = (rx < ry) ? rx : ry;
			const float max_px_r = (((w * rx) < (h * ry)) ? (w * rx) : (h * ry)) * 0.5f;
			float px_r = virtual_radius * rate_min;
			if (px_r > max_px_r) px_r = max_px_r;
			if (px_r < 0.0f) px_r = 0.0f;
			RenderColorRadius(x, y, w, h, 0.0f, 0, px_r);
		}
	} // namespace

	void DrawObsidianBox(
		float x,
		float y,
		float w,
		float h,
		const EnhancedRgba& fill,
		const EnhancedRgba& border,
		float radius,
		float border_pad)
	{
		if (border_pad > 0.0f && border.a > 0.0f)
		{
			DrawFilled(
				x - border_pad,
				y - border_pad,
				w + border_pad * 2.0f,
				h + border_pad * 2.0f,
				border,
				radius + border_pad);
		}
		DrawFilled(x, y, w, h, fill, radius);
	}

	void DrawObsidianCard(float x, float y, float w, float h, float radius)
	{
		DrawObsidianBox(x, y, w, h, tokens::kSurfacePanel, tokens::kBorderGoldPrimary, radius, 1.4f);
	}

	void DrawObsidianBar(
		float x,
		float y,
		float w,
		float h,
		float ratio,
		const EnhancedRgba& fill,
		const EnhancedRgba& bg,
		const EnhancedRgba& border)
	{
		DrawObsidianBox(x, y, w, h, bg, border, 2.0f, 1.0f);
		float clamped = ratio;
		if (clamped < 0.0f) clamped = 0.0f;
		if (clamped > 1.0f) clamped = 1.0f;
		if (clamped > 0.001f)
		{
			DrawFilled(x, y, w * clamped, h, fill, 1.5f);
		}
	}

	void DrawGoldDivider(float x, float y, float w)
	{
		DrawFilled(x, y, w, 1.0f, tokens::kBorderGoldMuted, 0.0f);
	}
} // namespace enhanced
} // namespace platform

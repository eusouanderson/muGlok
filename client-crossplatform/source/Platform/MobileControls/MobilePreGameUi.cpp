#include "stdafx.h"

#if defined(__ANDROID__)

#include "Platform/MobileControls/MobilePreGameUi.h"
#include "Platform/RenderBackend.h"
#include "Platform/RenderColorCompat.h"
#include "UIControls.h"
#include "ZzzOpenglUtil.h"

#include <algorithm>
#include <cmath>

extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
extern unsigned int WindowHeight;

namespace platform
{
namespace mobile
{
	namespace
	{
		struct ScaledFontCache
		{
			int window_height = 0;
			HFONT title = NULL;
			int title_px = 26;
			HFONT heading = NULL;
			int heading_px = 20;
			HFONT body = NULL;
			int body_px = 18;
			HFONT small = NULL;
			int small_px = 14;
		};

		ScaledFontCache g_font_cache;

		void EnsureScaledFonts()
		{
			const int wh = WindowHeight > 0 ? static_cast<int>(WindowHeight) : 720;
			if (g_font_cache.window_height == wh && g_font_cache.title != NULL)
			{
				return;
			}
			g_font_cache.window_height = wh;
			g_font_cache.title_px = (std::max)(18, static_cast<int>(std::lround(static_cast<float>(wh) * 0.040f)));
			g_font_cache.heading_px = (std::max)(15, static_cast<int>(std::lround(static_cast<float>(wh) * 0.030f)));
			g_font_cache.body_px = (std::max)(14, static_cast<int>(std::lround(static_cast<float>(wh) * 0.026f)));
			g_font_cache.small_px = (std::max)(12, static_cast<int>(std::lround(static_cast<float>(wh) * 0.021f)));

			g_font_cache.title = CreateFont(g_font_cache.title_px, 0, 0, 0, FW_BOLD, 0, 0, 0,
				DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
				DEFAULT_PITCH | FF_DONTCARE, NULL);
			g_font_cache.heading = CreateFont(g_font_cache.heading_px, 0, 0, 0, FW_BOLD, 0, 0, 0,
				DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
				DEFAULT_PITCH | FF_DONTCARE, NULL);
			g_font_cache.body = CreateFont(g_font_cache.body_px, 0, 0, 0, FW_NORMAL, 0, 0, 0,
				DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
				DEFAULT_PITCH | FF_DONTCARE, NULL);
			g_font_cache.small = CreateFont(g_font_cache.small_px, 0, 0, 0, FW_BOLD, 0, 0, 0,
				DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
				DEFAULT_PITCH | FF_DONTCARE, NULL);
		}

		float ClampRadius(float radius, float w, float h)
		{
			const float rx = g_fScreenRate_x > 0.01f ? g_fScreenRate_x : 1.0f;
			const float ry = g_fScreenRate_y > 0.01f ? g_fScreenRate_y : 1.0f;
			const float pw = w * rx;
			const float ph = h * ry;
			const float max_r = (std::min)(pw, ph) * 0.42f;
			if (max_r <= 0.0f)
			{
				return 0.0f;
			}
			return radius < max_r ? radius : max_r;
		}

		void DrawRoundedRect(float x, float y, float w, float h, float r, float g, float b, float a, float radius)
		{
			if (w <= 0.0f || h <= 0.0f)
			{
				return;
			}
			GetRenderBackend().SetCurrentColor(r, g, b, a);
			RenderColorRadius(x, y, w, h, 0.0f, 0, ClampRadius(radius, w, h));
		}

		void DrawFlatRect(float x, float y, float w, float h, float r, float g, float b, float a)
		{
			if (w <= 0.0f || h <= 0.0f)
			{
				return;
			}
			GetRenderBackend().SetCurrentColor(r, g, b, a);
			RenderColor(x, y, w, h, 0.0f, 0);
		}

		float PixelToVirtualY(int px)
		{
			const float ry = g_fScreenRate_y > 0.01f ? g_fScreenRate_y : 1.0f;
			return static_cast<float>(px) / ry;
		}
	} // namespace

	HFONT GetAndroidUiTitleFont()
	{
		EnsureScaledFonts();
		return g_font_cache.title != NULL ? g_font_cache.title : g_hFontBig;
	}

	HFONT GetAndroidUiHeadingFont()
	{
		EnsureScaledFonts();
		return g_font_cache.heading != NULL ? g_font_cache.heading : g_hFontBold;
	}

	HFONT GetAndroidUiBodyFont()
	{
		EnsureScaledFonts();
		return g_font_cache.body != NULL ? g_font_cache.body : g_hFontBold;
	}

	HFONT GetAndroidUiSmallFont()
	{
		EnsureScaledFonts();
		return g_font_cache.small != NULL ? g_font_cache.small : g_hFixFont;
	}

	float GetAndroidFontVirtualHeight(HFONT font)
	{
		EnsureScaledFonts();
		if (font == g_font_cache.title) return PixelToVirtualY(g_font_cache.title_px);
		if (font == g_font_cache.heading) return PixelToVirtualY(g_font_cache.heading_px);
		if (font == g_font_cache.body) return PixelToVirtualY(g_font_cache.body_px);
		if (font == g_font_cache.small) return PixelToVirtualY(g_font_cache.small_px);
		return 11.0f;
	}

	void DrawGoldDivider(const UiRect& divider_rect)
	{
		const float cy = divider_rect.y;
		DrawFlatRect(divider_rect.x, cy, divider_rect.w, divider_rect.h, 0.62f, 0.46f, 0.18f, 0.52f);
		const float mid_w = divider_rect.w * 0.44f;
		const float mid_x = divider_rect.x + (divider_rect.w - mid_w) * 0.5f;
		DrawFlatRect(mid_x, cy, mid_w, divider_rect.h, 0.94f, 0.78f, 0.36f, 0.92f);
		// Center jewel accent
		DrawFlatRect(divider_rect.x + divider_rect.w * 0.5f - 2.5f, cy - 1.5f, 5.0f, divider_rect.h + 3.0f, 1.0f, 0.88f, 0.52f, 0.98f);
	}

	void DrawObsidianCard(const UiRect& rect, const char* title, const char* subtitle)
	{
		EnableAlphaTest();
		// Soft drop shadow
		DrawRoundedRect(rect.x - 4.0f, rect.y + 4.0f, rect.w + 8.0f, rect.h + 4.0f, 0.0f, 0.0f, 0.0f, 0.54f, 16.0f);
		// Outer dark bronze rim
		DrawRoundedRect(rect.x - 2.5f, rect.y - 2.5f, rect.w + 5.0f, rect.h + 5.0f, 0.42f, 0.30f, 0.12f, 0.95f, 14.0f);
		// Antique gold inner trim
		DrawRoundedRect(rect.x - 1.0f, rect.y - 1.0f, rect.w + 2.0f, rect.h + 2.0f, 0.86f, 0.69f, 0.31f, 0.96f, 12.0f);
		// Main obsidian surface
		DrawRoundedRect(rect.x, rect.y, rect.w, rect.h, 0.045f, 0.056f, 0.092f, 0.94f, 11.0f);
		// Subtle header tint & top sheen
		const float hdr_h = (subtitle != NULL && subtitle[0] != '\0') ? 58.0f : 42.0f;
		DrawRoundedRect(rect.x + 2.0f, rect.y + 2.0f, rect.w - 4.0f, hdr_h, 0.11f, 0.095f, 0.075f, 0.72f, 9.0f);
		DrawFlatRect(rect.x + 14.0f, rect.y + 1.0f, rect.w - 28.0f, 1.5f, 0.98f, 0.86f, 0.56f, 0.42f);
		// Gold divider below header
		DrawGoldDivider(UiRect{ rect.x + 28.0f, rect.y + hdr_h + 2.0f, rect.w - 56.0f, 1.5f });
		EndRenderColor();

		if (g_pRenderText != NULL && title != NULL && title[0] != '\0')
		{
			g_pRenderText->SetBgColor(0);
			HFONT title_font = GetAndroidUiTitleFont();
			g_pRenderText->SetFont(title_font);
			const bool has_sub = (subtitle != NULL && subtitle[0] != '\0');
			const float title_y = rect.y + (has_sub ? 12.0f : (hdr_h - GetAndroidFontVirtualHeight(title_font)) * 0.5f + 1.0f);
			// Subtle shadow for depth
			g_pRenderText->SetTextColor(_ARGB(180, 0, 0, 0));
			g_pRenderText->RenderText(static_cast<int>(rect.x + 12.0f), static_cast<int>(title_y + 1.0f), title, static_cast<int>(rect.w - 24.0f), 0, RT3_SORT_CENTER);
			g_pRenderText->SetTextColor(_ARGB(255, 255, 224, 146));
			g_pRenderText->RenderText(static_cast<int>(rect.x + 12.0f), static_cast<int>(title_y), title, static_cast<int>(rect.w - 24.0f), 0, RT3_SORT_CENTER);

			if (has_sub)
			{
				HFONT small_font = GetAndroidUiSmallFont();
				g_pRenderText->SetFont(small_font);
				g_pRenderText->SetTextColor(_ARGB(255, 200, 196, 184));
				g_pRenderText->RenderText(
					static_cast<int>(rect.x + 16.0f),
					static_cast<int>(rect.y + 38.0f),
					subtitle,
					static_cast<int>(rect.w - 32.0f),
					0,
					RT3_SORT_CENTER);
			}
		}
	}

	void DrawObsidianPanel(const UiRect& rect, bool accent_border)
	{
		EnableAlphaTest();
		if (accent_border)
		{
			DrawRoundedRect(rect.x - 1.0f, rect.y - 1.0f, rect.w + 2.0f, rect.h + 2.0f, 0.78f, 0.62f, 0.28f, 0.85f, 8.0f);
		}
		else
		{
			DrawRoundedRect(rect.x - 1.0f, rect.y - 1.0f, rect.w + 2.0f, rect.h + 2.0f, 0.34f, 0.30f, 0.22f, 0.75f, 8.0f);
		}
		DrawRoundedRect(rect.x, rect.y, rect.w, rect.h, 0.03f, 0.04f, 0.068f, 0.88f, 7.0f);
		EndRenderColor();
	}

	void DrawGoldButton(
		const UiRect& rect,
		const char* label,
		PreGameBtnStyle style,
		bool pressed,
		bool enabled,
		bool active)
	{
		float br = 0.14f, bg = 0.16f, bb = 0.22f, ba = 0.94f;
		float rr = 0.62f, rg = 0.49f, rb = 0.24f, ra = 0.92f;
		float tr = 0.90f, tg = 0.88f, tb = 0.82f;
		float hi_a = 0.26f;

		if (!enabled)
		{
			br = 0.09f; bg = 0.10f; bb = 0.12f; ba = 0.76f;
			rr = 0.24f; rg = 0.25f; rb = 0.28f; ra = 0.70f;
			tr = 0.50f; tg = 0.50f; tb = 0.52f;
			hi_a = 0.06f;
		}
		else if (style == PreGameBtnStyle::PrimaryGold)
		{
			br = pressed ? 0.92f : (active ? 0.84f : 0.74f);
			bg = pressed ? 0.74f : (active ? 0.64f : 0.54f);
			bb = pressed ? 0.28f : (active ? 0.22f : 0.17f);
			rr = 0.98f; rg = 0.84f; rb = 0.46f;
			tr = 0.12f; tg = 0.09f; tb = 0.03f;
			hi_a = 0.36f;
		}
		else if (style == PreGameBtnStyle::DangerCrimson)
		{
			br = pressed ? 0.68f : (active ? 0.56f : 0.44f);
			bg = pressed ? 0.20f : (active ? 0.16f : 0.12f);
			bb = pressed ? 0.20f : (active ? 0.17f : 0.14f);
			rr = 0.84f; rg = 0.38f; rb = 0.32f;
			tr = 1.0f; tg = 0.92f; tb = 0.90f;
			hi_a = 0.24f;
		}
		else if (style == PreGameBtnStyle::SelectedTab)
		{
			br = pressed ? 0.40f : 0.28f;
			bg = pressed ? 0.30f : 0.21f;
			bb = pressed ? 0.14f : 0.10f;
			rr = 0.96f; rg = 0.78f; rb = 0.36f;
			tr = 1.0f; tg = 0.91f; tb = 0.66f;
			hi_a = 0.30f;
		}
		else
		{
			br = pressed ? 0.26f : (active ? 0.20f : 0.12f);
			bg = pressed ? 0.24f : (active ? 0.22f : 0.145f);
			bb = pressed ? 0.20f : (active ? 0.28f : 0.205f);
			rr = pressed ? 0.92f : 0.62f;
			rg = pressed ? 0.76f : 0.50f;
			rb = pressed ? 0.36f : 0.26f;
			tr = 0.95f; tg = 0.93f; tb = 0.87f;
			hi_a = 0.20f;
		}

		EnableAlphaTest();
		// Drop shadow
		DrawRoundedRect(rect.x, rect.y + 2.0f, rect.w, rect.h, 0.0f, 0.0f, 0.0f, 0.42f, 9.0f);
		// Border rim
		DrawRoundedRect(rect.x - 1.0f, rect.y - 1.0f, rect.w + 2.0f, rect.h + 2.0f, rr, rg, rb, ra, 9.0f);
		// Body
		DrawRoundedRect(rect.x, rect.y, rect.w, rect.h, br, bg, bb, ba, 8.0f);
		// Upper specular bevel
		DrawFlatRect(rect.x + 8.0f, rect.y + 1.0f, rect.w - 16.0f, 1.5f, 1.0f, 0.96f, 0.82f, hi_a);
		// Bottom dark lip for tactile depth
		DrawFlatRect(rect.x + 8.0f, rect.y + rect.h - 2.5f, rect.w - 16.0f, 1.5f, 0.0f, 0.0f, 0.0f, 0.34f);
		if (style == PreGameBtnStyle::SelectedTab && enabled)
		{
			DrawFlatRect(rect.x + 10.0f, rect.y + rect.h - 3.0f, rect.w - 20.0f, 2.5f, 0.98f, 0.82f, 0.36f, 0.98f);
		}
		EndRenderColor();

		if (g_pRenderText != NULL && label != NULL && label[0] != '\0')
		{
			HFONT font = GetAndroidUiHeadingFont();
			g_pRenderText->SetFont(font);
			g_pRenderText->SetBgColor(0);
			const float fh = GetAndroidFontVirtualHeight(font);
			const float ty = rect.y + (rect.h - fh) * 0.5f + (pressed ? 0.5f : -0.5f);
			if (style != PreGameBtnStyle::PrimaryGold || !enabled)
			{
				g_pRenderText->SetTextColor(_ARGB(160, 0, 0, 0));
				g_pRenderText->RenderText(
					static_cast<int>(rect.x + 4.0f),
					static_cast<int>(ty + 1.0f),
					label,
					static_cast<int>(rect.w - 8.0f),
					0,
					RT3_SORT_CENTER);
			}
			g_pRenderText->SetTextColor(_ARGB(255,
				static_cast<int>(tr * 255.0f),
				static_cast<int>(tg * 255.0f),
				static_cast<int>(tb * 255.0f)));
			g_pRenderText->RenderText(
				static_cast<int>(rect.x + 4.0f),
				static_cast<int>(ty),
				label,
				static_cast<int>(rect.w - 8.0f),
				0,
				RT3_SORT_CENTER);
		}
	}

	void DrawInputField(
		const UiRect& rect,
		const char* label,
		const UiRect& label_rect,
		const char* placeholder,
		bool focused,
		bool empty)
	{
		EnableAlphaTest();
		if (focused)
		{
			// Warm antique gold focus halo
			DrawRoundedRect(rect.x - 2.5f, rect.y - 2.5f, rect.w + 5.0f, rect.h + 5.0f, 0.96f, 0.78f, 0.30f, 0.30f, 10.0f);
			DrawRoundedRect(rect.x - 1.2f, rect.y - 1.2f, rect.w + 2.4f, rect.h + 2.4f, 0.96f, 0.80f, 0.34f, 0.98f, 8.0f);
		}
		else
		{
			DrawRoundedRect(rect.x - 1.0f, rect.y - 1.0f, rect.w + 2.0f, rect.h + 2.0f, 0.36f, 0.38f, 0.45f, 0.90f, 8.0f);
		}
		// Recessed obsidian input well
		DrawRoundedRect(rect.x, rect.y, rect.w, rect.h, 0.018f, 0.025f, 0.046f, 0.98f, 7.0f);
		// Subtle inner top shadow
		DrawFlatRect(rect.x + 6.0f, rect.y + 1.0f, rect.w - 12.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.45f);
		EndRenderColor();

		if (g_pRenderText != NULL)
		{
			HFONT small_font = GetAndroidUiSmallFont();
			g_pRenderText->SetBgColor(0);
			if (label != NULL && label[0] != '\0')
			{
				g_pRenderText->SetFont(small_font);
				g_pRenderText->SetTextColor(focused ? _ARGB(255, 255, 224, 140) : _ARGB(255, 204, 206, 214));
				g_pRenderText->RenderText(
					static_cast<int>(label_rect.x + 2.0f),
					static_cast<int>(label_rect.y),
					label,
					static_cast<int>(label_rect.w),
					0,
					RT3_SORT_LEFT);
			}
			if (empty && !focused && placeholder != NULL && placeholder[0] != '\0')
			{
				HFONT body_font = GetAndroidUiBodyFont();
				g_pRenderText->SetFont(body_font);
				const float fh = GetAndroidFontVirtualHeight(body_font);
				g_pRenderText->SetTextColor(_ARGB(180, 128, 134, 148));
				g_pRenderText->RenderText(
					static_cast<int>(rect.x + 12.0f),
					static_cast<int>(rect.y + (rect.h - fh) * 0.5f),
					placeholder,
					static_cast<int>(rect.w - 24.0f),
					0,
					RT3_SORT_LEFT);
			}
		}
	}

	void DrawLoadBar(const UiRect& rect, int percent)
	{
		const int p = (std::max)(0, (std::min)(100, percent));
		EnableAlphaTest();
		DrawRoundedRect(rect.x, rect.y, rect.w, rect.h, 0.02f, 0.03f, 0.05f, 0.92f, 4.0f);
		if (p > 0)
		{
			const float fw = (rect.w - 2.0f) * (static_cast<float>(p) / 100.0f);
			float r = 0.24f, g = 0.78f, b = 0.42f;
			if (p >= 85)
			{
				r = 0.90f; g = 0.28f; b = 0.24f;
			}
			else if (p >= 60)
			{
				r = 0.92f; g = 0.70f; b = 0.22f;
			}
			DrawRoundedRect(rect.x + 1.0f, rect.y + 1.0f, fw, rect.h - 2.0f, r, g, b, 0.96f, 3.0f);
		}
		EndRenderColor();
	}

	void DrawRoomBadge(float x, float y, float w, float h, const char* text, bool is_pvp)
	{
		EnableAlphaTest();
		DrawRoundedRect(
			x, y, w, h,
			is_pvp ? 0.54f : 0.14f,
			is_pvp ? 0.16f : 0.34f,
			is_pvp ? 0.14f : 0.22f,
			0.92f,
			6.0f);
		EndRenderColor();

		if (g_pRenderText != NULL && text != NULL && text[0] != '\0')
		{
			HFONT small_font = GetAndroidUiSmallFont();
			g_pRenderText->SetFont(small_font);
			g_pRenderText->SetBgColor(0);
			const float fh = GetAndroidFontVirtualHeight(small_font);
			g_pRenderText->SetTextColor(is_pvp ? _ARGB(255, 255, 214, 196) : _ARGB(255, 196, 255, 210));
			g_pRenderText->RenderText(
				static_cast<int>(x),
				static_cast<int>(y + (h - fh) * 0.5f),
				text,
				static_cast<int>(w),
				0,
				RT3_SORT_CENTER);
		}
	}
} // namespace mobile
} // namespace platform

#endif

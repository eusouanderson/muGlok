#pragma once

#if defined(__ANDROID__)

#include "Platform/MobileControls/MobilePreGameLayout.h"

namespace platform
{
namespace mobile
{
	enum class PreGameBtnStyle
	{
		PrimaryGold,
		SecondaryObsidian,
		DangerCrimson,
		SelectedTab
	};

	HFONT GetAndroidUiTitleFont();
	HFONT GetAndroidUiHeadingFont();
	HFONT GetAndroidUiBodyFont();
	HFONT GetAndroidUiSmallFont();

	float GetAndroidFontVirtualHeight(HFONT font);

	void DrawObsidianCard(const UiRect& rect, const char* title, const char* subtitle = NULL);
	void DrawObsidianPanel(const UiRect& rect, bool accent_border = false);
	void DrawGoldDivider(const UiRect& divider_rect);
	void DrawGoldButton(
		const UiRect& rect,
		const char* label,
		PreGameBtnStyle style,
		bool pressed = false,
		bool enabled = true,
		bool active = false);
	void DrawInputField(
		const UiRect& rect,
		const char* label,
		const UiRect& label_rect,
		const char* placeholder,
		bool focused,
		bool empty);
	void DrawLoadBar(const UiRect& rect, int percent);
	void DrawRoomBadge(float x, float y, float w, float h, const char* text, bool is_pvp);
} // namespace mobile
} // namespace platform

#endif

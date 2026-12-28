#pragma once

namespace platform
{
namespace mobile
{
	void RenderMobileHudOverlay();
#if defined(__ANDROID__)
	// Returns a cached font scaled by MobilePreferences::hud_font_scale * extra_scale.
	// All mobile HUD overlays and redesigned modals should use this so user font size
	// preferences apply uniformly across the entire Android UI.
	HFONT GetScaledMobileFont(float extra_scale = 1.0f, float* out_virtual_height = nullptr);
#endif
} // namespace mobile
} // namespace platform

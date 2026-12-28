#pragma once

#if !defined(__ANDROID__)

#include "Platform/Win32AutoHelperConfig.h"

namespace platform
{
namespace win32_helper
{
	void InitializeWin32AutoHelper();
	Win32AutoHelperConfig& GetWin32AutoHelperConfig();
	void SaveWin32AutoHelper();

	void OpenWin32AutoHelperModal(int initial_tab = 0);
	void CloseWin32AutoHelperModal();
	void ToggleWin32AutoHelperQuick();
	bool IsWin32AutoHelperActive();

	bool IsWin32AutoHelperModalOpen();
	bool IsWin32AutoHelperTextFocused();

	// Handles WM_CHAR typing when the custom loot item name box is focused.
	// Returns true if the keystroke was consumed.
	bool HandleWin32AutoHelperChar(unsigned int ch);

	// Handles mouse clicks on the discreet pill and config modal; returns true if mouse was consumed.
	bool UpdateWin32AutoHelperMouse();

	// Runs the Auto Attack, Auto Potion, and Auto Loot tick during gameplay.
	void TickWin32AutoHelperGameplay();

	// Renders the discreet top-left pill and (when open) the Obsidian & Antique Gold config modal.
	void RenderWin32AutoHelperHud();
} // namespace win32_helper
} // namespace platform

#endif

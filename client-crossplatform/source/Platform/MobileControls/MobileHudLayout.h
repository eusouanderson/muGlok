#pragma once

#include "Platform/MobileControls/MobileControlsTypes.h"
#include "Platform/MobileControls/MobileVirtualJoystick.h"

namespace platform
{
namespace mobile
{
	enum class HudButtonId : uint8_t
	{
		None = 0,
		AttackSkill,
		TargetCycle,
		LootPickup,
		SkillSlot1,
		SkillSlot2,
		SkillSlot3,
		SkillSlot4,
		PotionQ,
		PotionW,
		PotionE,
		PotionR,
		MenuToggle,
		ChatOpen,
		ShortcutMap,
		ShortcutMinimap,
		ShortcutInventory,
		ShortcutCharacter,
		ShortcutParty,
		ShortcutGuild,
		ShortcutCommand,
		ShortcutAutoAttack,
		ShortcutAltNames,
		ShortcutCtrlPvp,
		ShortcutSystemMenu,
		ShortcutCamReset,
		ShortcutSmartHunt,
		ShortcutHudStyle,
		ShortcutAutoLoot,
		ShortcutLegacyTree,
		CustomizerSizeDown,
		CustomizerSizeUp,
		CustomizerFontDown,
		CustomizerFontUp,
		CustomizerZoomDown,
		CustomizerZoomUp,
		CustomizerOpacityDown,
		CustomizerOpacityUp,
		CustomizerColor0,
		CustomizerColor1,
		CustomizerColor2,
		CustomizerColor3,
		CustomizerColor4,
		CustomizerColor5,
		CustomizerJoyMode,
		CustomizerReset,
		CustomizerClose,
		AutoLootMasterToggle,
		AutoLootCat0,
		AutoLootCat1,
		AutoLootCat2,
		AutoLootCat3,
		AutoLootCat4,
		AutoLootCat5,
		AutoLootCat6,
		AutoLootCat7,
		AutoLootCat8,
		AutoLootClose,
		CloseActivePanel
	};

	struct HudSafeAreaInsets
	{
		float left = 12.0f;
		float right = 12.0f;
		float top = 10.0f;
		float bottom = 10.0f;
	};

	struct HudLayoutConfig
	{
		float hud_scale = 1.0f;
		float hud_opacity = 0.72f;
		HudSafeAreaInsets safe_area;
		bool hide_right_cluster_when_panel_open = true;
	};

	struct HudVisibilityContext
	{
		float virtual_width = 640.0f;
		float virtual_height = 480.0f;
		bool in_main_scene = false;
		bool right_panel_open = false;
		bool modal_or_chat_open = false;
	};

	struct HudButtonSlot
	{
		HudButtonId id = HudButtonId::None;
		TouchRect bounds;
		bool visible = false;
		bool enabled = true;
		bool pressed = false;
		bool active_toggle = false;
		int badge_count = -1;
		const char* label = "";
	};

	constexpr int kMaxHudButtons = 64;

	struct HudComputedLayout
	{
		bool hud_visible = false;
		bool joystick_visible = false;
		bool customizer_open = false;
		TouchRect customizer_panel_bounds;
		bool auto_loot_panel_open = false;
		TouchRect auto_loot_panel_bounds;
		float opacity = 0.72f;
		JoystickConfig joystick;
		HudButtonSlot buttons[kMaxHudButtons];
		int button_count = 0;
	};

	class MobileHudLayout
	{
	public:
		MobileHudLayout();

		void SetConfig(const HudLayoutConfig& config);
		const HudLayoutConfig& GetConfig() const;

		void UpdateContext(const HudVisibilityContext& ctx);
		const HudComputedLayout& GetLayout() const;

		HudButtonId HitTestButton(float x, float y) const;
		bool HitTestJoystick(float x, float y) const;
		TouchRouteDecision RouteTouch(int32_t pointer_id, float x, float y) const;

		void SetButtonPressed(HudButtonId id, bool pressed);
		void SetButtonBadge(HudButtonId id, int count);
		void SetButtonToggle(HudButtonId id, bool active);
		void SetMenuExpanded(bool expanded);
		bool IsMenuExpanded() const;
		void SetHudCustomizerOpen(bool open);
		bool IsHudCustomizerOpen() const;
		void SetAutoLootPanelOpen(bool open);
		bool IsAutoLootPanelOpen() const;
		bool IsRightPanelOpen() const;
		void ClearAllButtonPresses();

	private:
		int FindButtonIndex(HudButtonId id) const;
		void AddButton(HudButtonId id, float x, float y, float w, float h, const char* label);
		void CaptureButtonStates(bool* out_pressed, bool* out_toggle, int* out_badge) const;
		void RestoreButtonStates(const bool* pressed, const bool* toggle, const int* badge);

		HudLayoutConfig config_;
		HudComputedLayout layout_;
		bool menu_expanded_ = false;
		bool customizer_open_ = false;
		bool auto_loot_panel_open_ = false;
		bool right_panel_open_ = false;
		bool stored_pressed_[kMaxHudButtons];
		bool stored_toggle_[kMaxHudButtons];
		int stored_badge_[kMaxHudButtons];
	};
} // namespace mobile
} // namespace platform

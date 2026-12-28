#include "Platform/MobileControls/MobileControlsBridge.h"
#include "Platform/Enhanced/EnhancedConfig.h"

namespace platform
{
namespace mobile
{
	namespace
	{
		MobileVirtualJoystick g_virtual_joystick;
		MobileHudLayout g_hud_layout;
		MobileCombatCluster g_combat_cluster;
		platform::combat::CombatHudIndicators g_combat_hud_indicators;
		platform::automation::SmartHuntPanelModel g_smart_hunt_panel;
		platform::telemetry::CombatTelemetry g_combat_telemetry;
		MobilePreferences g_mobile_prefs;
		std::string g_prefs_file_path;
		ExternalPrefsLoadCallback g_external_prefs_load = nullptr;
		ExternalPrefsSaveCallback g_external_prefs_save = nullptr;
		float g_last_virtual_width = 640.0f;
		bool g_gameplay_hud_enabled = false;
		TwoFingerGestureDelta g_pending_camera_delta;
		bool g_has_pending_camera_delta = false;
		bool g_pending_camera_reset = false;
		int32_t g_button_pointers[kMaxHudButtons];
		bool g_button_pointers_initialized = false;

		void EnsureButtonPointersInit()
		{
			if (!g_button_pointers_initialized)
			{
				for (int i = 0; i < kMaxHudButtons; ++i)
				{
					g_button_pointers[i] = -1;
				}
				g_button_pointers_initialized = true;
			}
		}
	} // namespace

	MobileVirtualJoystick& GetVirtualJoystick()
	{
		return g_virtual_joystick;
	}

	MobileHudLayout& GetHudLayout()
	{
		return g_hud_layout;
	}

	MobileCombatCluster& GetCombatCluster()
	{
		return g_combat_cluster;
	}

	platform::combat::CombatHudIndicators& GetCombatHudIndicators()
	{
		return g_combat_hud_indicators;
	}

	platform::automation::SmartHuntPanelModel& GetSmartHuntPanelModel()
	{
		return g_smart_hunt_panel;
	}

	platform::telemetry::CombatTelemetry& GetCombatTelemetry()
	{
		return g_combat_telemetry;
	}

	void ToggleSmartHuntPanel()
	{
		const bool next = !g_smart_hunt_panel.IsVisible();
		g_smart_hunt_panel.SetVisible(next);
		g_hud_layout.SetButtonToggle(HudButtonId::ShortcutSmartHunt, next);
	}

	void UpdateMobileCombatHudSnapshot(const platform::combat::CombatHudSnapshot& snap, int64_t now_ms)
	{
		if (!g_gameplay_hud_enabled)
		{
			return;
		}
		g_combat_hud_indicators.Update(snap, now_ms, 120);
	}

	float GetMobileHudVirtualWidth()
	{
		return g_last_virtual_width;
	}

	void SetMobilePreferencesExternalStorage(
		ExternalPrefsLoadCallback load_cb,
		ExternalPrefsSaveCallback save_cb)
	{
		g_external_prefs_load = load_cb;
		g_external_prefs_save = save_cb;
	}

	void InitializeMobilePreferences(const char* prefs_file_path)
	{
		g_prefs_file_path = (prefs_file_path != nullptr) ? prefs_file_path : "";
		MobilePreferences loaded;
		bool loaded_from_file = false;
		if (!g_prefs_file_path.empty())
		{
			loaded_from_file = MobilePreferencesStore::LoadFromIniFile(g_prefs_file_path.c_str(), &loaded);
		}
		if (!loaded_from_file && g_external_prefs_load != nullptr)
		{
			std::string external_ini;
			if (g_external_prefs_load(&external_ini) && !external_ini.empty())
			{
				loaded = MobilePreferencesStore::LoadFromIniString(external_ini);
				if (!g_prefs_file_path.empty())
				{
					MobilePreferencesStore::SavePreservingIniFile(
						g_prefs_file_path.c_str(),
						MobilePreferencesStore::Sanitize(loaded));
				}
			}
		}
		g_mobile_prefs = MobilePreferencesStore::Sanitize(loaded);
		platform::enhanced::SetEnhancedSaveCallback([](const platform::enhanced::EnhancedSettings& enh)
		{
			g_mobile_prefs.enhanced = platform::enhanced::SanitizeEnhancedSettings(enh);
			if (!g_prefs_file_path.empty())
			{
				MobilePreferencesStore::SavePreservingIniFile(g_prefs_file_path.c_str(), g_mobile_prefs);
			}
			if (g_external_prefs_save != nullptr)
			{
				const std::string serialized = MobilePreferencesStore::MergeIntoIniString("", g_mobile_prefs);
				g_external_prefs_save(serialized);
			}
		});
		platform::enhanced::ApplyEnhancedSettingsMemoryOnly(g_mobile_prefs.enhanced);
		HudLayoutConfig cfg = g_hud_layout.GetConfig();
		cfg.hud_scale = g_mobile_prefs.hud_scale;
		cfg.hud_opacity = g_mobile_prefs.hud_opacity;
		g_hud_layout.SetConfig(cfg);
		JoystickConfig joy_cfg = g_virtual_joystick.GetConfig();
		joy_cfg.floating_anchor = g_mobile_prefs.joystick_floating;
		g_virtual_joystick.SetConfig(joy_cfg);
	}

	const MobilePreferences& GetMobilePreferences()
	{
		return g_mobile_prefs;
	}

	void ApplyAndSaveMobilePreferences(const MobilePreferences& prefs)
	{
		g_mobile_prefs = MobilePreferencesStore::Sanitize(prefs);
		platform::enhanced::ApplyEnhancedSettingsMemoryOnly(g_mobile_prefs.enhanced);
		HudLayoutConfig cfg = g_hud_layout.GetConfig();
		cfg.hud_scale = g_mobile_prefs.hud_scale;
		cfg.hud_opacity = g_mobile_prefs.hud_opacity;
		g_hud_layout.SetConfig(cfg);
		JoystickConfig joy_cfg = g_virtual_joystick.GetConfig();
		joy_cfg.floating_anchor = g_mobile_prefs.joystick_floating;
		g_virtual_joystick.SetConfig(joy_cfg);
		if (!g_prefs_file_path.empty())
		{
			MobilePreferencesStore::SavePreservingIniFile(g_prefs_file_path.c_str(), g_mobile_prefs);
		}
		if (g_external_prefs_save != nullptr)
		{
			const std::string serialized = MobilePreferencesStore::MergeIntoIniString("", g_mobile_prefs);
			g_external_prefs_save(serialized);
		}
	}

	void SetGameplayHudEnabled(bool enabled)
	{
		g_gameplay_hud_enabled = enabled;
		if (!enabled)
		{
			ResetMobileControlsRuntime();
		}
	}

	bool IsGameplayHudEnabled()
	{
		return g_gameplay_hud_enabled;
	}

	bool IsMobileAttackHeld()
	{
		return g_gameplay_hud_enabled && g_combat_cluster.IsAttackHeld();
	}

	bool IsMobileAltModifierActive()
	{
		return g_gameplay_hud_enabled && g_combat_cluster.IsAltModifierActive();
	}

	bool IsMobileCtrlModifierActive()
	{
		return g_gameplay_hud_enabled && g_combat_cluster.IsCtrlModifierActive();
	}

	bool PopMobileCombatAction(CombatHudAction* out_action)
	{
		return g_combat_cluster.PopAction(out_action);
	}

	void PushTwoFingerCameraDelta(const TwoFingerGestureDelta& delta)
	{
		if (!delta.active)
		{
			return;
		}
		if (!g_has_pending_camera_delta)
		{
			g_pending_camera_delta = delta;
			g_has_pending_camera_delta = true;
		}
		else
		{
			g_pending_camera_delta.pinch_scale_delta += delta.pinch_scale_delta;
			g_pending_camera_delta.rotation_deg_delta += delta.rotation_deg_delta;
			g_pending_camera_delta.center_x = delta.center_x;
			g_pending_camera_delta.center_y = delta.center_y;
		}
	}

	bool PopTwoFingerCameraDelta(TwoFingerGestureDelta* out_delta)
	{
		if (!g_has_pending_camera_delta || out_delta == nullptr)
		{
			return false;
		}
		*out_delta = g_pending_camera_delta;
		g_pending_camera_delta = TwoFingerGestureDelta{};
		g_has_pending_camera_delta = false;
		return true;
	}

	void RequestMobileCameraReset()
	{
		g_pending_camera_reset = true;
	}

	bool ConsumeMobileCameraReset()
	{
		if (!g_pending_camera_reset)
		{
			return false;
		}
		g_pending_camera_reset = false;
		return true;
	}

	void UpdateMobileHudFrameContext(const HudVisibilityContext& ctx)
	{
		if (ctx.virtual_width > 0.0f)
		{
			g_last_virtual_width = ctx.virtual_width;
		}
		g_hud_layout.UpdateContext(ctx);
		const HudComputedLayout& layout = g_hud_layout.GetLayout();
		JoystickConfig joy_cfg = layout.joystick;
		joy_cfg.floating_anchor = g_mobile_prefs.joystick_floating;
		g_virtual_joystick.SetConfig(joy_cfg);
		SetGameplayHudEnabled(layout.joystick_visible);
	}

	void ResetMobileControlsRuntime()
	{
		EnsureButtonPointersInit();
		g_virtual_joystick.Reset();
		g_combat_cluster.Reset();
		g_combat_hud_indicators.Reset();
		g_smart_hunt_panel.Reset();
		g_hud_layout.SetButtonToggle(HudButtonId::ShortcutSmartHunt, false);
		g_hud_layout.SetHudCustomizerOpen(false);
		g_hud_layout.SetMenuExpanded(false);
		g_hud_layout.SetButtonToggle(HudButtonId::ShortcutAltNames, false);
		g_hud_layout.SetButtonToggle(HudButtonId::ShortcutCtrlPvp, false);
		g_hud_layout.ClearAllButtonPresses();
		g_pending_camera_delta = TwoFingerGestureDelta{};
		g_has_pending_camera_delta = false;
		g_pending_camera_reset = false;
		for (int i = 0; i < kMaxHudButtons; ++i)
		{
			g_button_pointers[i] = -1;
		}
	}

	TouchRouteDecision ResolveMobileTouchOwner(int32_t pointer_id, float x, float y, void* user_data)
	{
		(void)user_data;
		if (!g_gameplay_hud_enabled)
		{
			TouchRouteDecision world;
			world.owner = TouchOwner::WorldTap;
			world.owner_tag = -1;
			world.consumed = false;
			return world;
		}
		return g_hud_layout.RouteTouch(pointer_id, x, y);
	}

	void DispatchMobileHudPointerDown(int32_t pointer_id, TouchOwner owner, int32_t owner_tag, float x, float y)
	{
		if (owner == TouchOwner::HudJoystick)
		{
			g_virtual_joystick.OnPointerDown(pointer_id, x, y);
			return;
		}
		if (owner == TouchOwner::HudButton && owner_tag >= 0 && owner_tag < kMaxHudButtons)
		{
			EnsureButtonPointersInit();
			g_button_pointers[owner_tag] = pointer_id;
			const HudButtonId id = static_cast<HudButtonId>(owner_tag);
			g_hud_layout.SetButtonPressed(id, true);

			switch (id)
			{
			case HudButtonId::AttackSkill:
				g_combat_cluster.SetAttackHeld(true);
				break;
			case HudButtonId::TargetCycle:
				g_combat_cluster.EnqueueAction(CombatHudActionType::TargetCycle);
				break;
			case HudButtonId::LootPickup:
				g_combat_cluster.EnqueueAction(CombatHudActionType::LootPickup);
				break;
			case HudButtonId::SkillSlot1:
				g_combat_cluster.EnqueueAction(CombatHudActionType::SelectSkillSlot, 1);
				break;
			case HudButtonId::SkillSlot2:
				g_combat_cluster.EnqueueAction(CombatHudActionType::SelectSkillSlot, 2);
				break;
			case HudButtonId::SkillSlot3:
				g_combat_cluster.EnqueueAction(CombatHudActionType::SelectSkillSlot, 3);
				break;
			case HudButtonId::SkillSlot4:
				g_combat_cluster.EnqueueAction(CombatHudActionType::SelectSkillSlot, 4);
				break;
			case HudButtonId::PotionQ:
				g_combat_cluster.EnqueueAction(CombatHudActionType::UsePotionSlot, 0);
				break;
			case HudButtonId::PotionW:
				g_combat_cluster.EnqueueAction(CombatHudActionType::UsePotionSlot, 1);
				break;
			case HudButtonId::PotionE:
				g_combat_cluster.EnqueueAction(CombatHudActionType::UsePotionSlot, 2);
				break;
			case HudButtonId::PotionR:
				g_combat_cluster.EnqueueAction(CombatHudActionType::UsePotionSlot, 3);
				break;
			case HudButtonId::MenuToggle:
				g_hud_layout.SetHudCustomizerOpen(false);
				g_hud_layout.SetMenuExpanded(!g_hud_layout.IsMenuExpanded());
				break;
			case HudButtonId::ChatOpen:
				g_hud_layout.SetMenuExpanded(false);
				g_combat_cluster.EnqueueAction(CombatHudActionType::OpenChat);
				break;
			case HudButtonId::ShortcutMap:
			case HudButtonId::ShortcutMinimap:
			case HudButtonId::ShortcutInventory:
			case HudButtonId::ShortcutCharacter:
			case HudButtonId::ShortcutParty:
			case HudButtonId::ShortcutGuild:
			case HudButtonId::ShortcutCommand:
			case HudButtonId::ShortcutLegacyTree:
				g_hud_layout.SetMenuExpanded(false);
				g_combat_cluster.EnqueueAction(CombatHudActionType::ToggleShortcutWindow, static_cast<int>(id));
				break;
			case HudButtonId::ShortcutAutoAttack:
				g_combat_cluster.EnqueueAction(CombatHudActionType::ToggleAutoAttack);
				break;
			case HudButtonId::ShortcutAltNames:
			{
				const bool nextAlt = !g_combat_cluster.IsAltModifierActive();
				g_combat_cluster.SetAltModifier(nextAlt);
				g_hud_layout.SetButtonToggle(HudButtonId::ShortcutAltNames, nextAlt);
				break;
			}
			case HudButtonId::ShortcutCtrlPvp:
			{
				const bool nextCtrl = !g_combat_cluster.IsCtrlModifierActive();
				g_combat_cluster.SetCtrlModifier(nextCtrl);
				g_hud_layout.SetButtonToggle(HudButtonId::ShortcutCtrlPvp, nextCtrl);
				break;
			}
			case HudButtonId::ShortcutSystemMenu:
				g_hud_layout.SetMenuExpanded(false);
				g_combat_cluster.EnqueueAction(CombatHudActionType::OpenSystemMenu);
				break;
			case HudButtonId::ShortcutCamReset:
				g_hud_layout.SetMenuExpanded(false);
				RequestMobileCameraReset();
				break;
			case HudButtonId::ShortcutSmartHunt:
				g_hud_layout.SetMenuExpanded(false);
				g_hud_layout.SetHudCustomizerOpen(false);
				ToggleSmartHuntPanel();
				break;
			case HudButtonId::ShortcutHudStyle:
				g_hud_layout.SetMenuExpanded(false);
				g_hud_layout.SetHudCustomizerOpen(!g_hud_layout.IsHudCustomizerOpen());
				break;
			case HudButtonId::ShortcutAutoLoot:
				g_hud_layout.SetMenuExpanded(false);
				g_hud_layout.SetAutoLootPanelOpen(!g_hud_layout.IsAutoLootPanelOpen());
				break;
			case HudButtonId::AutoLootMasterToggle:
			{
				MobilePreferences next = g_mobile_prefs;
				next.auto_loot_enabled = !next.auto_loot_enabled;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::AutoLootCat0:
			case HudButtonId::AutoLootCat1:
			case HudButtonId::AutoLootCat2:
			case HudButtonId::AutoLootCat3:
			case HudButtonId::AutoLootCat4:
			case HudButtonId::AutoLootCat5:
			case HudButtonId::AutoLootCat6:
			case HudButtonId::AutoLootCat7:
			case HudButtonId::AutoLootCat8:
			{
				MobilePreferences next = g_mobile_prefs;
				const int cat_idx = static_cast<int>(id) - static_cast<int>(HudButtonId::AutoLootCat0);
				next.auto_loot_mask ^= (1u << static_cast<uint32_t>(cat_idx));
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::AutoLootClose:
				g_hud_layout.SetAutoLootPanelOpen(false);
				ApplyAndSaveMobilePreferences(g_mobile_prefs);
				break;
			case HudButtonId::CustomizerSizeDown:
			{
				MobilePreferences next = g_mobile_prefs;
				next.hud_scale = next.hud_scale - 0.05f;
				if (next.hud_scale < 0.75f) next.hud_scale = 0.75f;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerSizeUp:
			{
				MobilePreferences next = g_mobile_prefs;
				next.hud_scale = next.hud_scale + 0.05f;
				if (next.hud_scale > 1.30f) next.hud_scale = 1.30f;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerFontDown:
			{
				MobilePreferences next = g_mobile_prefs;
				next.hud_font_scale = next.hud_font_scale - 0.10f;
				if (next.hud_font_scale < 0.70f) next.hud_font_scale = 0.70f;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerFontUp:
			{
				MobilePreferences next = g_mobile_prefs;
				next.hud_font_scale = next.hud_font_scale + 0.10f;
				if (next.hud_font_scale > 1.60f) next.hud_font_scale = 1.60f;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerZoomDown:
			{
				MobilePreferences next = g_mobile_prefs;
				next.ui_zoom = next.ui_zoom - 0.05f;
				if (next.ui_zoom < 1.00f) next.ui_zoom = 1.00f;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerZoomUp:
			{
				MobilePreferences next = g_mobile_prefs;
				next.ui_zoom = next.ui_zoom + 0.05f;
				if (next.ui_zoom > 1.35f) next.ui_zoom = 1.35f;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerOpacityDown:
			{
				MobilePreferences next = g_mobile_prefs;
				next.hud_opacity = next.hud_opacity - 0.10f;
				if (next.hud_opacity < 0.30f) next.hud_opacity = 0.30f;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerOpacityUp:
			{
				MobilePreferences next = g_mobile_prefs;
				next.hud_opacity = next.hud_opacity + 0.10f;
				if (next.hud_opacity > 1.00f) next.hud_opacity = 1.00f;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerColor0:
			case HudButtonId::CustomizerColor1:
			case HudButtonId::CustomizerColor2:
			case HudButtonId::CustomizerColor3:
			case HudButtonId::CustomizerColor4:
			case HudButtonId::CustomizerColor5:
			{
				MobilePreferences next = g_mobile_prefs;
				const int color_idx = static_cast<int>(id) - static_cast<int>(HudButtonId::CustomizerColor0);
				next.hud_color_theme = SanitizeHudColorTheme(color_idx);
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerJoyMode:
			{
				MobilePreferences next = g_mobile_prefs;
				next.joystick_floating = !next.joystick_floating;
				ApplyAndSaveMobilePreferences(next);
				break;
			}
			case HudButtonId::CustomizerReset:
			{
				ApplyAndSaveMobilePreferences(MobilePreferences{});
				break;
			}
			case HudButtonId::CustomizerClose:
				ApplyAndSaveMobilePreferences(g_mobile_prefs);
				g_hud_layout.SetHudCustomizerOpen(false);
				break;
			case HudButtonId::CloseActivePanel:
				g_hud_layout.SetMenuExpanded(false);
				g_hud_layout.SetHudCustomizerOpen(false);
				g_combat_cluster.EnqueueAction(CombatHudActionType::CloseActivePanel);
				break;
			default:
				break;
			}
		}
	}

	void DispatchMobileHudPointerMove(int32_t pointer_id, float x, float y)
	{
		if (g_virtual_joystick.GetPointerId() == pointer_id)
		{
			g_virtual_joystick.OnPointerMove(pointer_id, x, y);
		}
	}

	void DispatchMobileHudPointerUp(int32_t pointer_id)
	{
		EnsureButtonPointersInit();
		if (g_virtual_joystick.GetPointerId() == pointer_id)
		{
			g_virtual_joystick.OnPointerUp(pointer_id);
			return;
		}
		for (int i = 0; i < kMaxHudButtons; ++i)
		{
			if (g_button_pointers[i] == pointer_id)
			{
				g_button_pointers[i] = -1;
				const HudButtonId id = static_cast<HudButtonId>(i);
				g_hud_layout.SetButtonPressed(id, false);
				if (id == HudButtonId::AttackSkill)
				{
					g_combat_cluster.SetAttackHeld(false);
				}
			}
		}
	}

	bool TryConsumeJoystickMoveTarget(
		int hero_tile_x,
		int hero_tile_y,
		bool hero_is_moving,
		float camera_angle_z_deg,
		int64_t now_ms,
		TileWalkablePredicate is_walkable,
		void* user_data,
		int* out_target_x,
		int* out_target_y)
	{
		if (!g_gameplay_hud_enabled || out_target_x == nullptr || out_target_y == nullptr)
		{
			return false;
		}
		const JoystickMoveTarget target = g_virtual_joystick.ComputeMoveTarget(
			hero_tile_x,
			hero_tile_y,
			hero_is_moving,
			camera_angle_z_deg,
			now_ms,
			is_walkable,
			user_data);
		if (!target.should_emit)
		{
			return false;
		}
		*out_target_x = target.target_x;
		*out_target_y = target.target_y;
		return true;
	}

	bool TryConsumeJoystickStopRequest()
	{
		if (!g_gameplay_hud_enabled)
		{
			return false;
		}
		return g_virtual_joystick.ConsumePendingStop();
	}
} // namespace mobile
} // namespace platform

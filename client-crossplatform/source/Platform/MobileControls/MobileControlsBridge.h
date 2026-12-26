#pragma once

#include "Platform/Automation/SmartHuntPanelModel.h"
#include "Platform/Combat/CombatHudIndicators.h"
#include "Platform/Telemetry/CombatTelemetry.h"
#include "Platform/MobileControls/MobileCombatCluster.h"
#include "Platform/MobileControls/MobileHudLayout.h"
#include "Platform/MobileControls/MobilePreferencesStore.h"
#include "Platform/MobileControls/MobileVirtualJoystick.h"

namespace platform
{
namespace mobile
{
	MobileVirtualJoystick& GetVirtualJoystick();
	MobileHudLayout& GetHudLayout();
	MobileCombatCluster& GetCombatCluster();
	platform::combat::CombatHudIndicators& GetCombatHudIndicators();
	platform::automation::SmartHuntPanelModel& GetSmartHuntPanelModel();
	platform::telemetry::CombatTelemetry& GetCombatTelemetry();

	void ToggleSmartHuntPanel();
	void UpdateMobileCombatHudSnapshot(const platform::combat::CombatHudSnapshot& snap, int64_t now_ms);
	float GetMobileHudVirtualWidth();

	using ExternalPrefsLoadCallback = bool (*)(std::string* out_ini_content);
	using ExternalPrefsSaveCallback = bool (*)(const std::string& ini_content);

	void SetMobilePreferencesExternalStorage(
		ExternalPrefsLoadCallback load_cb,
		ExternalPrefsSaveCallback save_cb);
	void InitializeMobilePreferences(const char* prefs_file_path);
	const MobilePreferences& GetMobilePreferences();
	void ApplyAndSaveMobilePreferences(const MobilePreferences& prefs);

	void SetGameplayHudEnabled(bool enabled);
	bool IsGameplayHudEnabled();

	bool IsMobileAttackHeld();
	bool IsMobileAltModifierActive();
	bool IsMobileCtrlModifierActive();
	bool PopMobileCombatAction(CombatHudAction* out_action);

	void PushTwoFingerCameraDelta(const TwoFingerGestureDelta& delta);
	bool PopTwoFingerCameraDelta(TwoFingerGestureDelta* out_delta);
	void RequestMobileCameraReset();
	bool ConsumeMobileCameraReset();

	void UpdateMobileHudFrameContext(const HudVisibilityContext& ctx);
	void ResetMobileControlsRuntime();

	TouchRouteDecision ResolveMobileTouchOwner(int32_t pointer_id, float x, float y, void* user_data);
	void DispatchMobileHudPointerDown(int32_t pointer_id, TouchOwner owner, int32_t owner_tag, float x, float y);
	void DispatchMobileHudPointerMove(int32_t pointer_id, float x, float y);
	void DispatchMobileHudPointerUp(int32_t pointer_id);

	bool TryConsumeJoystickMoveTarget(
		int hero_tile_x,
		int hero_tile_y,
		bool hero_is_moving,
		float camera_angle_z_deg,
		int64_t now_ms,
		TileWalkablePredicate is_walkable,
		void* user_data,
		int* out_target_x,
		int* out_target_y);
	bool TryConsumeJoystickStopRequest();
} // namespace mobile
} // namespace platform

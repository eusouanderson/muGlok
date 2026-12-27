#pragma once

#include <cstdint>

namespace platform
{
namespace mobile
{
	enum class CombatHudActionType : uint8_t
	{
		None = 0,
		TargetCycle,
		LootPickup,
		SelectSkillSlot,
		UsePotionSlot,
		ToggleMenu,
		OpenChat,
		ToggleShortcutWindow,
		ToggleAutoAttack,
		OpenSystemMenu,
		ResetCamera,
		CloseActivePanel
	};

	struct CombatHudAction
	{
		CombatHudActionType type = CombatHudActionType::None;
		int slot_index = 0;
	};

	struct NearbyCandidate
	{
		int client_index = -1;
		float dist_sq = 0.0f;
		bool is_monster = false;
	};

	struct AutoAttackContext
	{
		bool auto_attack_enabled = false;
		bool hero_dead = false;
		bool hero_in_safe_zone = false;
		bool map_restricted = false;
		bool hero_incapacitated = false;
		bool joystick_active = false;
		bool manual_attack_held = false;
		bool manual_pointer_active = false;
		int current_target = -1;
		bool current_target_valid = false;
		float current_target_dist_sq = 0.0f;
		bool can_use_offensive_skill = false;
		float acquire_radius_sq = 640000.0f; // 8 tiles (800 units)^2
		float keep_radius_sq = 810000.0f;    // 9 tiles (900 units)^2 hysteresis
	};

	struct AutoAttackDecision
	{
		bool should_attack = false;
		bool should_clear_target = false;
		int target_client_index = -1;
		bool use_skill = false;
	};

	constexpr int kMaxQueuedHudActions = 8;

	class MobileCombatCluster
	{
	public:
		MobileCombatCluster();

		void Reset();

		void SetAttackHeld(bool held);
		bool IsAttackHeld() const;

		void SetAutoAttackActive(bool active);
		bool IsAutoAttackActive() const;

		void SetAltModifier(bool active);
		bool IsAltModifierActive() const;
		void SetCtrlModifier(bool active);
		bool IsCtrlModifierActive() const;

		bool EnqueueAction(CombatHudActionType type, int slot_index = 0);
		bool PopAction(CombatHudAction* out_action);
		int GetPendingActionCount() const;

		bool ShouldRefreshBadges(int64_t now_ms, int64_t interval_ms = 250);

		static int PickNextNearbyTarget(
			int current_target,
			const NearbyCandidate* candidates,
			int count,
			float max_dist_sq = 1000000.0f);

		static int PickBestAutoTarget(
			int current_target,
			const NearbyCandidate* candidates,
			int count,
			float max_dist_sq = 1000000.0f);

		static AutoAttackDecision EvaluateAutoAttack(
			const AutoAttackContext& ctx,
			const NearbyCandidate* candidates,
			int count);

	private:
		static int SortValidMonsters(
			const NearbyCandidate* candidates,
			int count,
			float max_dist_sq,
			NearbyCandidate* out_sorted,
			int max_out);

		bool attack_held_ = false;
		bool auto_attack_active_ = false;
		bool alt_modifier_active_ = false;
		bool ctrl_modifier_active_ = false;
		CombatHudAction queue_[kMaxQueuedHudActions];
		int queue_head_ = 0;
		int queue_tail_ = 0;
		int queue_count_ = 0;

		bool has_badge_timestamp_ = false;
		int64_t last_badge_refresh_ms_ = 0;
	};
} // namespace mobile
} // namespace platform

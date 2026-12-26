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

	constexpr int kMaxQueuedHudActions = 8;

	class MobileCombatCluster
	{
	public:
		MobileCombatCluster();

		void Reset();

		void SetAttackHeld(bool held);
		bool IsAttackHeld() const;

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

	private:
		static int SortValidMonsters(
			const NearbyCandidate* candidates,
			int count,
			float max_dist_sq,
			NearbyCandidate* out_sorted,
			int max_out);

		bool attack_held_ = false;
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

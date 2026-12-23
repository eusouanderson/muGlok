#include "Platform/MobileControls/MobileCombatCluster.h"

namespace platform
{
namespace mobile
{
	namespace
	{
		constexpr int kMaxSortedCandidates = 32;
	} // namespace

	MobileCombatCluster::MobileCombatCluster()
		: queue_{}
	{
	}

	void MobileCombatCluster::Reset()
	{
		attack_held_ = false;
		alt_modifier_active_ = false;
		ctrl_modifier_active_ = false;
		queue_head_ = 0;
		queue_tail_ = 0;
		queue_count_ = 0;
		has_badge_timestamp_ = false;
		last_badge_refresh_ms_ = 0;
		for (int i = 0; i < kMaxQueuedHudActions; ++i)
		{
			queue_[i] = CombatHudAction{};
		}
	}

	void MobileCombatCluster::SetAttackHeld(bool held)
	{
		attack_held_ = held;
	}

	bool MobileCombatCluster::IsAttackHeld() const
	{
		return attack_held_;
	}

	void MobileCombatCluster::SetAltModifier(bool active)
	{
		alt_modifier_active_ = active;
	}

	bool MobileCombatCluster::IsAltModifierActive() const
	{
		return alt_modifier_active_;
	}

	void MobileCombatCluster::SetCtrlModifier(bool active)
	{
		ctrl_modifier_active_ = active;
	}

	bool MobileCombatCluster::IsCtrlModifierActive() const
	{
		return ctrl_modifier_active_;
	}

	bool MobileCombatCluster::EnqueueAction(CombatHudActionType type, int slot_index)
	{
		if (type == CombatHudActionType::None || queue_count_ >= kMaxQueuedHudActions)
		{
			return false;
		}
		queue_[queue_tail_] = CombatHudAction{ type, slot_index };
		queue_tail_ = (queue_tail_ + 1) % kMaxQueuedHudActions;
		++queue_count_;
		return true;
	}

	bool MobileCombatCluster::PopAction(CombatHudAction* out_action)
	{
		if (out_action == nullptr || queue_count_ <= 0)
		{
			return false;
		}
		*out_action = queue_[queue_head_];
		queue_[queue_head_] = CombatHudAction{};
		queue_head_ = (queue_head_ + 1) % kMaxQueuedHudActions;
		--queue_count_;
		return true;
	}

	int MobileCombatCluster::GetPendingActionCount() const
	{
		return queue_count_;
	}

	bool MobileCombatCluster::ShouldRefreshBadges(int64_t now_ms, int64_t interval_ms)
	{
		if (interval_ms < 0)
		{
			interval_ms = 0;
		}
		if (!has_badge_timestamp_ || (now_ms - last_badge_refresh_ms_) >= interval_ms || now_ms < last_badge_refresh_ms_)
		{
			has_badge_timestamp_ = true;
			last_badge_refresh_ms_ = now_ms;
			return true;
		}
		return false;
	}

	int MobileCombatCluster::SortValidMonsters(
		const NearbyCandidate* candidates,
		int count,
		float max_dist_sq,
		NearbyCandidate* out_sorted,
		int max_out)
	{
		if (candidates == nullptr || out_sorted == nullptr || count <= 0 || max_out <= 0)
		{
			return 0;
		}

		int n = 0;
		for (int i = 0; i < count && n < max_out; ++i)
		{
			const NearbyCandidate& c = candidates[i];
			if (!c.is_monster || c.client_index < 0 || c.dist_sq < 0.0f || c.dist_sq > max_dist_sq)
			{
				continue;
			}
			// Insertion sort by ascending dist_sq (tie-break by client_index for determinism).
			int pos = n;
			while (pos > 0)
			{
				const NearbyCandidate& prev = out_sorted[pos - 1];
				const bool less = (c.dist_sq < prev.dist_sq)
					|| (c.dist_sq == prev.dist_sq && c.client_index < prev.client_index);
				if (!less)
				{
					break;
				}
				out_sorted[pos] = prev;
				--pos;
			}
			out_sorted[pos] = c;
			++n;
		}
		return n;
	}

	int MobileCombatCluster::PickNextNearbyTarget(
		int current_target,
		const NearbyCandidate* candidates,
		int count,
		float max_dist_sq)
	{
		NearbyCandidate sorted[kMaxSortedCandidates];
		const int n = SortValidMonsters(candidates, count, max_dist_sq, sorted, kMaxSortedCandidates);
		if (n == 0)
		{
			return -1;
		}
		for (int i = 0; i < n; ++i)
		{
			if (sorted[i].client_index == current_target)
			{
				return sorted[(i + 1) % n].client_index;
			}
		}
		return sorted[0].client_index;
	}

	int MobileCombatCluster::PickBestAutoTarget(
		int current_target,
		const NearbyCandidate* candidates,
		int count,
		float max_dist_sq)
	{
		NearbyCandidate sorted[kMaxSortedCandidates];
		const int n = SortValidMonsters(candidates, count, max_dist_sq, sorted, kMaxSortedCandidates);
		if (n == 0)
		{
			return -1;
		}
		if (current_target >= 0)
		{
			for (int i = 0; i < n; ++i)
			{
				if (sorted[i].client_index == current_target)
				{
					return current_target;
				}
			}
		}
		return sorted[0].client_index;
	}
} // namespace mobile
} // namespace platform

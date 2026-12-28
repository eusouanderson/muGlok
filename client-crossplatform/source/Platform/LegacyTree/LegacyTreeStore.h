#pragma once

#include "LegacyTreeTypes.h"
#include <cstdint>
#include <cstddef>

namespace platform
{
namespace legacy_tree
{
	struct LegacyToastEvent
	{
		bool active = false;
		uint16_t boss_key = 0;
		uint8_t points_gained = 0;
		uint16_t defeated_count = 0;
		uint16_t total_bosses = kBossCount;
		uint64_t shown_at_ms = 0;
	};

	class LegacyTreeStore
	{
	public:
		LegacyTreeStore();

		void Clear();

		bool IsSynced() const { return m_synced; }
		uint16_t GetAvailablePoints() const { return m_available_points; }
		uint16_t GetSpentPoints() const { return m_spent_points; }
		uint16_t GetResetCount() const { return m_reset_count; }

		uint8_t GetNodeRank(uint16_t node_id) const;
		bool IsBossDefeated(uint16_t boss_key) const;
		uint16_t GetDefeatedBossCount() const;

		bool ArePrereqsMet(uint16_t node_id) const;
		bool CanUpgradeNode(uint16_t node_id) const;
		LegacyNodeVisualState GetNodeVisualState(uint16_t node_id) const;

		bool HasPendingRequest(uint64_t now_ms) const;
		void MarkUpgradePending(uint16_t node_id, uint64_t now_ms);

		LegacyUpgradeResult GetLastResult() const { return m_last_result; }
		uint16_t GetLastUnlockedNodeId() const { return m_last_unlocked_node_id; }
		uint32_t GetUnlockFxSeq() const { return m_unlock_fx_seq; }

		const LegacyToastEvent& GetToast() const { return m_toast; }
		void ClearExpiredToast(uint64_t now_ms, uint64_t duration_ms = 4500);

		bool HandlePacket(const uint8_t* data, size_t size, uint64_t now_ms = 0);

		static void BuildSyncRequest(uint8_t out[5]);
		static void BuildUpgradeRequest(uint16_t node_id, uint8_t expected_rank, uint8_t out[7]);
		static void BuildResetRequest(uint8_t out[5]);

	private:
		bool m_synced = false;
		uint16_t m_available_points = 0;
		uint16_t m_spent_points = 0;
		uint16_t m_reset_count = 0;
		uint8_t m_node_ranks[kNodeCount] = {};
		bool m_boss_defeated[kBossCount] = {};

		uint16_t m_pending_node_id = 0;
		uint64_t m_pending_since_ms = 0;

		LegacyUpgradeResult m_last_result = LegacyUpgradeResult::Ok;
		uint16_t m_last_unlocked_node_id = 0;
		uint32_t m_unlock_fx_seq = 0;

		LegacyToastEvent m_toast;
	};

	LegacyTreeStore& GetLegacyTreeStore();
} // namespace legacy_tree
} // namespace platform

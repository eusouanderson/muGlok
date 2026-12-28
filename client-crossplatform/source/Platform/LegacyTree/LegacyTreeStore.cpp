#include "LegacyTreeStore.h"
#include <cstring>

namespace platform
{
namespace legacy_tree
{
	namespace
	{
		inline uint16_t ReadU16LE(const uint8_t* p)
		{
			return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
		}

		inline void WriteU16LE(uint8_t* p, uint16_t v)
		{
			p[0] = static_cast<uint8_t>(v & 0xFF);
			p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
		}
	} // namespace

	LegacyTreeStore::LegacyTreeStore()
	{
		Clear();
	}

	void LegacyTreeStore::Clear()
	{
		m_synced = false;
		m_available_points = 0;
		m_spent_points = 0;
		m_reset_count = 0;
		std::memset(m_node_ranks, 0, sizeof(m_node_ranks));
		std::memset(m_boss_defeated, 0, sizeof(m_boss_defeated));
		m_pending_node_id = 0;
		m_pending_since_ms = 0;
		m_last_result = LegacyUpgradeResult::Ok;
		m_last_unlocked_node_id = 0;
		m_toast = LegacyToastEvent{};
	}

	uint8_t LegacyTreeStore::GetNodeRank(uint16_t node_id) const
	{
		const int idx = FindNodeIndex(node_id);
		return (idx >= 0) ? m_node_ranks[idx] : 0;
	}

	bool LegacyTreeStore::IsBossDefeated(uint16_t boss_key) const
	{
		const int idx = FindBossIndex(boss_key);
		return (idx >= 0) ? m_boss_defeated[idx] : false;
	}

	uint16_t LegacyTreeStore::GetDefeatedBossCount() const
	{
		uint16_t count = 0;
		for (int i = 0; i < kBossCount; ++i)
		{
			if (m_boss_defeated[i]) ++count;
		}
		return count;
	}

	bool LegacyTreeStore::ArePrereqsMet(uint16_t node_id) const
	{
		const int idx = FindNodeIndex(node_id);
		if (idx < 0) return false;
		const LegacyNodeDef& def = kNodeCatalog[idx];
		if (def.prereq_a != 0 && GetNodeRank(def.prereq_a) < def.prereq_rank_a)
		{
			return false;
		}
		if (def.prereq_b != 0 && GetNodeRank(def.prereq_b) < def.prereq_rank_b)
		{
			return false;
		}
		return true;
	}

	bool LegacyTreeStore::CanUpgradeNode(uint16_t node_id) const
	{
		const int idx = FindNodeIndex(node_id);
		if (idx < 0) return false;
		const LegacyNodeDef& def = kNodeCatalog[idx];
		if (m_node_ranks[idx] >= def.max_rank) return false;
		if (!ArePrereqsMet(node_id)) return false;
		return m_available_points >= def.cost_per_rank;
	}

	LegacyNodeVisualState LegacyTreeStore::GetNodeVisualState(uint16_t node_id) const
	{
		const int idx = FindNodeIndex(node_id);
		if (idx < 0) return LegacyNodeVisualState::Locked;
		const LegacyNodeDef& def = kNodeCatalog[idx];
		const uint8_t rank = m_node_ranks[idx];
		if (rank >= def.max_rank)
		{
			return LegacyNodeVisualState::Maxed;
		}
		if (rank > 0)
		{
			return LegacyNodeVisualState::Invested;
		}
		if (ArePrereqsMet(node_id) && m_available_points >= def.cost_per_rank)
		{
			return LegacyNodeVisualState::Available;
		}
		return LegacyNodeVisualState::Locked;
	}

	bool LegacyTreeStore::HasPendingRequest(uint64_t now_ms) const
	{
		if (m_pending_node_id == 0) return false;
		if (now_ms >= m_pending_since_ms && (now_ms - m_pending_since_ms) > 3000)
		{
			return false;
		}
		return true;
	}

	void LegacyTreeStore::MarkUpgradePending(uint16_t node_id, uint64_t now_ms)
	{
		m_pending_node_id = node_id;
		m_pending_since_ms = now_ms;
	}

	void LegacyTreeStore::ClearExpiredToast(uint64_t now_ms, uint64_t duration_ms)
	{
		if (m_toast.active && now_ms >= m_toast.shown_at_ms && (now_ms - m_toast.shown_at_ms) >= duration_ms)
		{
			m_toast.active = false;
		}
	}

	bool LegacyTreeStore::HandlePacket(const uint8_t* data, size_t size, uint64_t now_ms)
	{
		if (data == nullptr || size < 5)
		{
			return false;
		}

		// C2 snapshot: [C2][lenHi][lenLo][F3][E3][ver][avail:2][spent:2][reset:2][nodeCount][bossCount]...
		if (data[0] == 0xC2 && data[3] == kHeadCode && data[4] == kSubCodeSync)
		{
			if (size < 14) return false;
			const size_t pktLen = (static_cast<size_t>(data[1]) << 8) | static_cast<size_t>(data[2]);
			if (pktLen > size || pktLen < 14) return false;

			const uint8_t nodeCount = data[12];
			const uint8_t bossCount = data[13];
			const size_t needed = 14 + static_cast<size_t>(nodeCount) * 3 + static_cast<size_t>(bossCount) * 4;
			if (pktLen < needed) return false;

			m_available_points = ReadU16LE(data + 6);
			m_spent_points = ReadU16LE(data + 8);
			m_reset_count = ReadU16LE(data + 10);
			std::memset(m_node_ranks, 0, sizeof(m_node_ranks));
			std::memset(m_boss_defeated, 0, sizeof(m_boss_defeated));

			size_t offset = 14;
			for (uint8_t i = 0; i < nodeCount; ++i)
			{
				const uint16_t nodeId = ReadU16LE(data + offset);
				const uint8_t rank = data[offset + 2];
				const int idx = FindNodeIndex(nodeId);
				if (idx >= 0)
				{
					m_node_ranks[idx] = rank;
				}
				offset += 3;
			}
			for (uint8_t i = 0; i < bossCount; ++i)
			{
				const uint16_t bossKey = ReadU16LE(data + offset);
				const uint8_t defeated = data[offset + 2];
				const int idx = FindBossIndex(bossKey);
				if (idx >= 0)
				{
					m_boss_defeated[idx] = (defeated != 0);
				}
				offset += 4;
			}
			m_synced = true;
			m_pending_node_id = 0;
			return true;
		}

		// C1 packets
		if (data[0] != 0xC1 || data[2] != kHeadCode)
		{
			return false;
		}

		if (data[3] == kSubCodeUpgrade && size >= 12)
		{
			const LegacyUpgradeResult res = static_cast<LegacyUpgradeResult>(data[4]);
			const uint16_t nodeId = ReadU16LE(data + 5);
			const uint8_t newRank = data[7];
			m_available_points = ReadU16LE(data + 8);
			m_spent_points = ReadU16LE(data + 10);
			m_last_result = res;
			m_pending_node_id = 0;

			if (res == LegacyUpgradeResult::Ok)
			{
				const int idx = FindNodeIndex(nodeId);
				if (idx >= 0)
				{
					m_node_ranks[idx] = newRank;
				}
				m_last_unlocked_node_id = nodeId;
				++m_unlock_fx_seq;
			}
			return true;
		}

		if (data[3] == kSubCodeBossReward && size >= 13)
		{
			const uint16_t bossKey = ReadU16LE(data + 4);
			const uint8_t ptsGained = data[6];
			m_available_points = ReadU16LE(data + 7);
			const uint16_t defeatedCount = ReadU16LE(data + 9);
			const uint16_t totalBosses = ReadU16LE(data + 11);

			const int idx = FindBossIndex(bossKey);
			if (idx >= 0)
			{
				m_boss_defeated[idx] = true;
			}

			m_toast.active = true;
			m_toast.boss_key = bossKey;
			m_toast.points_gained = ptsGained;
			m_toast.defeated_count = defeatedCount;
			m_toast.total_bosses = totalBosses;
			m_toast.shown_at_ms = now_ms;
			return true;
		}

		if (data[3] == kSubCodeReset && size >= 9)
		{
			const LegacyUpgradeResult res = static_cast<LegacyUpgradeResult>(data[4]);
			m_available_points = ReadU16LE(data + 5);
			m_reset_count = ReadU16LE(data + 7);
			m_last_result = res;
			m_pending_node_id = 0;
			if (res == LegacyUpgradeResult::Ok)
			{
				std::memset(m_node_ranks, 0, sizeof(m_node_ranks));
				m_spent_points = 0;
			}
			return true;
		}

		return false;
	}

	void LegacyTreeStore::BuildSyncRequest(uint8_t out[5])
	{
		out[0] = 0xC1;
		out[1] = 5;
		out[2] = kHeadCode;
		out[3] = kSubCodeSync;
		out[4] = kCatalogVersion;
	}

	void LegacyTreeStore::BuildUpgradeRequest(uint16_t node_id, uint8_t expected_rank, uint8_t out[7])
	{
		out[0] = 0xC1;
		out[1] = 7;
		out[2] = kHeadCode;
		out[3] = kSubCodeUpgrade;
		WriteU16LE(out + 4, node_id);
		out[6] = expected_rank;
	}

	void LegacyTreeStore::BuildResetRequest(uint8_t out[5])
	{
		out[0] = 0xC1;
		out[1] = 5;
		out[2] = kHeadCode;
		out[3] = kSubCodeReset;
		out[4] = 0x5A; // confirm token
	}

	LegacyTreeStore& GetLegacyTreeStore()
	{
		static LegacyTreeStore instance;
		return instance;
	}
} // namespace legacy_tree
} // namespace platform

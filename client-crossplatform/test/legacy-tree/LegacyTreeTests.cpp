#include "Platform/LegacyTree/LegacyTreeStore.h"
#include "Platform/LegacyTree/LegacyTreeVisualFx.h"

#include <cstdio>
#include <cstring>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void ExpectTrue(bool cond, const char* msg)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::printf("FAIL: %s\n", msg);
		}
	}

	void ExpectEqInt(int actual, int expected, const char* msg)
	{
		++g_checks;
		if (actual != expected)
		{
			++g_failures;
			std::printf("FAIL: %s (expected=%d actual=%d)\n", msg, expected, actual);
		}
	}
} // namespace

int main()
{
	using namespace platform::legacy_tree;

	// Catalog sanity
	int totalPts = 0;
	for (int i = 0; i < kBossCount; ++i) totalPts += kBossCatalog[i].reward_points;
	ExpectEqInt(totalPts, 24, "Boss catalog total points == 24");
	ExpectEqInt(CalculateResetZenCost(0), 1000000, "First reset cost == 1M");
	ExpectEqInt(CalculateResetZenCost(20), 10000000, "Reset cost capped at 10M");

	// Request builders
	{
		uint8_t req[7];
		LegacyTreeStore::BuildSyncRequest(req);
		ExpectTrue(req[0] == 0xC1 && req[1] == 5 && req[2] == 0xF3 && req[3] == 0xE3, "Sync request layout");
		LegacyTreeStore::BuildUpgradeRequest(101, 1, req);
		ExpectTrue(req[0] == 0xC1 && req[1] == 7 && req[4] == 101 && req[6] == 1, "Upgrade request layout");
	}

	// Snapshot parsing + node states
	LegacyTreeStore store;
	{
		uint8_t snap[14 + 3 + 4];
		std::memset(snap, 0, sizeof(snap));
		snap[0] = 0xC2;
		snap[1] = 0;
		snap[2] = static_cast<uint8_t>(sizeof(snap));
		snap[3] = 0xF3;
		snap[4] = 0xE3;
		snap[5] = kCatalogVersion;
		snap[6] = 4; // avail = 4
		snap[8] = 2; // spent = 2
		snap[10] = 0;
		snap[12] = 1; // 1 node
		snap[13] = 1; // 1 boss
		snap[14] = 101; snap[15] = 0; snap[16] = 2; // node 101 rank 2
		snap[17] = 101; snap[18] = 0; snap[19] = 1; snap[20] = 1; // boss 101 defeated
		ExpectTrue(store.HandlePacket(snap, sizeof(snap), 1000), "Snapshot parsed");
		ExpectTrue(store.IsSynced(), "Store synced");
		ExpectEqInt(store.GetAvailablePoints(), 4, "Avail points == 4");
		ExpectEqInt(store.GetNodeRank(101), 2, "Node 101 rank == 2");
		ExpectTrue(store.IsBossDefeated(101), "Boss 101 defeated");
		ExpectTrue(store.GetNodeVisualState(101) == LegacyNodeVisualState::Invested, "Node 101 Invested");
		ExpectTrue(store.GetNodeVisualState(103) == LegacyNodeVisualState::Available, "Node 103 unlocked by 101>=2");
		ExpectTrue(store.GetNodeVisualState(105) == LegacyNodeVisualState::Locked, "Node 105 still Locked");
	}

	// Upgrade response
	{
		store.MarkUpgradePending(101, 2000);
		ExpectTrue(store.HasPendingRequest(2500), "Pending active within 3s");
		ExpectTrue(!store.HasPendingRequest(6000), "Pending expires after 3s");
		uint8_t resp[12] = { 0xC1, 12, 0xF3, 0xE4, 0, 101, 0, 3, 3, 0, 3, 0 };
		ExpectTrue(store.HandlePacket(resp, sizeof(resp), 2100), "Upgrade resp parsed");
		ExpectTrue(!store.HasPendingRequest(2100), "Pending cleared");
		ExpectTrue(store.GetNodeVisualState(101) == LegacyNodeVisualState::Maxed, "Node 101 Maxed at rank 3");
		ExpectEqInt(static_cast<int>(store.GetUnlockFxSeq()), 1, "FX seq incremented");
	}

	// Boss reward toast
	{
		uint8_t notify[13] = { 0xC1, 13, 0xF3, 0xE5, 102, 0, 1, 4, 0, 2, 0, 14, 0 };
		ExpectTrue(store.HandlePacket(notify, sizeof(notify), 5000), "Boss notify parsed");
		ExpectTrue(store.GetToast().active, "Toast active");
		ExpectTrue(store.IsBossDefeated(102), "Boss 102 defeated");
		store.ClearExpiredToast(9000, 4500);
		ExpectTrue(store.GetToast().active, "Toast still active at 4s");
		store.ClearExpiredToast(9600, 4500);
		ExpectTrue(!store.GetToast().active, "Toast cleared after 4.5s");
	}

	// Visual FX fixed pool
	{
		LegacyTreeVisualFx fx;
		fx.EmitUnlockBurst(100.f, 100.f, 1.f, 0.8f, 0.2f, 0);
		ExpectEqInt(fx.GetActiveCount(), 0, "FX Off spawns 0 particles");
		fx.EmitUnlockBurst(100.f, 100.f, 1.f, 0.8f, 0.2f, 1);
		ExpectEqInt(fx.GetActiveCount(), 8, "FX Low spawns capped 8 particles");
		for (int t = 0; t < 7; ++t) fx.Update(0.1f);
		ExpectEqInt(fx.GetActiveCount(), 0, "FX particles expire after 0.7s");
	}

	// Reset response
	{
		uint8_t rst[9] = { 0xC1, 9, 0xF3, 0xE6, 0, 4, 0, 1, 0 };
		ExpectTrue(store.HandlePacket(rst, sizeof(rst), 10000), "Reset resp parsed");
		ExpectEqInt(store.GetNodeRank(101), 0, "Node 101 reset to 0");
		ExpectEqInt(store.GetResetCount(), 1, "Reset count == 1");
	}

	if (g_failures == 0)
	{
		std::printf("LegacyTreeTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("LegacyTreeTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}

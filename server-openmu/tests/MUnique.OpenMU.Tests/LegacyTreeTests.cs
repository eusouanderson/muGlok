// <copyright file="LegacyTreeTests.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Tests;

using MUnique.OpenMU.AttributeSystem;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.LegacyTree;
using MUnique.OpenMU.GameServer.RemoteView.Character;

/// <summary>
/// Unit tests for the Legacy of Power tree catalogs, codec, service, power-ups, and packets.
/// </summary>
[TestFixture]
public class LegacyTreeTests
{
    /// <summary>Validates that catalogs have unique IDs, valid DAG prereqs, and expected total budget.</summary>
    [Test]
    public void CatalogIntegrityAndBudget()
    {
        Assert.That(LegacyBossCatalog.All.Select(b => b.BossKey).Distinct().Count(), Is.EqualTo(LegacyBossCatalog.All.Count));
        Assert.That(LegacyBossCatalog.All.Select(b => b.MonsterNumber).Distinct().Count(), Is.EqualTo(LegacyBossCatalog.All.Count));
        Assert.That(LegacyBossCatalog.All.Sum(b => b.RewardPoints), Is.EqualTo(24));

        Assert.That(LegacyTreeCatalog.All.Count, Is.EqualTo(30));
        Assert.That(LegacyTreeCatalog.All.Select(n => n.NodeId).Distinct().Count(), Is.EqualTo(30));

        foreach (var node in LegacyTreeCatalog.All)
        {
            Assert.That(node.MaxRank, Is.GreaterThan(0));
            Assert.That(node.CostPerRank, Is.GreaterThan(0));
            Assert.That(node.Bonuses.Length, Is.GreaterThan(0));
            if (node.PrereqNodeA != 0)
            {
                Assert.That(LegacyTreeCatalog.TryGetNode(node.PrereqNodeA, out var parentA), Is.True);
                Assert.That(parentA!.Tier, Is.LessThan(node.Tier));
            }

            if (node.PrereqNodeB != 0)
            {
                Assert.That(LegacyTreeCatalog.TryGetNode(node.PrereqNodeB, out var parentB), Is.True);
                Assert.That(parentB!.Tier, Is.LessThan(node.Tier));
            }
        }
    }

    /// <summary>Validates deterministic binary codec roundtrip and corruption safety.</summary>
    [Test]
    public void StateCodecRoundTripAndCorruptionSafety()
    {
        var state = new LegacyCharacterState { AvailablePoints = 5, ResetCount = 2 };
        state.DefeatedBosses[101] = new LegacyBossKillRecord(101, 25, 2, 1, 1700000000);
        state.NodeRanks[101] = 2;

        var encoded = LegacyTreeStateCodec.Encode(state);
        var decoded = LegacyTreeStateCodec.Decode(encoded);
        Assert.That(decoded.AvailablePoints, Is.EqualTo(5));
        Assert.That(decoded.ResetCount, Is.EqualTo(2));
        Assert.That(decoded.DefeatedBosses.ContainsKey(101), Is.True);
        Assert.That(decoded.NodeRanks[101], Is.EqualTo(2));

        Assert.That(LegacyTreeStateCodec.Decode(null).DefeatedBosses, Is.Empty);
        Assert.That(LegacyTreeStateCodec.Decode([1, 2, 3]).NodeRanks, Is.Empty);
        encoded[0] = 0xFF;
        Assert.That(LegacyTreeStateCodec.Decode(encoded).DefeatedBosses, Is.Empty);
    }

    /// <summary>Validates first-kill reward uniqueness, upgrade prereqs/mismatch, and reset refund.</summary>
    [Test]
    public void BossKillIdempotencyAndNodeUpgradeFlow()
    {
        var character = new Character();
        var iceQueen = LegacyBossCatalog.All.First(b => b.BossKey == 101);
        var kundun = LegacyBossCatalog.All.First(b => b.BossKey == 502);

        Assert.That(LegacyTreeService.TryGrantBossKill(character, iceQueen, 2, out var p1, out var s1), Is.True);
        Assert.That(p1, Is.EqualTo(1));
        Assert.That(s1.AvailablePoints, Is.EqualTo(1));

        // Duplicate kill must NOT grant points again.
        Assert.That(LegacyTreeService.TryGrantBossKill(character, iceQueen, 2, out var pDup, out var sDup), Is.False);
        Assert.That(pDup, Is.EqualTo(0));
        Assert.That(sDup.AvailablePoints, Is.EqualTo(1));

        // Grant Kundun (+3 pts -> total 4).
        Assert.That(LegacyTreeService.TryGrantBossKill(character, kundun, 36, out var p2, out var s2), Is.True);
        Assert.That(p2, Is.EqualTo(3));
        Assert.That(s2.AvailablePoints, Is.EqualTo(4));

        // Tier 2 node 103 requires 101 >= 2.
        Assert.That(LegacyTreeService.TryUpgradeNode(character, 103, 0, out var resPre, out _, out _), Is.False);
        Assert.That(resPre, Is.EqualTo(LegacyUpgradeResult.PrerequisiteNotMet));

        // Wrong expected rank rejected.
        Assert.That(LegacyTreeService.TryUpgradeNode(character, 101, 1, out var resMis, out _, out _), Is.False);
        Assert.That(resMis, Is.EqualTo(LegacyUpgradeResult.RankMismatch));

        // Valid upgrades: 101 -> 1, 101 -> 2, then 103 -> 1.
        Assert.That(LegacyTreeService.TryUpgradeNode(character, 101, 0, out var r1, out var nr1, out _), Is.True);
        Assert.That(r1, Is.EqualTo(LegacyUpgradeResult.Ok));
        Assert.That(nr1, Is.EqualTo(1));
        Assert.That(LegacyTreeService.TryUpgradeNode(character, 101, 1, out _, out var nr2, out _), Is.True);
        Assert.That(nr2, Is.EqualTo(2));
        Assert.That(LegacyTreeService.TryUpgradeNode(character, 103, 0, out _, out var nr3, out var sAfter), Is.True);
        Assert.That(nr3, Is.EqualTo(1));
        Assert.That(sAfter.AvailablePoints, Is.EqualTo(1));
        Assert.That(sAfter.CalculateSpentPoints(), Is.EqualTo(3));

        // Reset refunds all 4 points when Zen is sufficient.
        Assert.That(LegacyTreeService.TryResetTree(character, 100, out var costLow, out _, out _), Is.False);
        Assert.That(costLow, Is.EqualTo(1_000_000));
        Assert.That(LegacyTreeService.TryResetTree(character, 2_000_000, out _, out var rReset, out var sReset), Is.True);
        Assert.That(rReset, Is.EqualTo(LegacyUpgradeResult.Ok));
        Assert.That(sReset.AvailablePoints, Is.EqualTo(4));
        Assert.That(sReset.ResetCount, Is.EqualTo(1));
        Assert.That(sReset.NodeRanks, Is.Empty);
    }

    /// <summary>Validates that LegacyTreePowerUps applies and cleanly removes modifiers in AttributeSystem.</summary>
    [Test]
    public void PowerUpsApplyAndRemoveCleanly()
    {
        var character = new Character();
        var selupan = LegacyBossCatalog.All.First(b => b.BossKey == 501);
        LegacyTreeService.TryGrantBossKill(character, selupan, 58, out _, out _);
        LegacyTreeService.TryUpgradeNode(character, 401, 0, out _, out _, out _); // +4 AttackSpeedAny

        var attrs = new AttributeSystem([], [], []);
        attrs.GetOrCreateAttribute(Stats.AttackSpeedAny);
        var powerUps = new LegacyTreePowerUps();
        powerUps.Apply(character, attrs);
        Assert.That(attrs[Stats.AttackSpeedAny], Is.EqualTo(4f));

        powerUps.Remove();
        Assert.That(attrs[Stats.AttackSpeedAny], Is.EqualTo(0f));
    }

    /// <summary>Validates byte-level packet encoding for 0xF3 0xE3..0xE6.</summary>
    [Test]
    public void PacketSerializationLayout()
    {
        var state = new LegacyCharacterState { AvailablePoints = 3, ResetCount = 1 };
        state.NodeRanks[101] = 2;
        state.DefeatedBosses[101] = new LegacyBossKillRecord(101, 25, 2, 1, 1);

        var snap = new byte[256];
        var snapLen = LegacyTreePacketExtensions.WriteSnapshotPacket(snap, state);
        Assert.That(snap[0], Is.EqualTo(0xC2));
        Assert.That(snap[3], Is.EqualTo(0xF3));
        Assert.That(snap[4], Is.EqualTo(0xE3));
        Assert.That(snapLen, Is.EqualTo(14 + 3 + (LegacyBossCatalog.All.Count * 4)));

        var upg = new byte[12];
        Assert.That(LegacyTreePacketExtensions.WriteUpgradeResponsePacket(upg, LegacyUpgradeResult.Ok, 101, 2, 3, 2), Is.EqualTo(12));
        Assert.That(upg[2], Is.EqualTo(0xF3));
        Assert.That(upg[3], Is.EqualTo(0xE4));

        var boss = new byte[13];
        Assert.That(LegacyTreePacketExtensions.WriteBossRewardPacket(boss, 101, 1, 3, 1, 14), Is.EqualTo(13));
        Assert.That(boss[2], Is.EqualTo(0xF3));
        Assert.That(boss[3], Is.EqualTo(0xE5));

        var rst = new byte[9];
        Assert.That(LegacyTreePacketExtensions.WriteResetResponsePacket(rst, LegacyUpgradeResult.Ok, 4, 1), Is.EqualTo(9));
        Assert.That(rst[2], Is.EqualTo(0xF3));
        Assert.That(rst[3], Is.EqualTo(0xE6));
    }
}

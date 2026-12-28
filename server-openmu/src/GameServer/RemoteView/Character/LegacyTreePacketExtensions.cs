// <copyright file="LegacyTreePacketExtensions.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameServer.RemoteView.Character;

using System.Buffers.Binary;
using MUnique.OpenMU.GameLogic.LegacyTree;
using MUnique.OpenMU.Network;

/// <summary>
/// Binary packet writers and async senders for the Legacy of Power tree (<c>0xF3 0xE3..0xE6</c>).
/// </summary>
public static class LegacyTreePacketExtensions
{
    /// <summary>Head code shared with character packets and <c>0xF3 0xE2</c> MonsterHealth.</summary>
    public const byte HeadCode = 0xF3;

    /// <summary>Sub code for snapshot sync (<c>0xC2 0xF3 0xE3</c>).</summary>
    public const byte SubCodeSync = 0xE3;

    /// <summary>Sub code for node upgrade (<c>0xC1 0xF3 0xE4</c>).</summary>
    public const byte SubCodeUpgrade = 0xE4;

    /// <summary>Sub code for boss reward notification (<c>0xC1 0xF3 0xE5</c>).</summary>
    public const byte SubCodeBossReward = 0xE5;

    /// <summary>Sub code for tree reset (<c>0xC1 0xF3 0xE6</c>).</summary>
    public const byte SubCodeReset = 0xE6;

    /// <summary>Writes the <c>0xC2 0xF3 0xE3</c> snapshot packet into <paramref name="span"/> and returns bytes written.</summary>
    public static int WriteSnapshotPacket(Span<byte> span, LegacyCharacterState state)
    {
        var nodes = state.NodeRanks.Where(kv => kv.Value > 0).OrderBy(kv => kv.Key).Take(200).ToList();
        var bosses = LegacyBossCatalog.All;
        var spent = state.CalculateSpentPoints();
        var totalLength = 14 + (nodes.Count * 3) + (bosses.Count * 4);

        span[0] = 0xC2;
        span[1] = (byte)((totalLength >> 8) & 0xFF);
        span[2] = (byte)(totalLength & 0xFF);
        span[3] = HeadCode;
        span[4] = SubCodeSync;
        span[5] = LegacyTreeCatalog.CatalogVersion;
        BinaryPrimitives.WriteUInt16LittleEndian(span[6..8], state.AvailablePoints);
        BinaryPrimitives.WriteUInt16LittleEndian(span[8..10], spent);
        BinaryPrimitives.WriteUInt16LittleEndian(span[10..12], state.ResetCount);
        span[12] = (byte)nodes.Count;
        span[13] = (byte)bosses.Count;

        var offset = 14;
        foreach (var (nodeId, rank) in nodes)
        {
            BinaryPrimitives.WriteUInt16LittleEndian(span.Slice(offset, 2), nodeId);
            span[offset + 2] = rank;
            offset += 3;
        }

        foreach (var boss in bosses)
        {
            BinaryPrimitives.WriteUInt16LittleEndian(span.Slice(offset, 2), boss.BossKey);
            span[offset + 2] = state.DefeatedBosses.ContainsKey(boss.BossKey) ? (byte)1 : (byte)0;
            span[offset + 3] = boss.RewardPoints;
            offset += 4;
        }

        return totalLength;
    }

    /// <summary>Writes the <c>0xC1 12 0xF3 0xE4</c> upgrade response packet.</summary>
    public static int WriteUpgradeResponsePacket(Span<byte> span, LegacyUpgradeResult result, ushort nodeId, byte newRank, ushort availablePoints, ushort spentPoints)
    {
        const int length = 12;
        span[0] = 0xC1;
        span[1] = length;
        span[2] = HeadCode;
        span[3] = SubCodeUpgrade;
        span[4] = (byte)result;
        BinaryPrimitives.WriteUInt16LittleEndian(span[5..7], nodeId);
        span[7] = newRank;
        BinaryPrimitives.WriteUInt16LittleEndian(span[8..10], availablePoints);
        BinaryPrimitives.WriteUInt16LittleEndian(span[10..12], spentPoints);
        return length;
    }

    /// <summary>Writes the <c>0xC1 13 0xF3 0xE5</c> boss reward notification packet.</summary>
    public static int WriteBossRewardPacket(Span<byte> span, ushort bossKey, byte pointsGained, ushort newAvailablePoints, ushort defeatedCount, ushort totalBosses)
    {
        const int length = 13;
        span[0] = 0xC1;
        span[1] = length;
        span[2] = HeadCode;
        span[3] = SubCodeBossReward;
        BinaryPrimitives.WriteUInt16LittleEndian(span[4..6], bossKey);
        span[6] = pointsGained;
        BinaryPrimitives.WriteUInt16LittleEndian(span[7..9], newAvailablePoints);
        BinaryPrimitives.WriteUInt16LittleEndian(span[9..11], defeatedCount);
        BinaryPrimitives.WriteUInt16LittleEndian(span[11..13], totalBosses);
        return length;
    }

    /// <summary>Writes the <c>0xC1 09 0xF3 0xE6</c> reset response packet.</summary>
    public static int WriteResetResponsePacket(Span<byte> span, LegacyUpgradeResult result, ushort availablePoints, ushort resetCount)
    {
        const int length = 9;
        span[0] = 0xC1;
        span[1] = length;
        span[2] = HeadCode;
        span[3] = SubCodeReset;
        span[4] = (byte)result;
        BinaryPrimitives.WriteUInt16LittleEndian(span[5..7], availablePoints);
        BinaryPrimitives.WriteUInt16LittleEndian(span[7..9], resetCount);
        return length;
    }

    /// <summary>Sends the snapshot packet asynchronously.</summary>
    public static async ValueTask SendLegacyTreeSnapshotPacketAsync(this IConnection? connection, LegacyCharacterState state)
    {
        if (connection is null)
        {
            return;
        }

        var maxLen = 14 + (state.NodeRanks.Count * 3) + (LegacyBossCatalog.All.Count * 4);
        int Write()
        {
            var span = connection.Output.GetSpan(maxLen);
            return WriteSnapshotPacket(span, state);
        }

        await connection.SendAsync(Write).ConfigureAwait(false);
    }

    /// <summary>Sends the upgrade response packet asynchronously.</summary>
    public static async ValueTask SendLegacyTreeUpgradePacketAsync(this IConnection? connection, LegacyUpgradeResult result, ushort nodeId, byte newRank, ushort availablePoints, ushort spentPoints)
    {
        if (connection is null)
        {
            return;
        }

        int Write()
        {
            var span = connection.Output.GetSpan(12);
            return WriteUpgradeResponsePacket(span, result, nodeId, newRank, availablePoints, spentPoints);
        }

        await connection.SendAsync(Write).ConfigureAwait(false);
    }

    /// <summary>Sends the boss reward notification packet asynchronously.</summary>
    public static async ValueTask SendLegacyTreeBossRewardPacketAsync(this IConnection? connection, ushort bossKey, byte pointsGained, ushort newAvailablePoints, ushort defeatedCount, ushort totalBosses)
    {
        if (connection is null)
        {
            return;
        }

        int Write()
        {
            var span = connection.Output.GetSpan(13);
            return WriteBossRewardPacket(span, bossKey, pointsGained, newAvailablePoints, defeatedCount, totalBosses);
        }

        await connection.SendAsync(Write).ConfigureAwait(false);
    }

    /// <summary>Sends the reset response packet asynchronously.</summary>
    public static async ValueTask SendLegacyTreeResetPacketAsync(this IConnection? connection, LegacyUpgradeResult result, ushort availablePoints, ushort resetCount)
    {
        if (connection is null)
        {
            return;
        }

        int Write()
        {
            var span = connection.Output.GetSpan(9);
            return WriteResetResponsePacket(span, result, availablePoints, resetCount);
        }

        await connection.SendAsync(Write).ConfigureAwait(false);
    }
}

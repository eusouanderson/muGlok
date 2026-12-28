// <copyright file="LegacyTreeStateCodec.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.LegacyTree;

using System.Buffers.Binary;

/// <summary>
/// Deterministic little-endian binary codec (<c>"MGLT"</c> v1) for <see cref="Character.LegacyTreeState"/>.
/// </summary>
public static class LegacyTreeStateCodec
{
    private const uint Magic = 0x544C474Du; // "MGLT" little-endian
    private const byte FormatVersion = 1;
    private const int HeaderSize = 13; // magic(4) + ver(1) + avail(2) + resets(2) + bossCount(2) + nodeCount(2)
    private const int BossRecordSize = 15; // bossKey(2) + monsterNum(2) + mapNum(2) + pts(1) + unix(8)
    private const int NodeRecordSize = 3; // nodeId(2) + rank(1)
    private const int MaxEntries = 2048;

    /// <summary>
    /// Serializes <paramref name="state"/> into a compact byte array.
    /// </summary>
    public static byte[] Encode(LegacyCharacterState state)
    {
        var bossCount = state.DefeatedBosses.Count;
        var nodeCount = state.NodeRanks.Count;
        var buffer = new byte[HeaderSize + (bossCount * BossRecordSize) + (nodeCount * NodeRecordSize)];
        var span = buffer.AsSpan();

        BinaryPrimitives.WriteUInt32LittleEndian(span[0..4], Magic);
        span[4] = FormatVersion;
        BinaryPrimitives.WriteUInt16LittleEndian(span[5..7], state.AvailablePoints);
        BinaryPrimitives.WriteUInt16LittleEndian(span[7..9], state.ResetCount);
        BinaryPrimitives.WriteUInt16LittleEndian(span[9..11], (ushort)bossCount);
        BinaryPrimitives.WriteUInt16LittleEndian(span[11..13], (ushort)nodeCount);

        var offset = HeaderSize;
        foreach (var record in state.DefeatedBosses.Values.OrderBy(b => b.BossKey))
        {
            BinaryPrimitives.WriteUInt16LittleEndian(span.Slice(offset, 2), record.BossKey);
            BinaryPrimitives.WriteInt16LittleEndian(span.Slice(offset + 2, 2), record.MonsterNumber);
            BinaryPrimitives.WriteUInt16LittleEndian(span.Slice(offset + 4, 2), record.MapNumber);
            span[offset + 6] = record.PointsAwarded;
            BinaryPrimitives.WriteInt64LittleEndian(span.Slice(offset + 7, 8), record.DefeatedAtUnix);
            offset += BossRecordSize;
        }

        foreach (var (nodeId, rank) in state.NodeRanks.OrderBy(n => n.Key))
        {
            BinaryPrimitives.WriteUInt16LittleEndian(span.Slice(offset, 2), nodeId);
            span[offset + 2] = rank;
            offset += NodeRecordSize;
        }

        return buffer;
    }

    /// <summary>
    /// Decodes <paramref name="data"/> into a <see cref="LegacyCharacterState"/>, returning an empty state if null or corrupted.
    /// </summary>
    public static LegacyCharacterState Decode(byte[]? data)
    {
        var state = new LegacyCharacterState();
        if (data is null || data.Length < HeaderSize)
        {
            return state;
        }

        var span = data.AsSpan();
        var magic = BinaryPrimitives.ReadUInt32LittleEndian(span[0..4]);
        var version = span[4];
        if (magic != Magic || version != FormatVersion)
        {
            return state;
        }

        var available = BinaryPrimitives.ReadUInt16LittleEndian(span[5..7]);
        var resets = BinaryPrimitives.ReadUInt16LittleEndian(span[7..9]);
        var bossCount = BinaryPrimitives.ReadUInt16LittleEndian(span[9..11]);
        var nodeCount = BinaryPrimitives.ReadUInt16LittleEndian(span[11..13]);
        if (bossCount > MaxEntries || nodeCount > MaxEntries)
        {
            return state;
        }

        var expectedLength = HeaderSize + (bossCount * BossRecordSize) + (nodeCount * NodeRecordSize);
        if (data.Length < expectedLength)
        {
            return state;
        }

        state.AvailablePoints = available;
        state.ResetCount = resets;

        var offset = HeaderSize;
        for (var i = 0; i < bossCount; i++)
        {
            var bossKey = BinaryPrimitives.ReadUInt16LittleEndian(span.Slice(offset, 2));
            var monsterNum = BinaryPrimitives.ReadInt16LittleEndian(span.Slice(offset + 2, 2));
            var mapNum = BinaryPrimitives.ReadUInt16LittleEndian(span.Slice(offset + 4, 2));
            var pts = span[offset + 6];
            var unix = BinaryPrimitives.ReadInt64LittleEndian(span.Slice(offset + 7, 8));
            state.DefeatedBosses[bossKey] = new LegacyBossKillRecord(bossKey, monsterNum, mapNum, pts, unix);
            offset += BossRecordSize;
        }

        for (var i = 0; i < nodeCount; i++)
        {
            var nodeId = BinaryPrimitives.ReadUInt16LittleEndian(span.Slice(offset, 2));
            var rank = span[offset + 2];
            if (rank > 0)
            {
                state.NodeRanks[nodeId] = rank;
            }

            offset += NodeRecordSize;
        }

        return state;
    }
}

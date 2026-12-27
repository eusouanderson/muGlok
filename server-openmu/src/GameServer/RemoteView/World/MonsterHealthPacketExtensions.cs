// <copyright file="MonsterHealthPacketExtensions.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameServer.RemoteView.World;

using System;
using System.Buffers.Binary;
using System.Threading.Tasks;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.NPC;
using MUnique.OpenMU.Network;

/// <summary>
/// Sends server-authoritative monster health and level updates (custom packet <c>0xC1 18 0xF3 0xE2</c>)
/// shared by both Windows and Android MuGlok clients.
/// </summary>
public static class MonsterHealthPacketExtensions
{
    /// <summary>
    /// Total packet length in bytes.
    /// </summary>
    public const int PacketLength = 18;

    /// <summary>
    /// Head code for the monster health update packet.
    /// </summary>
    public const byte HeadCode = 0xF3;

    /// <summary>
    /// Sub code for the monster health update packet.
    /// </summary>
    public const byte SubCode = 0xE2;

    /// <summary>
    /// Writes a little-endian <c>0xC1 18 0xF3 0xE2</c> monster health packet into <paramref name="span"/>.
    /// </summary>
    /// <param name="span">Destination buffer of at least <see cref="PacketLength"/> bytes.</param>
    /// <param name="id">Masked object key (0..0x7FFF).</param>
    /// <param name="level">Monster level.</param>
    /// <param name="currentHp">Current monster HP.</param>
    /// <param name="maxHp">Maximum monster HP (clamped to at least 1).</param>
    public static void WriteMonsterHealthPacket(
        Span<byte> span,
        ushort id,
        ushort level,
        uint currentHp,
        uint maxHp)
    {
        var safeMax = maxHp == 0 ? 1u : maxHp;
        var safeCur = currentHp > safeMax ? safeMax : currentHp;

        span[0] = 0xC1;
        span[1] = PacketLength;
        span[2] = HeadCode;
        span[3] = SubCode;
        BinaryPrimitives.WriteUInt16LittleEndian(span[4..6], (ushort)(id & 0x7FFF));
        BinaryPrimitives.WriteUInt16LittleEndian(span[6..8], level);
        BinaryPrimitives.WriteUInt32LittleEndian(span[8..12], safeCur);
        BinaryPrimitives.WriteUInt32LittleEndian(span[12..16], safeMax);
        BinaryPrimitives.WriteUInt16LittleEndian(span[16..18], 0);
    }

    /// <summary>
    /// Sends the current HP and level of <paramref name="npc"/> to <paramref name="connection"/>.
    /// </summary>
    /// <param name="connection">Target client connection.</param>
    /// <param name="npc">Attackable NPC / monster.</param>
    /// <returns>A <see cref="ValueTask"/> representing the asynchronous send operation.</returns>
    public static async ValueTask SendMonsterHealthAsync(this IConnection? connection, AttackableNpcBase npc)
    {
        if (connection is null || npc is null)
        {
            return;
        }

        var id = (ushort)(npc.Id & 0x7FFF);
        var rawLevel = (int)(npc.Attributes?[Stats.Level] ?? 0);
        var level = (ushort)Math.Clamp(rawLevel, 0, ushort.MaxValue);
        var currentHp = (uint)Math.Max(0, npc.Health);
        var rawMaxHp = npc.SpawnArea?.MaximumHealthOverride ?? (int)(npc.Attributes?[Stats.MaximumHealth] ?? 1);
        var maxHp = (uint)Math.Max(1, rawMaxHp);

        int Write()
        {
            var span = connection.Output.GetSpan(PacketLength)[..PacketLength];
            WriteMonsterHealthPacket(span, id, level, currentHp, maxHp);
            return PacketLength;
        }

        await connection.SendAsync(Write).ConfigureAwait(false);
    }
}

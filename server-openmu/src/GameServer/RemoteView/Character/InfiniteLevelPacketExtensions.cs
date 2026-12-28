// <copyright file="InfiniteLevelPacketExtensions.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameServer.RemoteView.Character;

using System.Buffers.Binary;
using MUnique.OpenMU.GameLogic;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.Network;

/// <summary>
/// Binary packet writer and async sender for authoritative infinite cumulative level sync (<c>0xC1 0x3C 0xF3 0xE7</c>).
/// </summary>
public static class InfiniteLevelPacketExtensions
{
    /// <summary>Head code shared with character packets and <c>0xF3 0xE2..0xE6</c>.</summary>
    public const byte HeadCode = 0xF3;

    /// <summary>Sub code for infinite level sync (<c>0xC1 0x3C 0xF3 0xE7</c>).</summary>
    public const byte SubCodeSync = 0xE7;

    /// <summary>Fixed byte length of the sync packet (<c>60</c> = <c>0x3C</c>).</summary>
    public const int PacketLength = 60;

    /// <summary>Bit flag indicating infinite cumulative leveling is active on the server.</summary>
    public const uint FlagInfiniteEnabled = 1u;

    /// <summary>Bit flag indicating the character is a 3rd-class / master class.</summary>
    public const uint FlagMasterClass = 2u;

    /// <summary>Clamps an integer value into <see cref="ushort"/> range without wrapping.</summary>
    public static ushort ClampToUInt16(int value) => (ushort)Math.Clamp(value, 0, ushort.MaxValue);

    /// <summary>Clamps a level value into <c>[1, ushort.MaxValue]</c> without wrapping.</summary>
    public static ushort ClampLevelToUInt16(float value) => (ushort)Math.Clamp((int)value, 1, ushort.MaxValue);

    /// <summary>
    /// Writes the 60-byte <c>0xC1 0x3C 0xF3 0xE7</c> sync packet into <paramref name="span"/>.
    /// </summary>
    public static int WriteSyncPacket(
        Span<byte> span,
        uint level,
        uint levelUpPoints,
        ulong expInLevel,
        ulong expNeededInLevel,
        uint strength,
        uint agility,
        uint vitality,
        uint energy,
        uint leadership,
        uint maxHealth,
        uint maxMana,
        uint flags)
    {
        span[0] = 0xC1;
        span[1] = PacketLength;
        span[2] = HeadCode;
        span[3] = SubCodeSync;
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(4, 4), level);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(8, 4), levelUpPoints);
        BinaryPrimitives.WriteUInt64LittleEndian(span.Slice(12, 8), expInLevel);
        BinaryPrimitives.WriteUInt64LittleEndian(span.Slice(20, 8), expNeededInLevel);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(28, 4), strength);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(32, 4), agility);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(36, 4), vitality);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(40, 4), energy);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(44, 4), leadership);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(48, 4), maxHealth);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(52, 4), maxMana);
        BinaryPrimitives.WriteUInt32LittleEndian(span.Slice(56, 4), flags);
        return PacketLength;
    }

    /// <summary>
    /// Sends the authoritative infinite progression snapshot for <paramref name="player"/>.
    /// </summary>
    public static async ValueTask SendInfiniteLevelSyncAsync(this RemotePlayer player)
    {
        var connection = player.Connection;
        var selectedCharacter = player.SelectedCharacter;
        var attributes = player.Attributes;
        if (connection is null || selectedCharacter is null || attributes is null)
        {
            return;
        }

        var level = Math.Max(1, (int)attributes[Stats.Level]);
        var (expInLevel, expNeededInLevel) = InfiniteLevelCurve.GetLevelProgress(
            player.GameContext.ExperienceTable,
            level,
            selectedCharacter.Experience);

        var flags = FlagInfiniteEnabled
                    | (selectedCharacter.CharacterClass?.IsMasterClass == true ? FlagMasterClass : 0u);

        int Write()
        {
            var span = connection.Output.GetSpan(PacketLength)[..PacketLength];
            return WriteSyncPacket(
                span,
                (uint)level,
                (uint)Math.Max(0, selectedCharacter.LevelUpPoints),
                expInLevel,
                expNeededInLevel,
                (uint)Math.Max(0, (int)attributes[Stats.BaseStrength]),
                (uint)Math.Max(0, (int)attributes[Stats.BaseAgility]),
                (uint)Math.Max(0, (int)attributes[Stats.BaseVitality]),
                (uint)Math.Max(0, (int)attributes[Stats.BaseEnergy]),
                (uint)Math.Max(0, (int)attributes[Stats.BaseLeadership]),
                (uint)Math.Max(0, (int)attributes[Stats.MaximumHealth]),
                (uint)Math.Max(0, (int)attributes[Stats.MaximumMana]),
                flags);
        }

        await connection.SendAsync(Write).ConfigureAwait(false);
    }
}

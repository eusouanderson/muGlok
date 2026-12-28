// <copyright file="LegacyTreeUpgradeNodePacketHandlerPlugIn.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameServer.MessageHandler.Character;

using System.Buffers.Binary;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using MUnique.OpenMU.GameLogic;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.LegacyTree;
using MUnique.OpenMU.GameLogic.Views.Character;
using MUnique.OpenMU.GameServer.RemoteView;
using MUnique.OpenMU.GameServer.RemoteView.Character;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// Handles <c>C→S 0xC1 07 0xF3 0xE4</c> node upgrade requests for the Legacy of Power tree.
/// </summary>
[PlugIn]
[Display(Name = "Legacy Tree Upgrade Handler", Description = "Validates and applies Legacy of Power node upgrades authoritatively.")]
[Guid("6C82F4D1-47A9-4E53-9D14-33B8E2C12044")]
[BelongsToGroup(CharacterGroupHandlerPlugIn.GroupKey)]
internal sealed class LegacyTreeUpgradeNodePacketHandlerPlugIn : ISubPacketHandlerPlugIn
{
    private static readonly ConditionalWeakTable<Player, RateBox> RateLimits = new();
    private static readonly TimeSpan MinInterval = TimeSpan.FromMilliseconds(200);

    /// <inheritdoc />
    public bool IsEncryptionExpected => false;

    /// <inheritdoc />
    public byte Key => LegacyTreePacketExtensions.SubCodeUpgrade;

    /// <inheritdoc />
    public async ValueTask HandlePacketAsync(Player player, Memory<byte> packet)
    {
        if (packet.Length < 7 || player.SelectedCharacter is not { } character)
        {
            return;
        }

        var span = packet.Span;
        var nodeId = BinaryPrimitives.ReadUInt16LittleEndian(span[4..6]);
        var expectedRank = span[6];

        var now = DateTime.UtcNow;
        var box = RateLimits.GetValue(player, _ => new RateBox());
        if (now - box.LastUtc < MinInterval)
        {
            var cur = LegacyTreeService.LoadState(character);
            await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
                v.SendLegacyTreeUpgradeResultAsync(LegacyUpgradeResult.RateLimited, nodeId, 0, cur.AvailablePoints, cur.CalculateSpentPoints())).ConfigureAwait(false);
            return;
        }

        box.LastUtc = now;

        if (!player.IsAlive || player.OpenedNpc is not null || player.TradingPartner is not null)
        {
            var cur = LegacyTreeService.LoadState(character);
            await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
                v.SendLegacyTreeUpgradeResultAsync(LegacyUpgradeResult.InvalidState, nodeId, 0, cur.AvailablePoints, cur.CalculateSpentPoints())).ConfigureAwait(false);
            return;
        }

        var ok = LegacyTreeService.TryUpgradeNode(character, nodeId, expectedRank, out var result, out var newRank, out var updatedState);
        if (ok)
        {
            player.RefreshLegacyTreePowerUps();
            try
            {
                await player.PersistenceContext.SaveChangesAsync().ConfigureAwait(false);
            }
            catch
            {
                // In-memory state remains authoritative in transient errors.
            }

            if (player.Attributes is { } attrs)
            {
                await player.InvokeViewPlugInAsync<IUpdateStatsPlugIn>(v => v.UpdateStatsAsync(Stats.MaximumHealth, attrs[Stats.MaximumHealth])).ConfigureAwait(false);
                await player.InvokeViewPlugInAsync<IUpdateStatsPlugIn>(v => v.UpdateStatsAsync(Stats.CurrentHealth, attrs[Stats.CurrentHealth])).ConfigureAwait(false);
                await player.InvokeViewPlugInAsync<IUpdateStatsPlugIn>(v => v.UpdateStatsAsync(Stats.MaximumMana, attrs[Stats.MaximumMana])).ConfigureAwait(false);
                await player.InvokeViewPlugInAsync<IUpdateStatsPlugIn>(v => v.UpdateStatsAsync(Stats.CurrentMana, attrs[Stats.CurrentMana])).ConfigureAwait(false);
            }

            if (player is RemotePlayer remotePlayer)
            {
                await remotePlayer.SendInfiniteLevelSyncAsync().ConfigureAwait(false);
            }
        }

        await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
            v.SendLegacyTreeUpgradeResultAsync(result, nodeId, newRank, updatedState.AvailablePoints, updatedState.CalculateSpentPoints())).ConfigureAwait(false);
    }

    private sealed class RateBox
    {
        public DateTime LastUtc;
    }
}

// <copyright file="LegacyTreeResetPacketHandlerPlugIn.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameServer.MessageHandler.Character;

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
/// Handles <c>C→S 0xC1 05 0xF3 0xE6</c> tree reset requests for the Legacy of Power tree.
/// </summary>
[PlugIn]
[Display(Name = "Legacy Tree Reset Handler", Description = "Resets Legacy of Power node ranks for Zen and refunds all Power Points.")]
[Guid("8E93A5C4-71D2-4F66-A829-55D7F4E22046")]
[BelongsToGroup(CharacterGroupHandlerPlugIn.GroupKey)]
internal sealed class LegacyTreeResetPacketHandlerPlugIn : ISubPacketHandlerPlugIn
{
    private static readonly ConditionalWeakTable<Player, RateBox> RateLimits = new();
    private static readonly TimeSpan MinInterval = TimeSpan.FromMilliseconds(1000);

    /// <inheritdoc />
    public bool IsEncryptionExpected => false;

    /// <inheritdoc />
    public byte Key => LegacyTreePacketExtensions.SubCodeReset;

    /// <inheritdoc />
    public async ValueTask HandlePacketAsync(Player player, Memory<byte> packet)
    {
        if (packet.Length < 5 || player.SelectedCharacter is not { } character)
        {
            return;
        }

        var now = DateTime.UtcNow;
        var box = RateLimits.GetValue(player, _ => new RateBox());
        if (now - box.LastUtc < MinInterval)
        {
            var cur = LegacyTreeService.LoadState(character);
            await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
                v.SendLegacyTreeResetResultAsync(LegacyUpgradeResult.RateLimited, cur.AvailablePoints, cur.ResetCount)).ConfigureAwait(false);
            return;
        }

        box.LastUtc = now;

        if (!player.IsAlive || player.OpenedNpc is not null || player.TradingPartner is not null)
        {
            var cur = LegacyTreeService.LoadState(character);
            await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
                v.SendLegacyTreeResetResultAsync(LegacyUpgradeResult.InvalidState, cur.AvailablePoints, cur.ResetCount)).ConfigureAwait(false);
            return;
        }

        var currentZen = player.Money;
        if (!LegacyTreeService.TryResetTree(character, currentZen, out var zenCost, out var result, out var updatedState))
        {
            await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
                v.SendLegacyTreeResetResultAsync(result, updatedState.AvailablePoints, updatedState.ResetCount)).ConfigureAwait(false);
            return;
        }

        if (!player.TryRemoveMoney(zenCost))
        {
            // Should not happen since currentZen >= zenCost was verified; reload consistent snapshot.
            var cur = LegacyTreeService.LoadState(character);
            await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
                v.SendLegacyTreeResetResultAsync(LegacyUpgradeResult.InvalidState, cur.AvailablePoints, cur.ResetCount)).ConfigureAwait(false);
            return;
        }

        player.RefreshLegacyTreePowerUps();
        try
        {
            await player.PersistenceContext.SaveChangesAsync().ConfigureAwait(false);
        }
        catch
        {
            // Ignore transient persistence errors in demo mode.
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
        await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
            v.SendLegacyTreeResetResultAsync(LegacyUpgradeResult.Ok, updatedState.AvailablePoints, updatedState.ResetCount)).ConfigureAwait(false);
        await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
            v.SendLegacyTreeSnapshotAsync(updatedState)).ConfigureAwait(false);
    }

    private sealed class RateBox
    {
        public DateTime LastUtc;
    }
}

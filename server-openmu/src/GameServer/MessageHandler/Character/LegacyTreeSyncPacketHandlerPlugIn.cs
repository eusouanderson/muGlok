// <copyright file="LegacyTreeSyncPacketHandlerPlugIn.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameServer.MessageHandler.Character;

using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using MUnique.OpenMU.GameLogic;
using MUnique.OpenMU.GameLogic.LegacyTree;
using MUnique.OpenMU.GameLogic.Views.Character;
using MUnique.OpenMU.GameServer.RemoteView.Character;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// Handles <c>C→S 0xC1 05 0xF3 0xE3</c> sync requests for the Legacy of Power tree.
/// </summary>
[PlugIn]
[Display(Name = "Legacy Tree Sync Handler", Description = "Responds to Legacy of Power snapshot sync requests.")]
[Guid("4A71E3B2-95C1-4B28-B3F7-11E9C4A22043")]
[BelongsToGroup(CharacterGroupHandlerPlugIn.GroupKey)]
internal sealed class LegacyTreeSyncPacketHandlerPlugIn : ISubPacketHandlerPlugIn
{
    private static readonly ConditionalWeakTable<Player, RateBox> RateLimits = new();
    private static readonly TimeSpan MinInterval = TimeSpan.FromMilliseconds(1000);

    /// <inheritdoc />
    public bool IsEncryptionExpected => false;

    /// <inheritdoc />
    public byte Key => LegacyTreePacketExtensions.SubCodeSync;

    /// <inheritdoc />
    public async ValueTask HandlePacketAsync(Player player, Memory<byte> packet)
    {
        if (player.SelectedCharacter is not { } character)
        {
            return;
        }

        var now = DateTime.UtcNow;
        var box = RateLimits.GetValue(player, _ => new RateBox());
        if (now - box.LastUtc < MinInterval)
        {
            return;
        }

        box.LastUtc = now;
        var state = LegacyTreeService.LoadState(character);
        await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v => v.SendLegacyTreeSnapshotAsync(state)).ConfigureAwait(false);
    }

    private sealed class RateBox
    {
        public DateTime LastUtc;
    }
}

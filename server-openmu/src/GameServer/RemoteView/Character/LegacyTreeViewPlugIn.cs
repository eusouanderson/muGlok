// <copyright file="LegacyTreeViewPlugIn.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameServer.RemoteView.Character;

using System.Runtime.InteropServices;
using MUnique.OpenMU.GameLogic.LegacyTree;
using MUnique.OpenMU.GameLogic.Views.Character;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// Sends Legacy of Power tree state and events to the connected client (<c>0xF3 0xE3..0xE6</c>).
/// </summary>
[PlugIn]
[Display(Name = "Legacy Tree View PlugIn", Description = "Sends Legacy of Power tree snapshots, upgrades, resets, and boss rewards.")]
[Guid("2F8D6A4E-19B3-4D72-8C55-7A91E0B42042")]
public class LegacyTreeViewPlugIn : ILegacyTreeViewPlugIn
{
    private readonly RemotePlayer _player;

    /// <summary>Initializes a new instance of the <see cref="LegacyTreeViewPlugIn"/> class.</summary>
    public LegacyTreeViewPlugIn(RemotePlayer player) => this._player = player;

    /// <inheritdoc />
    public ValueTask SendLegacyTreeSnapshotAsync(LegacyCharacterState state) =>
        this._player.Connection.SendLegacyTreeSnapshotPacketAsync(state);

    /// <inheritdoc />
    public ValueTask SendLegacyTreeUpgradeResultAsync(LegacyUpgradeResult result, ushort nodeId, byte newRank, ushort availablePoints, ushort spentPoints) =>
        this._player.Connection.SendLegacyTreeUpgradePacketAsync(result, nodeId, newRank, availablePoints, spentPoints);

    /// <inheritdoc />
    public ValueTask SendLegacyTreeBossRewardAsync(ushort bossKey, byte pointsGained, ushort newAvailablePoints, ushort defeatedCount, ushort totalBosses) =>
        this._player.Connection.SendLegacyTreeBossRewardPacketAsync(bossKey, pointsGained, newAvailablePoints, defeatedCount, totalBosses);

    /// <inheritdoc />
    public ValueTask SendLegacyTreeResetResultAsync(LegacyUpgradeResult result, ushort availablePoints, ushort resetCount) =>
        this._player.Connection.SendLegacyTreeResetPacketAsync(result, availablePoints, resetCount);
}

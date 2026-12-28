// <copyright file="ILegacyTreeViewPlugIn.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.Views.Character;

using MUnique.OpenMU.GameLogic.LegacyTree;

/// <summary>
/// View plugin sending server-authoritative Legacy of Power tree state and events to the client.
/// </summary>
public interface ILegacyTreeViewPlugIn : IViewPlugIn
{
    /// <summary>Sends the full snapshot (<c>0xC2 0xF3 0xE3</c>) to the client.</summary>
    ValueTask SendLegacyTreeSnapshotAsync(LegacyCharacterState state);

    /// <summary>Sends the result of a node upgrade request (<c>0xC1 0xF3 0xE4</c>).</summary>
    ValueTask SendLegacyTreeUpgradeResultAsync(LegacyUpgradeResult result, ushort nodeId, byte newRank, ushort availablePoints, ushort spentPoints);

    /// <summary>Sends a boss reward notification (<c>0xC1 0xF3 0xE5</c>).</summary>
    ValueTask SendLegacyTreeBossRewardAsync(ushort bossKey, byte pointsGained, ushort newAvailablePoints, ushort defeatedCount, ushort totalBosses);

    /// <summary>Sends the result of a tree reset request (<c>0xC1 0xF3 0xE6</c>).</summary>
    ValueTask SendLegacyTreeResetResultAsync(LegacyUpgradeResult result, ushort availablePoints, ushort resetCount);
}

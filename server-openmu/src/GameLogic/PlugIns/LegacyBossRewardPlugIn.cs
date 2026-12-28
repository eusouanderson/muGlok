// <copyright file="LegacyBossRewardPlugIn.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.PlugIns;

using System.Runtime.InteropServices;
using MUnique.OpenMU.GameLogic.LegacyTree;
using MUnique.OpenMU.GameLogic.NPC;
using MUnique.OpenMU.GameLogic.Views;
using MUnique.OpenMU.GameLogic.Views.Character;
using MUnique.OpenMU.Interfaces;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// Awards unique Legacy Power Points when a registered Legacy boss is defeated for the first time by a character.
/// </summary>
[PlugIn]
[Display(Name = "Legacy Boss Reward PlugIn", Description = "Tracks participation and grants Legacy of Power points on first boss defeat.")]
[Guid("7D4B9E2A-61C3-4F85-9A12-3E5B8C7D1042")]
public sealed class LegacyBossRewardPlugIn : IAttackableGotHitPlugIn, IAttackableGotKilledPlugIn
{
    /// <inheritdoc />
    public void AttackableGotHit(IAttackable attackable, IAttacker attacker, HitInfo hitInfo)
    {
        if (attackable is not AttackableNpcBase npc || attacker is not Player player)
        {
            return;
        }

        if (!LegacyBossCatalog.BossMonsterNumbers.Contains(npc.Definition.Number))
        {
            return;
        }

        var totalDamage = hitInfo.HealthDamage + hitInfo.ShieldDamage;
        LegacyBossEncounterTracker.RecordHit(npc, player, totalDamage);
    }

    /// <inheritdoc />
    public async ValueTask AttackableGotKilledAsync(IAttackable killed, IAttacker? killer)
    {
        if (killed is not AttackableNpcBase npc)
        {
            return;
        }

        if (!LegacyBossCatalog.TryGetByMonsterNumber(npc.Definition.Number, out var boss) || boss is null)
        {
            return;
        }

        var mapNumber = npc.CurrentMap?.Definition.Number is { } num ? (ushort)num : boss.MapNumber;
        var eligiblePlayers = LegacyBossEncounterTracker.ResolveEligiblePlayers(npc, killer);
        var totalBosses = (ushort)LegacyBossCatalog.All.Count;

        foreach (var player in eligiblePlayers)
        {
            if (player.SelectedCharacter is not { } character)
            {
                continue;
            }

            if (!LegacyTreeService.TryGrantBossKill(character, boss, mapNumber, out var pointsAwarded, out var updatedState))
            {
                continue;
            }

            try
            {
                await player.PersistenceContext.SaveChangesAsync().ConfigureAwait(false);
            }
            catch
            {
                // Keep in-memory state consistent even if transient persistence error occurs.
            }

            await player.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
                v.SendLegacyTreeBossRewardAsync(
                    boss.BossKey,
                    pointsAwarded,
                    updatedState.AvailablePoints,
                    (ushort)updatedState.DefeatedBosses.Count,
                    totalBosses)).ConfigureAwait(false);

            await player.InvokeViewPlugInAsync<IShowMessagePlugIn>(v =>
                v.ShowMessageAsync(
                    $"[Legado] +{pointsAwarded} Ponto(s) de Poder por derrotar {boss.Name}! (Tecla T)",
                    MessageType.GoldenCenter)).ConfigureAwait(false);
        }
    }
}

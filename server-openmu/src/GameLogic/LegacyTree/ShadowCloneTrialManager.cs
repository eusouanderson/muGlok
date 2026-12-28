// <copyright file="ShadowCloneTrialManager.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.LegacyTree;

using System.Collections.Concurrent;
using MUnique.OpenMU.GameLogic.Views;
using MUnique.OpenMU.GameLogic.Views.Character;
using MUnique.OpenMU.Interfaces;
using MUnique.OpenMU.Pathfinding;

/// <summary>
/// Manages active Legacy of Power Shadow Clone Trials (1 active clone per character).
/// Only the owner can damage their clone, zero PK penalties apply, and only defeating
/// the clone atomically awards the boss's Power Points.
/// </summary>
public static class ShadowCloneTrialManager
{
    private static readonly ConcurrentDictionary<Guid, ShadowClonePlayer> ActiveTrials = new();

    /// <summary>Gets or sets the trial timeout duration (defaults to 3 minutes).</summary>
    public static TimeSpan DefaultTrialDuration { get; set; } = TimeSpan.FromMinutes(3);

    /// <summary>Returns whether a character currently has an active Shadow Clone Trial.</summary>
    public static bool HasActiveTrial(Guid characterId) => ActiveTrials.ContainsKey(characterId);

    /// <summary>
    /// Ensures strictly a 1v1 mirror duel: only the clone's owner (or their summon) may damage it.
    /// </summary>
    public static bool CanAttackShadowClone(IAttacker attacker, ShadowClonePlayer clone)
    {
        var attackerPlayer = attacker as Player ?? (attacker as IPlayerSurrogate)?.Owner;
        var attackerId = attackerPlayer?.SelectedCharacter?.Id ?? Guid.Empty;
        return clone.OwnerCharacterId != Guid.Empty && attackerId == clone.OwnerCharacterId;
    }

    /// <summary>
    /// Searches concentric rings around <paramref name="center"/> for a walkable non-safezone tile.
    /// </summary>
    public static bool TryFindCombatSpawnPoint(GameMap map, Point center, out Point spawnPoint)
    {
        for (var radius = 2; radius <= 8; radius++)
        {
            for (var dx = -radius; dx <= radius; dx++)
            {
                for (var dy = -radius; dy <= radius; dy++)
                {
                    if (Math.Max(Math.Abs(dx), Math.Abs(dy)) != radius)
                    {
                        continue;
                    }

                    var x = center.X + dx;
                    var y = center.Y + dy;
                    if (x is < 1 or >= 255 || y is < 1 or >= 255)
                    {
                        continue;
                    }

                    if (map.Terrain.WalkMap[x, y] && !map.Terrain.SafezoneMap[x, y])
                    {
                        spawnPoint = new Point((byte)x, (byte)y);
                        return true;
                    }
                }
            }
        }

        spawnPoint = default;
        return false;
    }

    /// <summary>
    /// Starts a Shadow Clone Trial for <paramref name="owner"/> upon defeating <paramref name="boss"/>.
    /// </summary>
    public static async ValueTask<bool> TryStartTrialAsync(Player owner, LegacyBossDefinition boss, ushort mapNumber)
    {
        if (owner.SelectedCharacter is not { } character
            || owner.CurrentMap is not { } map
            || !owner.IsAlive)
        {
            return false;
        }

        if (LegacyTreeService.LoadState(character).DefeatedBosses.ContainsKey(boss.BossKey))
        {
            return false;
        }

        if (ActiveTrials.ContainsKey(character.Id))
        {
            await owner.InvokeViewPlugInAsync<IShowMessagePlugIn>(v =>
                v.ShowMessageAsync("[Provação da Sombra] Derrote sua Sombra ativa primeiro!", MessageType.GoldenCenter)).ConfigureAwait(false);
            return false;
        }

        if (!TryFindCombatSpawnPoint(map, owner.Position, out var spawnPoint))
        {
            await owner.InvokeViewPlugInAsync<IShowMessagePlugIn>(v =>
                v.ShowMessageAsync("[Provação da Sombra] Sem área de combate livre. Afaste-se da zona segura e derrote o chefe novamente.", MessageType.BlueNormal)).ConfigureAwait(false);
            return false;
        }

        var clone = new ShadowClonePlayer(owner.GameContext, owner, boss, mapNumber);
        if (!ActiveTrials.TryAdd(character.Id, clone))
        {
            return false;
        }

        var spawned = await clone.SpawnAsync(spawnPoint, DefaultTrialDuration).ConfigureAwait(false);
        if (!spawned)
        {
            ActiveTrials.TryRemove(character.Id, out _);
            return false;
        }

        await owner.InvokeViewPlugInAsync<IShowMessagePlugIn>(v =>
            v.ShowMessageAsync(
                $"[Provação da Sombra] Sua Sombra despertou ({boss.Name})! Vença a si mesmo em {(int)DefaultTrialDuration.TotalMinutes} min por +{boss.RewardPoints} Ponto(s)!",
                MessageType.GoldenCenter)).ConfigureAwait(false);
        return true;
    }

    /// <summary>
    /// Resolves a defeated Shadow Clone: grants Power Points atomically ONLY if defeated by its owner.
    /// </summary>
    public static async ValueTask HandleCloneKilledAsync(ShadowClonePlayer clone, IAttacker? killer)
    {
        if (!ActiveTrials.TryRemove(clone.OwnerCharacterId, out _))
        {
            clone.TrialResolved = true;
            return;
        }

        clone.TrialResolved = true;
        var owner = clone.Owner;
        if (killer is not null && CanAttackShadowClone(killer, clone) && owner.SelectedCharacter is { } character)
        {
            if (LegacyTreeService.TryGrantBossKill(character, clone.TrialBoss, clone.TrialMapNumber, out var pointsAwarded, out var updatedState))
            {
                try
                {
                    await owner.PersistenceContext.SaveChangesAsync().ConfigureAwait(false);
                }
                catch
                {
                    // Keep in-memory state consistent on transient persistence error.
                }

                await owner.InvokeViewPlugInAsync<ILegacyTreeViewPlugIn>(v =>
                    v.SendLegacyTreeBossRewardAsync(
                        clone.TrialBoss.BossKey,
                        pointsAwarded,
                        updatedState.AvailablePoints,
                        (ushort)updatedState.DefeatedBosses.Count,
                        (ushort)LegacyBossCatalog.All.Count)).ConfigureAwait(false);

                await owner.InvokeViewPlugInAsync<IShowMessagePlugIn>(v =>
                    v.ShowMessageAsync(
                        $"[Legado] Você derrotou sua própria Sombra! +{pointsAwarded} Ponto(s) de Poder ({clone.TrialBoss.Name})! (Tecla T)",
                        MessageType.GoldenCenter)).ConfigureAwait(false);
            }
        }

        _ = Task.Run(async () =>
        {
            try
            {
                await Task.Delay(1500).ConfigureAwait(false);
                await clone.DespawnAsync().ConfigureAwait(false);
            }
            catch
            {
                // Ignore cleanup errors.
            }
        });
    }

    /// <summary>
    /// Cancels an active trial without granting or locking the boss reward so the player may retry.
    /// </summary>
    public static async ValueTask HandleOwnerFailedAsync(Player owner, string reason)
    {
        if (owner.SelectedCharacter is not { } character)
        {
            return;
        }

        if (!ActiveTrials.TryRemove(character.Id, out var clone))
        {
            return;
        }

        clone.TrialResolved = true;
        try
        {
            await owner.InvokeViewPlugInAsync<IShowMessagePlugIn>(v =>
                v.ShowMessageAsync(
                    $"[Provação da Sombra] Desafio encerrado ({reason}). Derrote {clone.TrialBoss.Name} novamente para tentar outra vez.",
                    MessageType.BlueNormal)).ConfigureAwait(false);
        }
        catch
        {
            // Owner may already be disconnected.
        }

        await clone.DespawnAsync().ConfigureAwait(false);
    }

    /// <summary>
    /// Test helper: registers a clone directly into the active trial table.
    /// </summary>
    internal static bool RegisterForTest(ShadowClonePlayer clone) => ActiveTrials.TryAdd(clone.OwnerCharacterId, clone);

    /// <summary>
    /// Test helper: removes any active trial entry for <paramref name="characterId"/>.
    /// </summary>
    internal static void ClearForTest(Guid characterId) => ActiveTrials.TryRemove(characterId, out _);
}

// <copyright file="LegacyBossEncounterTracker.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.LegacyTree;

using System.Runtime.CompilerServices;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.NPC;

/// <summary>
/// Tracks recent player damage against live Legacy bosses with zero overhead on normal monsters.
/// </summary>
public static class LegacyBossEncounterTracker
{
    /// <summary>Minimum fraction of a boss's maximum HP required to earn credit outside the killer's party.</summary>
    public const double MinDamageFractionForCredit = 0.05;

    /// <summary>Maximum age of a hit to count as active participation.</summary>
    public static readonly TimeSpan ParticipationWindow = TimeSpan.FromSeconds(120);

    /// <summary>Maximum tile distance for party members on the same map to share boss credit.</summary>
    public const int MaxPartyDistanceTiles = 25;

    private static readonly ConditionalWeakTable<AttackableNpcBase, BossDamageLedger> Ledgers = new();

    /// <summary>
    /// Records a hit on <paramref name="npc"/> if and only if its monster number is in <see cref="LegacyBossCatalog"/>.
    /// </summary>
    public static void RecordHit(AttackableNpcBase npc, Player attacker, uint damage)
    {
        if (damage == 0 || attacker.SelectedCharacter is not { } character)
        {
            return;
        }

        if (!LegacyBossCatalog.BossMonsterNumbers.Contains(npc.Definition.Number))
        {
            return;
        }

        var ledger = Ledgers.GetValue(npc, _ => new BossDamageLedger());
        ledger.AddDamage(character.Id, damage, DateTime.UtcNow);
    }

    /// <summary>
    /// Collects the eligible online players for a killed Legacy boss and clears its ledger.
    /// </summary>
    public static List<Player> ResolveEligiblePlayers(AttackableNpcBase npc, IAttacker? killer)
    {
        var eligible = new Dictionary<Guid, Player>();
        var currentMap = npc.CurrentMap;
        if (currentMap is null)
        {
            Ledgers.Remove(npc);
            return new List<Player>();
        }

        var killerPlayer = killer as Player;
        if (killerPlayer?.SelectedCharacter is { } killerChar && killerPlayer.CurrentMap == currentMap)
        {
            eligible[killerChar.Id] = killerPlayer;

            if (killerPlayer.Party is { } party)
            {
                foreach (var member in party.PartyList)
                {
                    if (member is Player mp
                        && mp.SelectedCharacter is { } mc
                        && mp.CurrentMap == currentMap
                        && Math.Max(Math.Abs(mp.Position.X - npc.Position.X), Math.Abs(mp.Position.Y - npc.Position.Y)) <= MaxPartyDistanceTiles)
                    {
                        eligible[mc.Id] = mp;
                    }
                }
            }
        }

        if (Ledgers.TryGetValue(npc, out var ledger))
        {
            var rawMaxHp = npc.SpawnArea?.MaximumHealthOverride ?? (int)(npc.Attributes?[Stats.MaximumHealth] ?? 1);
            var minDamage = Math.Max(1L, (long)(Math.Max(1, rawMaxHp) * MinDamageFractionForCredit));
            var qualifyingIds = ledger.GetQualifyingCharacterIds(minDamage, DateTime.UtcNow - ParticipationWindow);
            if (qualifyingIds.Count > 0)
            {
                foreach (var playerInMap in currentMap.GetPlayers())
                {
                    if (playerInMap.SelectedCharacter is { } ch && qualifyingIds.Contains(ch.Id))
                    {
                        eligible[ch.Id] = playerInMap;
                    }
                }
            }

            Ledgers.Remove(npc);
        }

        return eligible.Values.ToList();
    }

    private sealed class BossDamageLedger
    {
        private readonly object _sync = new();
        private readonly Dictionary<Guid, (long TotalDamage, DateTime LastHitUtc)> _entries = new();

        public void AddDamage(Guid characterId, uint damage, DateTime utcNow)
        {
            lock (this._sync)
            {
                if (this._entries.TryGetValue(characterId, out var cur))
                {
                    this._entries[characterId] = (cur.TotalDamage + damage, utcNow);
                }
                else
                {
                    this._entries[characterId] = (damage, utcNow);
                }
            }
        }

        public HashSet<Guid> GetQualifyingCharacterIds(long minDamage, DateTime cutoffUtc)
        {
            var result = new HashSet<Guid>();
            lock (this._sync)
            {
                foreach (var (charId, entry) in this._entries)
                {
                    if (entry.TotalDamage >= minDamage && entry.LastHitUtc >= cutoffUtc)
                    {
                        result.Add(charId);
                    }
                }
            }

            return result;
        }
    }
}

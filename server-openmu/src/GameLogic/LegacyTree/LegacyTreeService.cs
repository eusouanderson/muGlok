// <copyright file="LegacyTreeService.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.LegacyTree;

using System.Runtime.CompilerServices;
using MUnique.OpenMU.DataModel.Entities;

/// <summary>
/// Server-authoritative service managing atomic Legacy of Power progression, boss rewards, upgrades, and resets.
/// </summary>
public static class LegacyTreeService
{
    /// <summary>Base Zen cost for the first reset.</summary>
    public const int BaseResetZenCost = 1_000_000;

    /// <summary>Maximum Zen cost cap for repeated resets.</summary>
    public const int MaxResetZenCost = 10_000_000;

    private static readonly ConditionalWeakTable<Character, object> CharacterLocks = new();

    private static object GetLock(Character character) => CharacterLocks.GetValue(character, _ => new object());

    /// <summary>Computes the Zen cost required for the next tree reset.</summary>
    public static int CalculateResetZenCost(ushort resetCount)
    {
        var cost = (long)BaseResetZenCost * (resetCount + 1);
        return (int)Math.Min(cost, MaxResetZenCost);
    }

    /// <summary>
    /// Decodes the character's persisted Legacy Tree state and enforces the points invariant.
    /// </summary>
    public static LegacyCharacterState LoadState(Character character)
    {
        lock (GetLock(character))
        {
            return LoadStateUnsafe(character);
        }
    }

    /// <summary>
    /// Atomically grants Power Points for the first valid defeat of <paramref name="boss"/> by <paramref name="character"/>.
    /// Returns <see langword="false"/> if this boss was already claimed by this character.
    /// </summary>
    public static bool TryGrantBossKill(
        Character character,
        LegacyBossDefinition boss,
        ushort mapNumber,
        out byte pointsAwarded,
        out LegacyCharacterState updatedState)
    {
        lock (GetLock(character))
        {
            var state = LoadStateUnsafe(character);
            if (state.DefeatedBosses.ContainsKey(boss.BossKey))
            {
                pointsAwarded = 0;
                updatedState = state.Clone();
                return false;
            }

            pointsAwarded = boss.RewardPoints;
            var record = new LegacyBossKillRecord(
                boss.BossKey,
                boss.MonsterNumber,
                mapNumber,
                boss.RewardPoints,
                DateTimeOffset.UtcNow.ToUnixTimeSeconds());
            state.DefeatedBosses[boss.BossKey] = record;
            state.AvailablePoints = (ushort)Math.Clamp(state.AvailablePoints + boss.RewardPoints, 0, ushort.MaxValue);
            character.LegacyTreeState = LegacyTreeStateCodec.Encode(state);
            updatedState = state.Clone();
            return true;
        }
    }

    /// <summary>
    /// Atomically validates and upgrades a single rank of <paramref name="nodeId"/>.
    /// </summary>
    public static bool TryUpgradeNode(
        Character character,
        ushort nodeId,
        byte expectedCurrentRank,
        out LegacyUpgradeResult result,
        out byte newRank,
        out LegacyCharacterState updatedState)
    {
        lock (GetLock(character))
        {
            var state = LoadStateUnsafe(character);
            updatedState = state.Clone();
            newRank = 0;

            if (!LegacyTreeCatalog.TryGetNode(nodeId, out var node) || node is null)
            {
                result = LegacyUpgradeResult.InvalidNode;
                return false;
            }

            if (character.CharacterClass is not null)
            {
                var baseClassIndex = character.CharacterClass.Number >> 2;
                if (baseClassIndex >= 0 && baseClassIndex < 16 && (node.AllowedClassMask & (1 << baseClassIndex)) == 0)
                {
                    result = LegacyUpgradeResult.ClassRestricted;
                    return false;
                }
            }

            var currentRank = state.NodeRanks.TryGetValue(nodeId, out var r) ? r : (byte)0;
            if (currentRank != expectedCurrentRank)
            {
                result = LegacyUpgradeResult.RankMismatch;
                newRank = currentRank;
                return false;
            }

            if (currentRank >= node.MaxRank)
            {
                result = LegacyUpgradeResult.MaxRankReached;
                newRank = currentRank;
                return false;
            }

            if (node.PrereqNodeA != 0)
            {
                var rankA = state.NodeRanks.TryGetValue(node.PrereqNodeA, out var ra) ? ra : (byte)0;
                if (rankA < node.PrereqRankA)
                {
                    result = LegacyUpgradeResult.PrerequisiteNotMet;
                    return false;
                }
            }

            if (node.PrereqNodeB != 0)
            {
                var rankB = state.NodeRanks.TryGetValue(node.PrereqNodeB, out var rb) ? rb : (byte)0;
                if (rankB < node.PrereqRankB)
                {
                    result = LegacyUpgradeResult.PrerequisiteNotMet;
                    return false;
                }
            }

            if (state.AvailablePoints < node.CostPerRank)
            {
                result = LegacyUpgradeResult.InsufficientPoints;
                return false;
            }

            state.AvailablePoints -= node.CostPerRank;
            newRank = (byte)(currentRank + 1);
            state.NodeRanks[nodeId] = newRank;
            character.LegacyTreeState = LegacyTreeStateCodec.Encode(state);

            result = LegacyUpgradeResult.Ok;
            updatedState = state.Clone();
            return true;
        }
    }

    /// <summary>
    /// Validates and resets all invested nodes, returning all earned Power Points to the available pool.
    /// Does not deduct Zen itself (caller must verify and deduct <paramref name="zenCost"/> atomically).
    /// </summary>
    public static bool TryResetTree(
        Character character,
        int currentZen,
        out int zenCost,
        out LegacyUpgradeResult result,
        out LegacyCharacterState updatedState)
    {
        lock (GetLock(character))
        {
            var state = LoadStateUnsafe(character);
            zenCost = CalculateResetZenCost(state.ResetCount);
            updatedState = state.Clone();

            if (state.NodeRanks.Count == 0)
            {
                result = LegacyUpgradeResult.InvalidState;
                return false;
            }

            if (currentZen < zenCost)
            {
                result = LegacyUpgradeResult.InvalidState;
                return false;
            }

            var earned = state.CalculateEarnedPoints();
            state.NodeRanks.Clear();
            state.AvailablePoints = earned;
            state.ResetCount = (ushort)Math.Min(state.ResetCount + 1, ushort.MaxValue);
            character.LegacyTreeState = LegacyTreeStateCodec.Encode(state);

            result = LegacyUpgradeResult.Ok;
            updatedState = state.Clone();
            return true;
        }
    }

    private static LegacyCharacterState LoadStateUnsafe(Character character)
    {
        var state = LegacyTreeStateCodec.Decode(character.LegacyTreeState);
        // Enforce conservation invariant: available + spent == earned.
        var earned = state.CalculateEarnedPoints();
        var spent = state.CalculateSpentPoints();
        if (spent > earned)
        {
            state.NodeRanks.Clear();
            state.AvailablePoints = earned;
            character.LegacyTreeState = LegacyTreeStateCodec.Encode(state);
        }
        else if (state.AvailablePoints + spent != earned)
        {
            state.AvailablePoints = (ushort)(earned - spent);
        }

        return state;
    }
}

// <copyright file="LegacyTreeModels.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.LegacyTree;

using MUnique.OpenMU.AttributeSystem;

/// <summary>
/// The six specialization branches of the Legacy of Power tree.
/// </summary>
public enum LegacyBranch : byte
{
    /// <summary>Physical damage, strength, critical damage, armor ignore.</summary>
    Strength = 0,

    /// <summary>Defense, evasion, damage reduction, shield.</summary>
    Protection = 1,

    /// <summary>Wizardry/curse damage, mana pool, efficiency.</summary>
    Energy = 2,

    /// <summary>Attack speed, hit rate, agility, critical &amp; double damage chances.</summary>
    Agility = 3,

    /// <summary>Maximum health, vitality, regeneration, sustain.</summary>
    Vitality = 4,

    /// <summary>Skill damage, experience, excellent chance, drop rate, final damage.</summary>
    Mastery = 5,
}

/// <summary>
/// Result codes returned by server-authoritative Legacy Tree operations.
/// </summary>
public enum LegacyUpgradeResult : byte
{
    /// <summary>The operation succeeded.</summary>
    Ok = 0,

    /// <summary>Not enough Legacy Power Points.</summary>
    InsufficientPoints = 1,

    /// <summary>Node is already at its maximum rank.</summary>
    MaxRankReached = 2,

    /// <summary>A required parent node does not meet the minimum rank.</summary>
    PrerequisiteNotMet = 3,

    /// <summary>The requested node ID does not exist in the catalog.</summary>
    InvalidNode = 4,

    /// <summary>The client's expected current rank did not match the server state.</summary>
    RankMismatch = 5,

    /// <summary>Request rejected due to rate limiting.</summary>
    RateLimited = 6,

    /// <summary>Character class is not allowed to unlock this node.</summary>
    ClassRestricted = 7,

    /// <summary>Character cannot modify the tree in the current state (dead, trading, insufficient Zen).</summary>
    InvalidState = 8,
}

/// <summary>
/// Static catalog definition for a Legacy boss that awards Power Points on first defeat.
/// </summary>
public sealed record LegacyBossDefinition(
    ushort BossKey,
    short MonsterNumber,
    ushort MapNumber,
    string Name,
    byte RewardPoints,
    byte Tier);

/// <summary>
/// A single stat modifier granted per rank of a Legacy Tree node.
/// </summary>
public sealed record LegacyNodeStatBonus(
    AttributeDefinition Stat,
    AggregateType AggregateType,
    float ValuePerRank);

/// <summary>
/// Static catalog definition for a passive node in the Legacy of Power tree.
/// </summary>
public sealed record LegacyNodeDefinition(
    ushort NodeId,
    LegacyBranch Branch,
    byte Tier,
    string Name,
    ushort PrereqNodeA,
    byte PrereqRankA,
    ushort PrereqNodeB,
    byte PrereqRankB,
    byte MaxRank,
    byte CostPerRank,
    ushort AllowedClassMask,
    LegacyNodeStatBonus[] Bonuses);

/// <summary>
/// Historical record of a unique boss defeat for a character.
/// </summary>
public sealed record LegacyBossKillRecord(
    ushort BossKey,
    short MonsterNumber,
    ushort MapNumber,
    byte PointsAwarded,
    long DefeatedAtUnix);

/// <summary>
/// Mutable decoded state of a character's Legacy of Power tree.
/// </summary>
public sealed class LegacyCharacterState
{
    /// <summary>Gets or sets the unspent Power Points available to allocate.</summary>
    public ushort AvailablePoints { get; set; }

    /// <summary>Gets or sets the number of times this character has reset the tree.</summary>
    public ushort ResetCount { get; set; }

    /// <summary>Gets the map of defeated boss keys to kill records.</summary>
    public Dictionary<ushort, LegacyBossKillRecord> DefeatedBosses { get; } = new();

    /// <summary>Gets the map of node IDs to invested ranks (1..MaxRank).</summary>
    public Dictionary<ushort, byte> NodeRanks { get; } = new();

    /// <summary>Gets the total Power Points currently spent on nodes.</summary>
    public ushort CalculateSpentPoints()
    {
        var spent = 0;
        foreach (var (nodeId, rank) in this.NodeRanks)
        {
            if (LegacyTreeCatalog.TryGetNode(nodeId, out var node) && node is not null)
            {
                spent += rank * node.CostPerRank;
            }
        }

        return (ushort)Math.Clamp(spent, 0, ushort.MaxValue);
    }

    /// <summary>Gets the total Power Points ever awarded from boss kills.</summary>
    public ushort CalculateEarnedPoints()
    {
        var earned = 0;
        foreach (var record in this.DefeatedBosses.Values)
        {
            earned += record.PointsAwarded;
        }

        return (ushort)Math.Clamp(earned, 0, ushort.MaxValue);
    }

    /// <summary>Creates a deep snapshot copy safe to return outside a lock.</summary>
    public LegacyCharacterState Clone()
    {
        var copy = new LegacyCharacterState
        {
            AvailablePoints = this.AvailablePoints,
            ResetCount = this.ResetCount,
        };
        foreach (var (k, v) in this.DefeatedBosses)
        {
            copy.DefeatedBosses[k] = v;
        }

        foreach (var (k, v) in this.NodeRanks)
        {
            copy.NodeRanks[k] = v;
        }

        return copy;
    }
}

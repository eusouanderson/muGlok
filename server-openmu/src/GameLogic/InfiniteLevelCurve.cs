// <copyright file="InfiniteLevelCurve.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic;

/// <summary>
/// Overflow-safe, strictly monotonic experience curve supporting infinite cumulative character leveling
/// beyond the classic Season 6 level 400 cap while keeping levels 1..400 identical to the base table.
/// </summary>
public static class InfiniteLevelCurve
{
    /// <summary>
    /// Classic Season 6 maximum level milestone (also the Master Class unlock threshold).
    /// </summary>
    public const int ClassicMaxLevel = 400;

    /// <summary>
    /// Highest safe integer level represented exactly in IEEE-754 <see cref="float"/> (<c>Stats.Level</c>).
    /// Exact integer precision holds up to <c>16,777,216</c>.
    /// </summary>
    public const int MaxSafeLevel = 16_000_000;

    /// <summary>
    /// Additional XP required per level step above the base table until <see cref="MaxDeltaPerLevel"/> is reached.
    /// </summary>
    public const long PostClassicDeltaStepPerLevel = 150_000L;

    /// <summary>
    /// Cap on the per-level XP increment so cumulative <see cref="long"/> experience remains practical and overflow-safe.
    /// </summary>
    public const long MaxDeltaPerLevel = 500_000_000L;

    /// <summary>
    /// Returns the total cumulative experience required to reach <paramref name="level"/>.
    /// </summary>
    /// <param name="baseExperienceTable">The precomputed base experience table (classic S6 levels 0..401).</param>
    /// <param name="level">The target level.</param>
    /// <returns>The cumulative experience threshold, saturated at <see cref="long.MaxValue"/>.</returns>
    public static long GetExperienceForLevel(long[] baseExperienceTable, int level)
    {
        if (level <= 0 || baseExperienceTable.Length == 0)
        {
            return 0;
        }

        if (level < baseExperienceTable.Length)
        {
            return baseExperienceTable[level];
        }

        var clampedLevel = Math.Min(level, MaxSafeLevel + 1);
        var anchorLevel = baseExperienceTable.Length - 1;
        var anchorExp = baseExperienceTable[anchorLevel];
        var baseDelta = anchorLevel > 0
            ? Math.Max(1_000_000L, baseExperienceTable[anchorLevel] - baseExperienceTable[anchorLevel - 1])
            : 70_000_000L;

        var steps = (long)(clampedLevel - anchorLevel);
        if (steps <= 0)
        {
            return anchorExp;
        }

        Int128 deltaSum;
        if (baseDelta >= MaxDeltaPerLevel)
        {
            deltaSum = (Int128)steps * baseDelta;
        }
        else
        {
            var rampCapSteps = (MaxDeltaPerLevel - baseDelta) / PostClassicDeltaStepPerLevel;
            var rampSteps = Math.Min(steps, rampCapSteps);
            var plateauSteps = steps - rampSteps;

            var rampSum = ((Int128)rampSteps * baseDelta)
                          + ((Int128)PostClassicDeltaStepPerLevel * rampSteps * (rampSteps + 1) / 2);
            var plateauSum = (Int128)plateauSteps * MaxDeltaPerLevel;
            deltaSum = rampSum + plateauSum;
        }

        var total = (Int128)anchorExp + deltaSum;
        if (total >= long.MaxValue)
        {
            return long.MaxValue;
        }

        return total <= 0 ? 0 : (long)total;
    }

    /// <summary>
    /// Computes the relative XP progress within <paramref name="currentLevel"/>.
    /// Using relative values avoids 32-bit/64-bit cumulative display overflow on the client.
    /// </summary>
    /// <param name="baseExperienceTable">The precomputed base experience table.</param>
    /// <param name="currentLevel">The character's current level.</param>
    /// <param name="currentTotalExperience">The character's total accumulated experience.</param>
    /// <returns>The XP earned within the current level and the XP required to complete it.</returns>
    public static (ulong ExpInLevel, ulong ExpNeededInLevel) GetLevelProgress(long[] baseExperienceTable, int currentLevel, long currentTotalExperience)
    {
        var safeLevel = Math.Max(1, currentLevel);
        var start = GetExperienceForLevel(baseExperienceTable, safeLevel);
        var next = GetExperienceForLevel(baseExperienceTable, safeLevel + 1);
        var needed = next > start ? next - start : 1L;
        var inLevel = Math.Clamp(currentTotalExperience - start, 0L, needed);
        return ((ulong)inLevel, (ulong)needed);
    }
}

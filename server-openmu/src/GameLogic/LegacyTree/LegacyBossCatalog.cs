// <copyright file="LegacyBossCatalog.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.LegacyTree;

using System.Collections.Frozen;

/// <summary>
/// Data-driven catalog of the 14 real Season 6 bosses that grant Legacy Power Points on first defeat.
/// </summary>
public static class LegacyBossCatalog
{
    /// <summary>Gets the catalog schema version.</summary>
    public const byte CatalogVersion = 1;

    /// <summary>Gets all configured Legacy bosses in display order (total = 24 Power Points).</summary>
    public static readonly IReadOnlyList<LegacyBossDefinition> All =
    [
        new(101, 25, 2, "Ice Queen", 1, 1),
        new(102, 18, 1, "Gorgon", 1, 1),
        new(103, 44, 0, "Red Dragon", 1, 1),
        new(104, 135, 0, "White Wizard", 1, 1),
        new(201, 38, 4, "Balrog", 1, 2),
        new(202, 49, 7, "Hydra", 1, 2),
        new(301, 59, 8, "Zaikan", 2, 3),
        new(302, 309, 33, "Hell Maine", 2, 3),
        new(303, 77, 10, "Dark Phoenix", 2, 3),
        new(401, 295, 31, "Erohim", 2, 4),
        new(402, 349, 34, "Balgass", 2, 4),
        new(403, 361, 39, "Nightmare", 2, 4),
        new(501, 459, 58, "Selupan", 3, 5),
        new(502, 275, 36, "Kundun", 3, 5),
    ];

    /// <summary>Gets the O(1) lookup set of monster numbers tracked for Legacy boss encounters.</summary>
    public static readonly FrozenSet<short> BossMonsterNumbers =
        All.Select(b => b.MonsterNumber).ToFrozenSet();

    private static readonly FrozenDictionary<short, LegacyBossDefinition> ByMonsterNumber =
        All.ToFrozenDictionary(b => b.MonsterNumber);

    private static readonly FrozenDictionary<ushort, LegacyBossDefinition> ByBossKey =
        All.ToFrozenDictionary(b => b.BossKey);

    /// <summary>Looks up a boss definition by monster number.</summary>
    public static bool TryGetByMonsterNumber(short monsterNumber, out LegacyBossDefinition? definition) =>
        ByMonsterNumber.TryGetValue(monsterNumber, out definition);

    /// <summary>Looks up a boss definition by stable boss key.</summary>
    public static bool TryGetByBossKey(ushort bossKey, out LegacyBossDefinition? definition) =>
        ByBossKey.TryGetValue(bossKey, out definition);
}

// <copyright file="Ferea.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// Map initialization for Ferea (Map 87 / World88).
/// </summary>
internal class Ferea : CustomStagingMapBase
{
    /// <summary>
    /// The Number of the Map.
    /// </summary>
    internal const byte Number = 87;

    private static readonly (short NpcNumber, byte X, byte Y, Direction Direction)[] Npcs =
    [
        (240, 145, 15, Direction.South),
        (253, 150, 15, Direction.SouthWest),
    ];

    private static readonly (short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)[] Spawns =
    [
        // Verified walkable & BFS-reachable 5x5 east corridor areas from safezone (144..152, 13..23) (Lv 131-148, 50 monsters)
        (557, 143, 25, 147, 29, 5),   // Sapi Queen
        (558, 147, 37, 151, 41, 5),   // Ice Napin
        (559, 143, 49, 147, 53, 5),   // Shadow Master
        (562, 143, 61, 147, 65, 5),   // Dark Mammoth
        (458, 147, 73, 151, 77, 5),   // Iron Knight
        (563, 143, 85, 147, 89, 5),   // Dark Giant
        (564, 143, 97, 147, 101, 5),  // Dark Coolutin
        (565, 143, 109, 147, 113, 5), // Dark Iron Knight
        (562, 143, 121, 147, 125, 5), // Dark Mammoth
        (565, 143, 133, 147, 137, 5), // Dark Iron Knight
    ];

    /// <summary>
    /// Initializes a new instance of the <see cref="Ferea"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    public Ferea(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <inheritdoc/>
    protected override byte MapNumber => Number;

    /// <inheritdoc/>
    protected override LocalizedString MapName => new("Ferea");

    /// <inheritdoc/>
    protected override byte SafezoneMapNumber => Number;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short NpcNumber, byte X, byte Y, Direction Direction)> NpcSpawnSpecs => Npcs;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)> MonsterSpawnSpecs => Spawns;
}

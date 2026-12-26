// <copyright file="CustomArena.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// Map initialization for Custom Arena (Map 92 / World93).
/// </summary>
internal class CustomArena : CustomStagingMapBase
{
    /// <summary>
    /// The Number of the Map.
    /// </summary>
    internal const byte Number = 92;

    private static readonly (short NpcNumber, byte X, byte Y, Direction Direction)[] Npcs =
    [
        (240, 61, 59, Direction.South),
        (253, 68, 59, Direction.SouthWest),
    ];

    private static readonly (short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)[] Spawns =
    [
        // Verified walkable & BFS-reachable 7x7 non-safezone areas (Lv 72-85, 64 monsters)
        (62, 9, 21, 15, 27, 4),    // Mutant
        (307, 39, 21, 45, 27, 4),  // Forest Orc
        (60, 69, 21, 75, 27, 4),   // Bloody Wolf
        (306, 114, 21, 120, 27, 4), // Death Rider
        (57, 27, 36, 33, 42, 4),   // Iron Wheel
        (351, 93, 36, 99, 42, 4),  // Splinter Wolf
        (58, 123, 36, 129, 42, 4), // Tantallos
        (353, 27, 54, 33, 60, 4),  // Satyros
        (62, 93, 54, 99, 60, 4),   // Mutant
        (307, 42, 69, 48, 75, 4),  // Forest Orc
        (60, 27, 72, 33, 78, 4),   // Bloody Wolf
        (306, 120, 81, 126, 87, 4), // Death Rider
        (57, 42, 87, 48, 93, 4),   // Iron Wheel
        (351, 63, 93, 69, 99, 4),  // Splinter Wolf
        (58, 108, 99, 114, 105, 4), // Tantallos
        (353, 24, 102, 30, 108, 4), // Satyros
    ];

    /// <summary>
    /// Initializes a new instance of the <see cref="CustomArena"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    public CustomArena(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <inheritdoc/>
    protected override byte MapNumber => Number;

    /// <inheritdoc/>
    protected override LocalizedString MapName => new("Custom Arena");

    /// <inheritdoc/>
    protected override byte SafezoneMapNumber => Number;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short NpcNumber, byte X, byte Y, Direction Direction)> NpcSpawnSpecs => Npcs;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)> MonsterSpawnSpecs => Spawns;
}

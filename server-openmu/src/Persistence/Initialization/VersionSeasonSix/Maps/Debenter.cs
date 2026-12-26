// <copyright file="Debenter.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// Map initialization for Debenter (Map 85 / World86).
/// </summary>
internal class Debenter : CustomStagingMapBase
{
    /// <summary>
    /// The Number of the Map.
    /// </summary>
    internal const byte Number = 85;

    private static readonly (short NpcNumber, byte X, byte Y, Direction Direction)[] Npcs =
    [
        (240, 231, 153, Direction.South),
        (253, 235, 153, Direction.SouthWest),
    ];

    private static readonly (short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)[] Spawns =
    [
        // Verified walkable & BFS-reachable 7x7 non-safezone areas (Lv 120-134, 80 monsters)
        (576, 33, 9, 39, 15, 5),     // Narcondra
        (314, 138, 15, 144, 21, 5),  // Scout Hero
        (315, 111, 33, 117, 39, 5),  // Werewolf Hero
        (555, 75, 54, 81, 60, 5),    // Gigantis Warrior
        (556, 177, 69, 183, 75, 5),  // Genocider Warrior
        (557, 84, 84, 90, 90, 5),    // Sapi Queen
        (316, 114, 99, 120, 105, 5), // Balram
        (317, 129, 111, 135, 117, 5), // Soram
        (576, 81, 120, 87, 126, 5),  // Narcondra
        (314, 189, 126, 195, 132, 5), // Scout Hero
        (315, 138, 144, 144, 150, 5), // Werewolf Hero
        (555, 36, 162, 42, 168, 5),  // Gigantis Warrior
        (556, 27, 177, 33, 183, 5),  // Genocider Warrior
        (557, 177, 186, 183, 192, 5), // Sapi Queen
        (316, 15, 198, 21, 204, 5),  // Balram
        (317, 177, 219, 183, 225, 5), // Soram
    ];

    /// <summary>
    /// Initializes a new instance of the <see cref="Debenter"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    public Debenter(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <inheritdoc/>
    protected override byte MapNumber => Number;

    /// <inheritdoc/>
    protected override LocalizedString MapName => new("Debenter");

    /// <inheritdoc/>
    protected override byte SafezoneMapNumber => Number;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short NpcNumber, byte X, byte Y, Direction Direction)> NpcSpawnSpecs => Npcs;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)> MonsterSpawnSpecs => Spawns;
}

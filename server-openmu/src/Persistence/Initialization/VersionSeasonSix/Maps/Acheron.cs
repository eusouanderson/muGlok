// <copyright file="Acheron.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// Map initialization for Acheron (Map 84 / World85).
/// </summary>
internal class Acheron : CustomStagingMapBase
{
    /// <summary>
    /// The Number of the Map.
    /// </summary>
    internal const byte Number = 84;

    private static readonly (short NpcNumber, byte X, byte Y, Direction Direction)[] Npcs =
    [
        (240, 119, 20, Direction.South),
        (253, 123, 20, Direction.SouthWest),
    ];

    private static readonly (short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)[] Spawns =
    [
        // Verified walkable & BFS-reachable 7x7 non-safezone areas (Lv 111-129, 80 monsters)
        (489, 9, 6, 15, 12, 5),     // Burning Lava Giant
        (490, 66, 9, 72, 15, 5),    // Ruthless Lava Giant
        (549, 84, 15, 90, 21, 5),   // Bloody Orc
        (550, 69, 36, 75, 42, 5),   // Bloody Death Rider
        (359, 237, 51, 243, 57, 5), // Twin Tale
        (552, 147, 57, 153, 63, 5), // Bloody Witch Queen
        (553, 60, 84, 66, 90, 5),   // Berserker Warrior
        (554, 30, 90, 36, 96, 5),   // Kentauros Warrior
        (555, 117, 99, 123, 105, 5), // Gigantis Warrior
        (556, 204, 105, 210, 111, 5), // Genocider Warrior
        (489, 57, 117, 63, 123, 5), // Burning Lava Giant
        (490, 186, 126, 192, 132, 5), // Ruthless Lava Giant
        (549, 228, 174, 234, 180, 5), // Bloody Orc
        (550, 198, 180, 204, 186, 5), // Bloody Death Rider
        (552, 180, 192, 186, 198, 5), // Bloody Witch Queen
        (556, 207, 204, 213, 210, 5), // Genocider Warrior
    ];

    /// <summary>
    /// Initializes a new instance of the <see cref="Acheron"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    public Acheron(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <inheritdoc/>
    protected override byte MapNumber => Number;

    /// <inheritdoc/>
    protected override LocalizedString MapName => new("Acheron");

    /// <inheritdoc/>
    protected override byte SafezoneMapNumber => Number;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short NpcNumber, byte X, byte Y, Direction Direction)> NpcSpawnSpecs => Npcs;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)> MonsterSpawnSpecs => Spawns;
}

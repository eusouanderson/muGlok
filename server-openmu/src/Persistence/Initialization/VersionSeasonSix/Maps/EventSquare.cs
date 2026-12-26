// <copyright file="EventSquare.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// Map initialization for Event Square (Map 82 / World83).
/// </summary>
internal class EventSquare : CustomStagingMapBase
{
    /// <summary>
    /// The Number of the Map.
    /// </summary>
    internal const byte Number = 82;

    private static readonly (short NpcNumber, byte X, byte Y, Direction Direction)[] Npcs =
    [
        (240, 118, 137, Direction.South),
        (253, 122, 137, Direction.SouthWest),
    ];

    private static readonly (short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)[] Spawns =
    [
        // Verified walkable & BFS-reachable 5x5 central plaza areas (Lv 88-98, 28 monsters)
        (354, 103, 134, 107, 138, 4), // Blade Hunter
        (480, 112, 137, 116, 141, 4), // Zombie Fighter
        (355, 103, 146, 107, 150, 4), // Kentauros
        (482, 112, 146, 116, 150, 4), // Resurrected Gladiator
        (304, 97, 155, 101, 159, 4),  // Witch Queen
        (310, 106, 155, 110, 159, 4), // Hammer Scout
        (356, 115, 155, 119, 159, 4), // Gigantis
    ];

    /// <summary>
    /// Initializes a new instance of the <see cref="EventSquare"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    public EventSquare(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <inheritdoc/>
    protected override byte MapNumber => Number;

    /// <inheritdoc/>
    protected override LocalizedString MapName => new("Event Square");

    /// <inheritdoc/>
    protected override byte SafezoneMapNumber => Lorencia.Number;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short NpcNumber, byte X, byte Y, Direction Direction)> NpcSpawnSpecs => Npcs;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)> MonsterSpawnSpecs => Spawns;
}

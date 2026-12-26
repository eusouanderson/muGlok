// <copyright file="UrukCoast.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// Map initialization for Uruk Coast (Map 75 / World76).
/// </summary>
internal class UrukCoast : CustomStagingMapBase
{
    /// <summary>
    /// The Number of the Map.
    /// </summary>
    internal const byte Number = 75;

    private static readonly (short NpcNumber, byte X, byte Y, Direction Direction)[] Npcs =
    [
        (240, 168, 144, Direction.South),
        (253, 172, 144, Direction.SouthWest),
    ];

    private static readonly (short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)[] Spawns =
    [
        // Verified walkable & BFS-reachable 7x7 non-safezone areas (Lv 99-114, 80 monsters)
        (569, 186, 60, 192, 66, 5),   // Venomous Chain Scorpion
        (570, 216, 75, 222, 81, 5),   // Bone Scorpion
        (571, 231, 87, 237, 93, 5),   // Orcus
        (486, 168, 99, 174, 105, 5),  // Blood Assassin
        (572, 213, 105, 219, 111, 5), // Gollock
        (487, 138, 117, 144, 123, 5), // Cruel Blood Assassin
        (573, 213, 120, 219, 126, 5), // Crypta
        (574, 129, 132, 135, 138, 5), // Crypos
        (569, 144, 138, 150, 144, 5), // Venomous Chain Scorpion
        (570, 198, 147, 204, 153, 5), // Bone Scorpion
        (571, 90, 159, 96, 165, 5),   // Orcus
        (486, 198, 162, 204, 168, 5), // Blood Assassin
        (572, 135, 174, 141, 180, 5), // Gollock
        (487, 222, 180, 228, 186, 5), // Cruel Blood Assassin
        (573, 159, 195, 165, 201, 5), // Crypta
        (574, 147, 210, 153, 216, 5), // Crypos
    ];

    /// <summary>
    /// Initializes a new instance of the <see cref="UrukCoast"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    public UrukCoast(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <inheritdoc/>
    protected override byte MapNumber => Number;

    /// <inheritdoc/>
    protected override LocalizedString MapName => new("Uruk Coast");

    /// <inheritdoc/>
    protected override byte SafezoneMapNumber => Lorencia.Number;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short NpcNumber, byte X, byte Y, Direction Direction)> NpcSpawnSpecs => Npcs;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)> MonsterSpawnSpecs => Spawns;
}

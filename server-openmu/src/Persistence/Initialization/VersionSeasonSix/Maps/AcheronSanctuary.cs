// <copyright file="AcheronSanctuary.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// Map initialization for Acheron Sanctuary (Map 76 / World77).
/// </summary>
internal class AcheronSanctuary : CustomStagingMapBase
{
    /// <summary>
    /// The Number of the Map.
    /// </summary>
    internal const byte Number = 76;

    private static readonly (short NpcNumber, byte X, byte Y, Direction Direction)[] Npcs =
    [
        (240, 121, 143, Direction.South),
        (253, 125, 143, Direction.SouthWest),
    ];

    private static readonly (short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)[] Spawns =
    [
        // Verified walkable & BFS-reachable 3x3 areas (Lv 102-115, 25 monsters)
        (454, 123, 133, 125, 135, 5), // Ice Walker
        (448, 105, 145, 107, 147, 5), // Ghost Napin
        (449, 114, 145, 116, 147, 5), // Blaze Napin
        (549, 108, 154, 110, 156, 5), // Bloody Orc
        (550, 117, 154, 119, 156, 5), // Bloody Death Rider
    ];

    /// <summary>
    /// Initializes a new instance of the <see cref="AcheronSanctuary"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    public AcheronSanctuary(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <inheritdoc/>
    protected override byte MapNumber => Number;

    /// <inheritdoc/>
    protected override LocalizedString MapName => new("Acheron Sanctuary");

    /// <inheritdoc/>
    protected override byte SafezoneMapNumber => Lorencia.Number;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short NpcNumber, byte X, byte Y, Direction Direction)> NpcSpawnSpecs => Npcs;

    /// <inheritdoc/>
    protected override IReadOnlyList<(short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)> MonsterSpawnSpecs => Spawns;
}

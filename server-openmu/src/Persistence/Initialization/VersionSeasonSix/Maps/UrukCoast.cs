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

    private static readonly (short MonsterNumber, byte X, byte Y)[] Spawns =
    [
        (441, 190, 62),
        (442, 206, 78),
        (443, 190, 94),
        (444, 126, 110),
        (445, 206, 110),
        (446, 126, 126),
        (447, 206, 126),
        (448, 126, 142),
        (449, 206, 142),
        (441, 110, 158),
        (442, 190, 158),
        (443, 126, 174),
        (444, 206, 174),
        (445, 142, 190),
        (446, 222, 190),
        (447, 206, 206),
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
    protected override IReadOnlyList<(short MonsterNumber, byte X, byte Y)> MonsterSpawnSpecs => Spawns;
}

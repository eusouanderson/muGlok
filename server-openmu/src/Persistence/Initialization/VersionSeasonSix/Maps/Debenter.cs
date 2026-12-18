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

    private static readonly (short MonsterNumber, byte X, byte Y)[] Spawns =
    [
        (441, 46, 14),
        (442, 158, 14),
        (443, 78, 30),
        (444, 46, 46),
        (445, 30, 62),
        (446, 174, 62),
        (447, 142, 94),
        (448, 30, 110),
        (449, 222, 110),
        (441, 110, 126),
        (442, 142, 142),
        (443, 174, 158),
        (444, 30, 190),
        (445, 206, 190),
        (446, 206, 206),
        (447, 190, 222),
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
    protected override IReadOnlyList<(short MonsterNumber, byte X, byte Y)> MonsterSpawnSpecs => Spawns;
}

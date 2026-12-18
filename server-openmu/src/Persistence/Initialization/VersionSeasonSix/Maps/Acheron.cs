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

    private static readonly (short MonsterNumber, byte X, byte Y)[] Spawns =
    [
        (441, 14, 14),
        (442, 110, 14),
        (443, 190, 14),
        (444, 238, 30),
        (445, 46, 46),
        (446, 190, 46),
        (447, 110, 78),
        (448, 78, 94),
        (449, 78, 110),
        (441, 190, 110),
        (442, 62, 126),
        (443, 110, 142),
        (444, 174, 158),
        (445, 94, 174),
        (446, 174, 190),
        (447, 126, 206),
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
    protected override IReadOnlyList<(short MonsterNumber, byte X, byte Y)> MonsterSpawnSpecs => Spawns;
}

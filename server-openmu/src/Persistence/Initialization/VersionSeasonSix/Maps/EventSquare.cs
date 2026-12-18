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

    private static readonly (short MonsterNumber, byte X, byte Y)[] Spawns =
    [
        (441, 14, 14),
        (442, 126, 14),
        (443, 238, 14),
        (444, 14, 46),
        (445, 62, 46),
        (446, 14, 126),
        (447, 46, 126),
        (448, 110, 126),
        (449, 238, 126),
        (441, 14, 142),
        (442, 46, 142),
        (443, 110, 158),
        (444, 30, 222),
        (445, 62, 222),
        (446, 46, 238),
        (447, 142, 238),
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
    protected override IReadOnlyList<(short MonsterNumber, byte X, byte Y)> MonsterSpawnSpecs => Spawns;
}

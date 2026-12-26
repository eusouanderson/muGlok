// <copyright file="CustomStagingMapBase.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// Shared base initializer for Phase 1 custom staging maps with table-driven NPC and monster spawns.
/// </summary>
internal abstract class CustomStagingMapBase : BaseMapInitializer
{
    /// <summary>
    /// Initializes a new instance of the <see cref="CustomStagingMapBase"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    protected CustomStagingMapBase(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <summary>
    /// Gets the NPC spawn definitions for this map.
    /// </summary>
    protected abstract IReadOnlyList<(short NpcNumber, byte X, byte Y, Direction Direction)> NpcSpawnSpecs { get; }

    /// <summary>
    /// Gets the hunting spawn definitions for this map.
    /// </summary>
    protected abstract IReadOnlyList<(short MonsterNumber, byte X1, byte Y1, byte X2, byte Y2, short Quantity)> MonsterSpawnSpecs { get; }

    /// <inheritdoc/>
    protected override IEnumerable<MonsterSpawnArea> CreateNpcSpawns()
    {
        for (var i = 0; i < this.NpcSpawnSpecs.Count; i++)
        {
            var spec = this.NpcSpawnSpecs[i];
            yield return this.CreateMonsterSpawn((short)(i + 1), this.NpcDictionary[spec.NpcNumber], spec.X, spec.Y, spec.Direction);
        }
    }

    /// <inheritdoc/>
    protected override IEnumerable<MonsterSpawnArea> CreateMonsterSpawns()
    {
        for (var i = 0; i < this.MonsterSpawnSpecs.Count; i++)
        {
            var spec = this.MonsterSpawnSpecs[i];
            yield return this.CreateMonsterSpawn((short)(100 + i), this.NpcDictionary[spec.MonsterNumber], spec.X1, spec.X2, spec.Y1, spec.Y2, spec.Quantity);
        }
    }
}

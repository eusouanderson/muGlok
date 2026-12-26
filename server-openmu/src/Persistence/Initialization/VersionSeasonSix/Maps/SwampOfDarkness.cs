// <copyright file="SwampOfDarkness.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Maps;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Interfaces;

/// <summary>
/// The initialization for the Swamp of Darkness (Map 83 / World84) pilot map.
/// </summary>
internal class SwampOfDarkness : BaseMapInitializer
{
    /// <summary>
    /// The Number of the Map.
    /// </summary>
    internal const byte Number = 83;

    /// <summary>
    /// Initializes a new instance of the <see cref="SwampOfDarkness"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    public SwampOfDarkness(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration)
    {
    }

    /// <summary>
    /// Gets the name of the map.
    /// </summary>
    internal static LocalizedString Name => new("Swamp of Darkness");

    /// <inheritdoc/>
    protected override byte MapNumber => Number;

    /// <inheritdoc/>
    protected override LocalizedString MapName => Name;

    /// <inheritdoc/>
    protected override byte SafezoneMapNumber => Number;

    /// <inheritdoc/>
    protected override IEnumerable<MonsterSpawnArea> CreateNpcSpawns()
    {
        yield return this.CreateMonsterSpawn(1, this.NpcDictionary[240], 139, 120, Direction.South); // Safety Guardian (Vault)
        yield return this.CreateMonsterSpawn(2, this.NpcDictionary[240], 142, 116, Direction.SouthWest); // Safety Guardian
        yield return this.CreateMonsterSpawn(3, this.NpcDictionary[253], 129, 113, Direction.SouthEast); // Potion Girl Amy
    }

    /// <inheritdoc/>
    protected override IEnumerable<MonsterSpawnArea> CreateMonsterSpawns()
    {
        // Verified walkable & BFS-reachable 7x7 non-safezone areas in Terrain84.att (Lv 123-145, 80 monsters)
        yield return this.CreateMonsterSpawn(100, this.NpcDictionary[553], 57, 63, 6, 12, 5);    // Berserker Warrior
        yield return this.CreateMonsterSpawn(101, this.NpcDictionary[554], 75, 81, 12, 18, 5);   // Kentauros Warrior
        yield return this.CreateMonsterSpawn(102, this.NpcDictionary[555], 36, 42, 27, 33, 5);   // Gigantis Warrior
        yield return this.CreateMonsterSpawn(103, this.NpcDictionary[556], 15, 21, 42, 48, 5);   // Genocider Warrior
        yield return this.CreateMonsterSpawn(104, this.NpcDictionary[557], 147, 153, 57, 63, 5); // Sapi Queen
        yield return this.CreateMonsterSpawn(105, this.NpcDictionary[558], 228, 234, 69, 75, 5); // Ice Napin
        yield return this.CreateMonsterSpawn(106, this.NpcDictionary[559], 39, 45, 84, 90, 5);   // Shadow Master
        yield return this.CreateMonsterSpawn(107, this.NpcDictionary[562], 69, 75, 99, 105, 5);  // Dark Mammoth
        yield return this.CreateMonsterSpawn(108, this.NpcDictionary[563], 63, 69, 117, 123, 5); // Dark Giant
        yield return this.CreateMonsterSpawn(109, this.NpcDictionary[564], 42, 48, 135, 141, 5); // Dark Coolutin
        yield return this.CreateMonsterSpawn(110, this.NpcDictionary[557], 129, 135, 156, 162, 5); // Sapi Queen
        yield return this.CreateMonsterSpawn(111, this.NpcDictionary[558], 219, 225, 168, 174, 5); // Ice Napin
        yield return this.CreateMonsterSpawn(112, this.NpcDictionary[559], 69, 75, 183, 189, 5);   // Shadow Master
        yield return this.CreateMonsterSpawn(113, this.NpcDictionary[562], 18, 24, 198, 204, 5);   // Dark Mammoth
        yield return this.CreateMonsterSpawn(114, this.NpcDictionary[563], 72, 78, 204, 210, 5);   // Dark Giant
        yield return this.CreateMonsterSpawn(115, this.NpcDictionary[564], 48, 54, 213, 219, 5);   // Dark Coolutin
    }
}

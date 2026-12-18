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
        // Verified walkable non-safezone hunting coordinates in EncTerrain84.att (val == 0)
        yield return this.CreateMonsterSpawn(100, this.NpcDictionary[441], 145, 165); // Sapi-Unus
        yield return this.CreateMonsterSpawn(101, this.NpcDictionary[442], 159, 150); // Sapi-Duo
        yield return this.CreateMonsterSpawn(102, this.NpcDictionary[443], 162, 152); // Sapi-Tres
        yield return this.CreateMonsterSpawn(103, this.NpcDictionary[444], 134, 180); // Shadow Pawn
        yield return this.CreateMonsterSpawn(104, this.NpcDictionary[445], 108, 174); // Shadow Knight
        yield return this.CreateMonsterSpawn(105, this.NpcDictionary[446], 174, 152); // Shadow Look
        yield return this.CreateMonsterSpawn(106, this.NpcDictionary[447], 196, 152); // Thunder Napin
        yield return this.CreateMonsterSpawn(107, this.NpcDictionary[448], 196, 130); // Ghost Napin
        yield return this.CreateMonsterSpawn(108, this.NpcDictionary[449], 218, 130); // Blaze Napin
        yield return this.CreateMonsterSpawn(109, this.NpcDictionary[444], 193, 81); // Shadow Pawn
        yield return this.CreateMonsterSpawn(110, this.NpcDictionary[445], 152, 64); // Shadow Knight
        yield return this.CreateMonsterSpawn(111, this.NpcDictionary[446], 130, 42); // Shadow Look
        yield return this.CreateMonsterSpawn(112, this.NpcDictionary[447], 109, 53); // Thunder Napin
        yield return this.CreateMonsterSpawn(113, this.NpcDictionary[448], 81, 109); // Ghost Napin
        yield return this.CreateMonsterSpawn(114, this.NpcDictionary[449], 42, 86); // Blaze Napin
        yield return this.CreateMonsterSpawn(115, this.NpcDictionary[441], 25, 137); // Sapi-Unus
        yield return this.CreateMonsterSpawn(116, this.NpcDictionary[442], 53, 193); // Sapi-Duo
        yield return this.CreateMonsterSpawn(117, this.NpcDictionary[443], 193, 193); // Sapi-Tres
        yield return this.CreateMonsterSpawn(118, this.NpcDictionary[445], 53, 25); // Shadow Knight
        yield return this.CreateMonsterSpawn(119, this.NpcDictionary[446], 218, 20); // Shadow Look
        yield return this.CreateMonsterSpawn(120, this.NpcDictionary[448], 221, 53); // Ghost Napin
        yield return this.CreateMonsterSpawn(121, this.NpcDictionary[449], 86, 214); // Blaze Napin
    }
}

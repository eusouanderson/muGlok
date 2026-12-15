// <copyright file="SkillMasterStoreDataTest.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.Tests;

using Microsoft.Extensions.Logging.Abstractions;
using MUnique.OpenMU.DataModel;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Persistence.Initialization.Items;
using MUnique.OpenMU.Persistence.InMemory;

/// <summary>
/// Tests the Season 6 Skill Master NPC (231) store initialization and Lorencia spawn.
/// </summary>
[TestFixture]
internal class SkillMasterStoreDataTest
{
    private const short SkillMasterNumber = 231;

    /// <summary>
    /// Verifies that Skill Master (231) sells every learnable skill orb/scroll/book inside the 8x15 merchant grid with no weapons or overlapping cells.
    /// </summary>
    [Test]
    public async Task SkillMasterSellsAllLearnableSkillsInsideMerchantGridAsync()
    {
        var contextProvider = new InMemoryPersistenceContextProvider();
        var gameConfiguration = await CreateSeasonSixConfigurationAsync(contextProvider).ConfigureAwait(false);

        var skillMaster = gameConfiguration.Monsters.Single(m => m.Number == SkillMasterNumber);
        Assert.That(skillMaster.NpcWindow, Is.EqualTo(NpcWindow.Merchant));
        Assert.That(skillMaster.MerchantStore, Is.Not.Null);

        var items = skillMaster.MerchantStore!.Items;
        Assert.That(items, Is.Not.Empty);

        var learnableDefinitions = gameConfiguration.Items
            .Where(i => i.Skill is not null && i.ItemSlot is null)
            .ToList();
        foreach (var def in learnableDefinitions)
        {
            Assert.That(
                items.Any(i => i.Definition == def),
                Is.True,
                () => $"Missing learnable skill item '{def.Name}' ({def.Group}:{def.Number}).");
        }

        var summonOrbDef = gameConfiguration.Items.Single(i => i.Group == (byte)ItemGroups.Orbs && i.Number == 11);
        for (byte level = 0; level <= 6; level++)
        {
            var expectedLevel = level;
            Assert.That(
                items.Any(i => i.Definition == summonOrbDef && i.Level == expectedLevel),
                Is.True,
                () => $"Missing Orb of Summoning +{expectedLevel}.");
        }

        foreach (var bookNumber in new byte[] { 21, 22, 23 })
        {
            var number = bookNumber;
            var bookItem = items.SingleOrDefault(i => i.Definition?.Group == (byte)ItemGroups.Staff && i.Definition.Number == number);
            Assert.That(bookItem, Is.Not.Null, () => $"Missing Summoner book 5:{number}.");
            Assert.That(bookItem!.HasSkill, Is.True, () => $"Summoner book 5:{number} must have HasSkill = true.");
        }

        foreach (var item in items)
        {
            var def = item.Definition;
            Assert.That(def, Is.Not.Null);
            var isLearnableGroup = def!.Group == (byte)ItemGroups.Orbs || def.Group == (byte)ItemGroups.Scrolls;
            var isSummonerBook = def.Group == (byte)ItemGroups.Staff && (def.Number == 21 || def.Number == 22 || def.Number == 23);
            Assert.That(
                isLearnableGroup || isSummonerBook,
                Is.True,
                () => $"Unexpected non-skill-book item '{def.Name}' ({def.Group}:{def.Number}) in Skill Master store.");
        }

        var gridWidth = InventoryConstants.RowSize;
        var gridHeight = InventoryConstants.WarehouseRows;
        var occupied = new bool[gridWidth * gridHeight];
        foreach (var item in items)
        {
            var def = item.Definition!;
            var width = Math.Max(1, (int)def.Width);
            var height = Math.Max(1, (int)def.Height);
            var row = item.ItemSlot / gridWidth;
            var col = item.ItemSlot % gridWidth;

            Assert.That(col + width, Is.LessThanOrEqualTo(gridWidth), () => $"Item '{def.Name}' at slot {item.ItemSlot} exceeds width.");
            Assert.That(row + height, Is.LessThanOrEqualTo(gridHeight), () => $"Item '{def.Name}' at slot {item.ItemSlot} exceeds height.");

            for (var dy = 0; dy < height; dy++)
            {
                for (var dx = 0; dx < width; dx++)
                {
                    var cell = ((row + dy) * gridWidth) + col + dx;
                    Assert.That(occupied[cell], Is.False, () => $"Cell {cell} overlap at '{def.Name}' (slot {item.ItemSlot}).");
                    occupied[cell] = true;
                }
            }
        }

        var lorencia = gameConfiguration.Maps.Single(m => m.Number == 0);
        var spawn = lorencia.MonsterSpawns.Single(s => s.MonsterDefinition == skillMaster);
        Assert.That(spawn.X1, Is.EqualTo(124));
        Assert.That(spawn.Y1, Is.EqualTo(136));
    }

    private static async Task<GameConfiguration> CreateSeasonSixConfigurationAsync(InMemoryPersistenceContextProvider contextProvider)
    {
        var dataInitialization = new VersionSeasonSix.DataInitialization(contextProvider, new NullLoggerFactory());
        await dataInitialization.CreateInitialDataAsync(1, true).ConfigureAwait(false);
        using var context = contextProvider.CreateNewContext();
        return (await context.GetAsync<GameConfiguration>().ConfigureAwait(false)).First();
    }
}

// <copyright file="ExtendedClassesSkillsDataTest.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.Tests;

using Microsoft.Extensions.Logging.Abstractions;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Persistence.Initialization.CharacterClasses;
using MUnique.OpenMU.Persistence.Initialization.Items;
using MUnique.OpenMU.Persistence.InMemory;

/// <summary>
/// Regression tests verifying that all extended classes (#8 Grow Lancer through #16 Crusader)
/// have synchronized skills, learnable orbs/scrolls, and Magic Gun weapon skills.
/// </summary>
[TestFixture]
internal class ExtendedClassesSkillsDataTest
{
    /// <summary>
    /// Verifies that every learnable Group 12/15 item granting an extended class matches its Skill's QualifiedCharacters,
    /// that each extended class has at least 10 skills and 8 learnables, and that Magic Guns have Triple Shot (24).
    /// </summary>
    [Test]
    public async Task ExtendedClassesSkillsAndLearnablesAreSynchronizedAsync()
    {
        var contextProvider = new InMemoryPersistenceContextProvider();
        var gameConfiguration = await CreateSeasonSixConfigurationAsync(contextProvider).ConfigureAwait(false);

        var learnableItems = gameConfiguration.Items
            .Where(i => (i.Group == (byte)ItemGroups.Orbs || i.Group == (byte)ItemGroups.Scrolls) && i.Skill is not null)
            .ToList();
        Assert.That(learnableItems, Is.Not.Empty);

        foreach (var item in learnableItems)
        {
            var itemExtended = item.QualifiedCharacters
                .Where(c => c.Number >= (byte)CharacterClassNumber.GrowLancer)
                .Select(c => c.Number)
                .OrderBy(n => n)
                .ToList();

            var skillExtended = item.Skill!.QualifiedCharacters
                .Where(c => c.Number >= (byte)CharacterClassNumber.GrowLancer)
                .Select(c => c.Number)
                .OrderBy(n => n)
                .ToList();

            Assert.That(
                skillExtended,
                Is.EqualTo(itemExtended),
                () => $"Desync between item '{item.Name}' ({item.Group}:{item.Number}) and skill '{item.Skill.Name}' ({item.Skill.Number}).");
        }

        var extendedClasses = gameConfiguration.CharacterClasses
            .Where(c => c.Number >= (byte)CharacterClassNumber.GrowLancer)
            .OrderBy(c => c.Number)
            .ToList();
        Assert.That(extendedClasses, Has.Count.EqualTo(18));

        foreach (var cls in extendedClasses)
        {
            var skillCount = gameConfiguration.Skills.Count(s => s.QualifiedCharacters.Contains(cls));
            var learnableCount = learnableItems.Count(i => i.QualifiedCharacters.Contains(cls));

            Assert.That(skillCount, Is.GreaterThanOrEqualTo(10), () => $"Class {cls.Name} ({cls.Number}) only has {skillCount} qualified skills.");
            Assert.That(learnableCount, Is.GreaterThanOrEqualTo(8), () => $"Class {cls.Name} ({cls.Number}) only has {learnableCount} qualified learnable items.");
        }

        foreach (var gunNumber in new short[] { 42, 48 })
        {
            var gun = gameConfiguration.Items.Single(i => i.Group == (byte)ItemGroups.Bows && i.Number == gunNumber);
            Assert.That(gun.Skill, Is.Not.Null, () => $"Magic Gun 4:{gunNumber} missing Skill.");
            Assert.That(gun.Skill!.Number, Is.EqualTo(24), () => $"Magic Gun 4:{gunNumber} should grant Triple Shot (24).");
        }
    }

    private static async Task<GameConfiguration> CreateSeasonSixConfigurationAsync(InMemoryPersistenceContextProvider contextProvider)
    {
        var dataInitialization = new VersionSeasonSix.DataInitialization(contextProvider, new NullLoggerFactory());
        await dataInitialization.CreateInitialDataAsync(1, true).ConfigureAwait(false);
        using var context = contextProvider.CreateNewContext();
        return (await context.GetAsync<GameConfiguration>().ConfigureAwait(false)).First();
    }
}

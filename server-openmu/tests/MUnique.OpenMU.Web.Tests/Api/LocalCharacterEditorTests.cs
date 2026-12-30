// <copyright file="LocalCharacterEditorTests.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Web.Tests.Api;

using System.Net;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.Web.AdminPanel.Auth;

/// <summary>
/// Unit tests for <see cref="LocalCharacterEditorEndpoints"/> validation, resolution, experience calculation, and security guards.
/// </summary>
[TestFixture]
public class LocalCharacterEditorTests
{
    /// <summary>
    /// Verifies that enum parsing handles names (case-insensitive) and valid numeric values.
    /// </summary>
    [TestCase("GameMaster", true, CharacterStatus.GameMaster)]
    [TestCase("gamemaster", true, CharacterStatus.GameMaster)]
    [TestCase("0", true, CharacterStatus.Normal)]
    [TestCase("32", true, CharacterStatus.GameMaster)]
    [TestCase("99", false, CharacterStatus.Normal)]
    [TestCase("unknown", false, CharacterStatus.Normal)]
    [TestCase("", false, CharacterStatus.Normal)]
    public void TryParseEnumParsesNamesAndNumbers(string raw, bool expectedOk, CharacterStatus expectedValue)
    {
        var ok = LocalCharacterEditorEndpoints.TryParseEnum<CharacterStatus>(raw, out var actual);
        Assert.That(ok, Is.EqualTo(expectedOk));
        Assert.That(actual, Is.EqualTo(expectedValue));
    }

    /// <summary>
    /// Verifies that <see cref="LocalCharacterEditorEndpoints.TryValidateCharacterPatch"/> enforces all bounds
    /// while supporting infinite levels beyond 400.
    /// </summary>
    [Test]
    public void TryValidateCharacterPatchChecksBounds()
    {
        var config = CreateTestConfig();

        Assert.That(
            LocalCharacterEditorEndpoints.TryValidateCharacterPatch(
                new LocalCharacterEditorEndpoints.EditCharacterRequest(
                    Level: 5000,
                    MasterLevel: 200,
                    Resets: 10,
                    LevelUpPoints: 500,
                    Strength: 32767,
                    Agility: 32767,
                    Money: 50_000,
                    Map: "Lorencia",
                    X: 125,
                    Y: 130,
                    CharacterClass: "Dark Knight",
                    CharacterStatus: "GameMaster",
                    State: "Hero",
                    LegacyAvailablePoints: 5,
                    RenameTo: "Hero01"),
                config,
                out var validErr),
            Is.True,
            validErr);

        Assert.That(LocalCharacterEditorEndpoints.TryValidateCharacterPatch(new(Level: 0), config, out _), Is.False);
        Assert.That(LocalCharacterEditorEndpoints.TryValidateCharacterPatch(new(Strength: 70000), config, out _), Is.False);
        Assert.That(LocalCharacterEditorEndpoints.TryValidateCharacterPatch(new(X: 256), config, out _), Is.False);
        Assert.That(LocalCharacterEditorEndpoints.TryValidateCharacterPatch(new(RenameTo: "bad name"), config, out _), Is.False);
        Assert.That(LocalCharacterEditorEndpoints.TryValidateCharacterPatch(new(RenameTo: "TooLongName1"), config, out _), Is.False);
        Assert.That(LocalCharacterEditorEndpoints.TryValidateCharacterPatch(new(CharacterStatus: "Invalid"), config, out _), Is.False);
        Assert.That(LocalCharacterEditorEndpoints.TryValidateCharacterPatch(new(Map: "NonExistentMap"), config, out _), Is.False);
        Assert.That(LocalCharacterEditorEndpoints.TryValidateCharacterPatch(new(CharacterClass: "FakeClass"), config, out _), Is.False);
    }

    /// <summary>
    /// Verifies that class, map, and item resolution match numbers and localized names cleanly.
    /// </summary>
    [Test]
    public void ResolversMatchNumbersAndNames()
    {
        var config = CreateTestConfig();

        Assert.That(LocalCharacterEditorEndpoints.ResolveCharacterClass(config, "4")?.Number, Is.EqualTo(4));
        Assert.That(LocalCharacterEditorEndpoints.ResolveCharacterClass(config, "knight")?.Number, Is.EqualTo(4));
        Assert.That(LocalCharacterEditorEndpoints.ResolveMap(config, "0")?.Number, Is.EqualTo(0));
        Assert.That(LocalCharacterEditorEndpoints.ResolveMap(config, "lorencia")?.Number, Is.EqualTo(0));
        Assert.That(LocalCharacterEditorEndpoints.ResolveItemDefinition(config, 8, 1, null)?.Number, Is.EqualTo(1));
        Assert.That(LocalCharacterEditorEndpoints.ResolveItemDefinition(config, null, null, "Dragon")?.Group, Is.EqualTo(8));
    }

    /// <summary>
    /// Verifies monotonic base experience calculation across classic and infinite levels.
    /// </summary>
    [Test]
    public void CalculateBaseExperienceIsStrictlyMonotonic()
    {
        Assert.That(LocalCharacterEditorEndpoints.CalculateBaseExperience(1), Is.EqualTo(0));
        Assert.That(LocalCharacterEditorEndpoints.CalculateBaseExperience(400), Is.GreaterThan(LocalCharacterEditorEndpoints.CalculateBaseExperience(399)));
        Assert.That(LocalCharacterEditorEndpoints.CalculateBaseExperience(401), Is.GreaterThan(LocalCharacterEditorEndpoints.CalculateBaseExperience(400)));
        Assert.That(LocalCharacterEditorEndpoints.CalculateBaseExperience(1000), Is.GreaterThan(LocalCharacterEditorEndpoints.CalculateBaseExperience(401)));
    }

    /// <summary>
    /// Verifies that the shared loopback guard blocks the public registration port.
    /// </summary>
    [Test]
    public void LocalOnlyGuardBlocksPublicPort()
    {
        Assert.That(LocalNpcBuilderEndpoints.IsLocalAllowed(IPAddress.Loopback, 5080, 5081), Is.True);
        Assert.That(LocalNpcBuilderEndpoints.IsLocalAllowed(IPAddress.Loopback, 5081, 5081), Is.False);
    }

    private static GameConfiguration CreateTestConfig()
    {
        var config = new MUnique.OpenMU.Persistence.BasicModel.GameConfiguration
        {
            MaximumLevel = 400,
            MaximumMasterLevel = 200,
            MaximumInventoryMoney = int.MaxValue,
            MaximumVaultMoney = int.MaxValue,
        };
        config.CharacterClasses.Add(new MUnique.OpenMU.Persistence.BasicModel.CharacterClass { Number = 4, Name = "Dark Knight||de=Dunkelritter" });
        config.Maps.Add(new MUnique.OpenMU.Persistence.BasicModel.GameMapDefinition { Number = 0, Name = "Lorencia||de=Lorencia" });
        config.Items.Add(new MUnique.OpenMU.Persistence.BasicModel.ItemDefinition { Group = 8, Number = 1, Name = "Dragon Armor||@src=x", MaximumItemLevel = 15, Width = 2, Height = 3 });
        return config;
    }
}

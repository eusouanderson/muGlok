// <copyright file="ExtendedClassesSkillsDataTest.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.Tests;

using Microsoft.Extensions.Logging.Abstractions;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.GameLogic;
using MUnique.OpenMU.GameLogic.Attributes;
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

    /// <summary>
    /// Verifies extended class combat/skill attribute wiring (White Wizard Nova, Gun Crusher hybrid scaling,
    /// Slayer/Alchemist Berserker &amp; Curse stats, and absence of BaseLeadership on non-DL classes).
    /// </summary>
    [Test]
    public async Task ExtendedClassesSkillAttributesAndLeadershipBypassAreConfiguredAsync()
    {
        var contextProvider = new InMemoryPersistenceContextProvider();
        var gameConfiguration = await CreateSeasonSixConfigurationAsync(contextProvider).ConfigureAwait(false);

        CharacterClass GetClass(CharacterClassNumber number) =>
            gameConfiguration.CharacterClasses.Single(c => c.Number == (byte)number);

        foreach (var wwNumber in new[] { CharacterClassNumber.WhiteWizard, CharacterClassNumber.MasterWhiteWizard })
        {
            var ww = GetClass(wwNumber);
            Assert.That(ww.BaseAttributeValues.Any(b => b.Definition == Stats.NovaStageDamage), Is.True, () => $"{ww.Name} missing NovaStageDamage.");
        }

        foreach (var gcNumber in new[] { CharacterClassNumber.GunCrusher, CharacterClassNumber.MasterGunCrusher })
        {
            var gc = GetClass(gcNumber);
            Assert.That(gc.AttributeCombinations.Any(a => a.TargetAttribute == Stats.MinimumPhysBaseDmg && a.InputAttribute == Stats.TotalAgility), Is.True, () => $"{gc.Name} missing Agility PhysBaseDmg scaling.");
            Assert.That(gc.AttributeCombinations.Any(a => a.TargetAttribute == Stats.SkillMultiplier && a.InputAttribute == Stats.TotalEnergy), Is.True, () => $"{gc.Name} missing Energy SkillMultiplier scaling.");
        }

        foreach (var alNumber in new[] { CharacterClassNumber.Alchemist, CharacterClassNumber.MasterAlchemist })
        {
            var al = GetClass(alNumber);
            Assert.That(al.AttributeCombinations.Any(a => a.TargetAttribute == Stats.MinimumCurseBaseDmg), Is.True, () => $"{al.Name} missing MinimumCurseBaseDmg.");
            Assert.That(al.AttributeCombinations.Any(a => a.TargetAttribute == Stats.MaximumCurseBaseDmg), Is.True, () => $"{al.Name} missing MaximumCurseBaseDmg.");
            Assert.That(al.BaseAttributeValues.Any(b => b.Definition == Stats.CurseAttackDamageIncrease), Is.True, () => $"{al.Name} missing CurseAttackDamageIncrease.");
            Assert.That(al.BaseAttributeValues.Any(b => b.Definition == Stats.BerserkerManaMultiplier), Is.True, () => $"{al.Name} missing BerserkerManaMultiplier.");
        }

        foreach (var slNumber in new[] { CharacterClassNumber.Slayer, CharacterClassNumber.MasterSlayer })
        {
            var sl = GetClass(slNumber);
            Assert.That(sl.AttributeCombinations.Any(a => a.TargetAttribute == Stats.TotalStrengthAndAgility), Is.True, () => $"{sl.Name} missing TotalStrengthAndAgility.");
            Assert.That(sl.AttributeCombinations.Any(a => a.TargetAttribute == Stats.BerserkerMinPhysDmgBonus), Is.True, () => $"{sl.Name} missing BerserkerMinPhysDmgBonus.");
        }

        foreach (var nonDlClassNumber in new[] { CharacterClassNumber.GrowLancer, CharacterClassNumber.GunCrusher, CharacterClassNumber.Crusader })
        {
            var cls = GetClass(nonDlClassNumber);
            Assert.That(cls.StatAttributes.Any(a => a.Attribute == Stats.BaseLeadership), Is.False, () => $"{cls.Name} should not define BaseLeadership.");
        }

        Assert.That(GetClass(CharacterClassNumber.DarkLord).StatAttributes.Any(a => a.Attribute == Stats.BaseLeadership), Is.True);
        Assert.That(gameConfiguration.Skills.Single(s => s.Number == 64).Requirements.Any(r => r.Attribute == Stats.TotalLeadership), Is.True);
        Assert.That(gameConfiguration.Skills.Single(s => s.Number == 65).Requirements.Any(r => r.Attribute == Stats.TotalLeadership), Is.True);
        Assert.That(gameConfiguration.Skills.Single(s => s.Number == 78).Requirements.Any(r => r.Attribute == Stats.TotalLeadership), Is.True);
    }

    /// <summary>
    /// Verifies that Grow Lancer and Mirage Lancer have expected equipment, shield, lance, armor set,
    /// wing, and Fenrir compatibility without duplicate item definitions.
    /// </summary>
    [Test]
    public async Task GrowLancerEquipmentCompatibilityIsSynchronizedAsync()
    {
        var contextProvider = new InMemoryPersistenceContextProvider();
        var gameConfiguration = await CreateSeasonSixConfigurationAsync(contextProvider).ConfigureAwait(false);

        var duplicates = gameConfiguration.Items
            .GroupBy(i => (i.Group, i.Number))
            .Where(g => g.Count() > 1)
            .Select(g => $"{g.Key.Group}:{g.Key.Number}")
            .ToList();
        Assert.That(duplicates, Is.Empty, () => $"Duplicate item definitions found: {string.Join(", ", duplicates)}");

        var growLancer = gameConfiguration.CharacterClasses.Single(c => c.Number == (byte)CharacterClassNumber.GrowLancer);
        var mirageLancer = gameConfiguration.CharacterClasses.Single(c => c.Number == (byte)CharacterClassNumber.MirageLancer);

        ItemDefinition FindItem(byte group, short number) =>
            gameConfiguration.Items.Single(i => i.Group == group && i.Number == number);

        void AssertBothLancers(byte group, short number)
        {
            var item = FindItem(group, number);
            Assert.That(item.QualifiedCharacters, Does.Contain(growLancer), () => $"GrowLancer should equip {item.Name} ({group}:{number}).");
            Assert.That(item.QualifiedCharacters, Does.Contain(mirageLancer), () => $"MirageLancer should equip {item.Name} ({group}:{number}).");
        }

        void AssertMirageOnly(byte group, short number)
        {
            var item = FindItem(group, number);
            Assert.That(item.QualifiedCharacters, Does.Not.Contain(growLancer), () => $"Base GrowLancer should not equip master item {item.Name} ({group}:{number}).");
            Assert.That(item.QualifiedCharacters, Does.Contain(mirageLancer), () => $"MirageLancer should equip master item {item.Name} ({group}:{number}).");
        }

        // Classic shared weapons (Kris, Short Sword, Rapier, Small Axe, Hand Axe)
        foreach (var (grp, num) in new (byte, short)[] { (0, 0), (0, 1), (0, 2), (1, 0), (1, 1) })
        {
            AssertBothLancers(grp, num);
        }

        // Classic shared shields (Small, Horn, Kite, Buckler, Dragon Slayer)
        foreach (short shieldNum in new short[] { 0, 1, 2, 4, 5 })
        {
            AssertBothLancers((byte)ItemGroups.Shields, shieldNum);
        }

        // Starter / mid Lancer lances and shields
        foreach (short lanceNum in new short[] { 13, 14, 15, 16, 17, 18, 22, 26 })
        {
            AssertBothLancers((byte)ItemGroups.Spears, lanceNum);
        }

        foreach (short shieldNum in new short[] { 29, 30, 31, 32, 40 })
        {
            AssertBothLancers((byte)ItemGroups.Shields, shieldNum);
        }

        // Starter / mid Lancer armor sets (#91..#95, #148)
        foreach (short setNum in new short[] { 91, 92, 93, 94, 95, 148 })
        {
            for (byte grp = 7; grp <= 11; grp++)
            {
                AssertBothLancers(grp, setNum);
            }
        }

        // Base/2nd wings + Fenrir
        AssertBothLancers(12, 2);
        AssertBothLancers(12, 5);
        AssertBothLancers(12, 134);
        AssertBothLancers(13, 37);

        // Master-tier Mirage Lancer lances, shields, armor sets (#105, #145, #149, #157), and 3rd Wing
        foreach (short lanceNum in new short[] { 19, 23, 24, 25 })
        {
            AssertMirageOnly((byte)ItemGroups.Spears, lanceNum);
        }

        foreach (short shieldNum in new short[] { 41, 60, 61, 62 })
        {
            AssertMirageOnly((byte)ItemGroups.Shields, shieldNum);
        }

        foreach (short setNum in new short[] { 105, 145, 149, 157 })
        {
            for (byte grp = 7; grp <= 11; grp++)
            {
                AssertMirageOnly(grp, setNum);
            }
        }

        AssertMirageOnly(12, 36);
    }

    /// <summary>
    /// Verifies that the Swamp of Darkness (Map 83 / World84) pilot map is initialized with terrain collision,
    /// walkable NPC/monster spawns, portal gates (350..354), and warp entry 49.
    /// </summary>
    [Test]
    public async Task SwampOfDarknessPilotMapIsConfiguredAsync()
    {
        var contextProvider = new InMemoryPersistenceContextProvider();
        var gameConfiguration = await CreateSeasonSixConfigurationAsync(contextProvider).ConfigureAwait(false);

        var map83 = gameConfiguration.Maps.Single(m => m.Number == 83 && m.Discriminator == 0);
        Assert.That(map83.Name.ValueInNeutralLanguage, Is.EqualTo("Swamp of Darkness"));
        Assert.That(map83.TerrainData, Is.Not.Null);
        Assert.That(map83.TerrainData!.Length, Is.EqualTo(65539));
        Assert.That(map83.SafezoneMap?.Number, Is.EqualTo((byte)83));

        var terrain = new GameMapTerrain(map83);
        Assert.That(terrain.SafezoneMap[138, 115], Is.True, "Center spawn coordinate should be inside safezone.");
        Assert.That(terrain.WalkMap[138, 115], Is.True, "Center spawn coordinate should be walkable.");
        Assert.That(terrain.WalkMap[133, 160], Is.True, "Hunting landing coordinate should be walkable.");
        Assert.That(terrain.SafezoneMap[133, 160], Is.False, "Hunting landing coordinate should not be safezone.");

        Assert.That(map83.MonsterSpawns, Is.Not.Empty);
        var swampMonsterCount = 0;
        foreach (var spawn in map83.MonsterSpawns)
        {
            var isMonster = spawn.MonsterDefinition?.ObjectKind == NpcObjectKind.Monster;
            if (isMonster)
            {
                swampMonsterCount += spawn.Quantity;
            }

            for (var y = spawn.Y1; y <= spawn.Y2; y++)
            {
                for (var x = spawn.X1; x <= spawn.X2; x++)
                {
                    Assert.That(
                        terrain.WalkMap[x, y],
                        Is.True,
                        () => $"Spawn ({spawn.MonsterDefinition?.Number} {spawn.MonsterDefinition?.Designation}) at ({x},{y}) is not walkable.");
                    if (isMonster)
                    {
                        Assert.That(
                            terrain.SafezoneMap[x, y],
                            Is.False,
                            () => $"Monster spawn ({spawn.MonsterDefinition?.Number} {spawn.MonsterDefinition?.Designation}) at ({x},{y}) overlaps safezone.");
                    }
                }
            }
        }

        Assert.That(swampMonsterCount, Is.GreaterThanOrEqualTo(25), "Swamp of Darkness should have at least 25 monster spawns.");

        var warp49 = gameConfiguration.WarpList.Single(w => w.Index == 49);
        Assert.That(warp49.Name.ValueInNeutralLanguage, Is.EqualTo("Swamp_of_Darkness"));
        Assert.That(warp49.LevelRequirement, Is.EqualTo(300));
        Assert.That(warp49.Costs, Is.EqualTo(15000));
        Assert.That(warp49.Gate?.Map?.Number, Is.EqualTo((byte)83));
        Assert.That(warp49.Gate?.IsSpawnGate, Is.True);

        var expectedEnterGates = new short[] { 354, 407, 408, 409, 410, 411, 412, 413, 414, 415, 416, 417, 418 };
        Assert.That(map83.EnterGates.Select(g => g.Number).OrderBy(n => n), Is.EqualTo(expectedEnterGates));

        var enter354 = map83.EnterGates.Single(g => g.Number == 354);
        Assert.That(enter354.TargetGate?.Map?.Number, Is.EqualTo((byte)0));

        foreach (var gateNumber in expectedEnterGates.Where(n => n >= 407))
        {
            var enterGate = map83.EnterGates.Single(g => g.Number == gateNumber);
            var targetGate = enterGate.TargetGate;
            Assert.That(targetGate, Is.Not.Null, () => $"EnterGate {gateNumber} should have a TargetGate.");
            Assert.That(targetGate!.Map?.Number, Is.EqualTo((byte)83), () => $"EnterGate {gateNumber} TargetGate should remain in Map 83.");

            for (var y = targetGate.Y1; y <= targetGate.Y2; y++)
            {
                for (var x = targetGate.X1; x <= targetGate.X2; x++)
                {
                    Assert.That(
                        terrain.WalkMap[x, y],
                        Is.True,
                        () => $"TargetGate ({targetGate.X1},{targetGate.Y1})-({targetGate.X2},{targetGate.Y2}) for EnterGate {gateNumber} has non-walkable tile at ({x},{y}).");
                }
            }
        }
    }

    /// <summary>
    /// Verifies that all 8 Phase 1 custom maps (75, 76, 82, 83, 84, 85, 87, 92) and unlocked Season 6 warps
    /// (24, 26, 44, 49, 53, 64..70) are configured with walkable terrain, spawns, gates, and warp landings.
    /// </summary>
    [Test]
    public async Task AllStagingCustomMapsAreConfiguredAsync()
    {
        var contextProvider = new InMemoryPersistenceContextProvider();
        var gameConfiguration = await CreateSeasonSixConfigurationAsync(contextProvider).ConfigureAwait(false);

        byte[] customMapNumbers = [75, 76, 82, 83, 84, 85, 87, 92];
        foreach (var mapNumber in customMapNumbers)
        {
            var map = gameConfiguration.Maps.Single(m => m.Number == mapNumber && m.Discriminator == 0);
            Assert.That(map.TerrainData, Is.Not.Null);
            Assert.That(map.TerrainData!.Length, Is.EqualTo(65539), () => $"Map {mapNumber} TerrainData length.");
            var terrain = new GameMapTerrain(map);

            Assert.That(map.MonsterSpawns, Is.Not.Empty, () => $"Map {mapNumber} should have spawns.");
            var totalMonsters = 0;
            foreach (var spawn in map.MonsterSpawns)
            {
                var isMonster = spawn.MonsterDefinition?.ObjectKind == NpcObjectKind.Monster;
                if (isMonster)
                {
                    totalMonsters += spawn.Quantity;
                }

                for (var y = spawn.Y1; y <= spawn.Y2; y++)
                {
                    for (var x = spawn.X1; x <= spawn.X2; x++)
                    {
                        Assert.That(
                            terrain.WalkMap[x, y],
                            Is.True,
                            () => $"Map {mapNumber} spawn {spawn.MonsterDefinition?.Number} at ({x},{y}) is not walkable.");
                        if (isMonster)
                        {
                            Assert.That(
                                terrain.SafezoneMap[x, y],
                                Is.False,
                                () => $"Map {mapNumber} monster spawn {spawn.MonsterDefinition?.Number} at ({x},{y}) overlaps safezone.");
                        }
                    }
                }
            }

            Assert.That(totalMonsters, Is.GreaterThanOrEqualTo(25), () => $"Map {mapNumber} should have at least 25 monsters, found {totalMonsters}.");

            Assert.That(map.EnterGates, Is.Not.Empty, () => $"Map {mapNumber} should have at least an exit EnterGate.");
            foreach (var enterGate in map.EnterGates)
            {
                var targetGate = enterGate.TargetGate;
                Assert.That(targetGate, Is.Not.Null, () => $"Map {mapNumber} EnterGate {enterGate.Number} missing TargetGate.");
                Assert.That(targetGate!.Map, Is.Not.Null);
                var targetTerrain = new GameMapTerrain(targetGate.Map!);
                if (targetGate.Map!.Number >= 75 && targetGate.Map!.Number != 79 && targetGate.Map!.Number != 80 && targetGate.Map!.Number != 81)
                {
                    for (var y = targetGate.Y1; y <= targetGate.Y2; y++)
                    {
                        for (var x = targetGate.X1; x <= targetGate.X2; x++)
                        {
                            Assert.That(
                                targetTerrain.WalkMap[x, y],
                                Is.True,
                                () => $"Map {mapNumber} EnterGate {enterGate.Number} TargetGate ({x},{y}) on Map {targetGate.Map!.Number} is not walkable.");
                        }
                    }
                }
                else
                {
                    Assert.That(
                        targetTerrain.GetWalkableCoordinate(targetGate),
                        Is.Not.Null,
                        () => $"Map {mapNumber} EnterGate {enterGate.Number} TargetGate on upstream Map {targetGate.Map!.Number} has no walkable tile.");
                }
            }
        }

        ushort[] unlockedWarpIndices = [24, 26, 44, 49, 53, 64, 65, 66, 67, 68, 69, 70];
        foreach (var warpIdx in unlockedWarpIndices)
        {
            var warp = gameConfiguration.WarpList.Single(w => w.Index == warpIdx);
            Assert.That(warp.IsWarpable, Is.True, () => $"Warp {warpIdx} ({warp.Name.ValueInNeutralLanguage}) should be warpable.");
            Assert.That(warp.Gate?.Map, Is.Not.Null);
            var targetTerrain = new GameMapTerrain(warp.Gate!.Map!);
            if (warpIdx == 49 || warpIdx >= 64)
            {
                for (var y = warp.Gate.Y1; y <= warp.Gate.Y2; y++)
                {
                    for (var x = warp.Gate.X1; x <= warp.Gate.X2; x++)
                    {
                        Assert.That(
                            targetTerrain.WalkMap[x, y],
                            Is.True,
                            () => $"Warp {warpIdx} landing ({x},{y}) on Map {warp.Gate.Map!.Number} is not walkable.");
                    }
                }
            }
            else
            {
                Assert.That(
                    targetTerrain.GetWalkableCoordinate(warp.Gate),
                    Is.Not.Null,
                    () => $"Warp {warpIdx} on upstream Map {warp.Gate.Map!.Number} has no walkable tile.");
            }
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

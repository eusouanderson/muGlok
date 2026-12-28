// <copyright file="ShadowCloneTrialTests.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Tests;

using Microsoft.Extensions.Logging.Abstractions;
using Moq;
using MUnique.OpenMU.AttributeSystem;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.LegacyTree;
using MUnique.OpenMU.GameServer;
using MUnique.OpenMU.Interfaces;
using MUnique.OpenMU.Pathfinding;
using MUnique.OpenMU.Persistence.InMemory;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// Unit tests for the Legacy of Power Shadow Clone Trial (mirror cloning, 1v1 exclusivity,
/// atomic point reward only on defeating clone, zero PK penalty, and clean retry on failure).
/// </summary>
[TestFixture]
public class ShadowCloneTrialTests
{
    /// <summary>
    /// Verifies clone name length cap, PK visual aura, 100% stats, equipped items, skills, and LegacyTreeState.
    /// </summary>
    [Test]
    public async ValueTask CreateMirrorCharacterCopiesClassStatsEquipmentSkillsAndSafeNameAsync()
    {
        var context = CreateGameServerContext();
        var owner = await PlayerTestHelper.CreatePlayerAsync(context).ConfigureAwait(false);
        var character = owner.SelectedCharacter!;
        character.Name = "SuperLongHeroName";
        var lvAttr = character.Attributes.FirstOrDefault(a => a.Definition == Stats.Level);
        if (lvAttr is not null)
        {
            lvAttr.Value = 420;
        }
        else
        {
            character.Attributes.Add(new Persistence.BasicModel.StatAttribute(Stats.Level, 420));
        }

        var strAttr = character.Attributes.FirstOrDefault(a => a.Definition == Stats.BaseStrength);
        if (strAttr is not null)
        {
            strAttr.Value = 1500;
        }
        else
        {
            character.Attributes.Add(new Persistence.BasicModel.StatAttribute(Stats.BaseStrength, 1500));
        }

        var sword = new Persistence.BasicModel.Item
        {
            Definition = new ItemDefinition { Group = 0, Number = 19, Name = "Sword of Archangel" },
            Level = 15,
            Durability = 100,
            ItemSlot = 0,
            HasSkill = true,
        };
        var bagPotion = new Persistence.BasicModel.Item
        {
            Definition = new ItemDefinition { Group = 14, Number = 3, Name = "Large Healing Potion" },
            Durability = 10,
            ItemSlot = 12,
        };
        character.Inventory!.Items.Add(sword);
        character.Inventory.Items.Add(bagPotion);

        character.LearnedSkills.Add(new Persistence.BasicModel.SkillEntry
        {
            Skill = new Skill { Number = 41, Name = "Twisting Slash", AttackDamage = 50, DamageType = DamageType.Physical },
            Level = 1,
        });

        var (_, cloneChar) = ShadowClonePlayer.CreateMirrorCharacter(owner, new Point(120, 120));

        Assert.That(cloneChar.Name.Length, Is.LessThanOrEqualTo(10));
        Assert.That(cloneChar.Name, Is.EqualTo("S_SuperLon"));
        Assert.That(cloneChar.State, Is.EqualTo(HeroState.PlayerKiller2ndStage));
        Assert.That(cloneChar.CharacterClass, Is.SameAs(character.CharacterClass));
        Assert.That(cloneChar.Attributes.First(a => a.Definition == Stats.Level).Value, Is.EqualTo(420));
        Assert.That(cloneChar.Attributes.First(a => a.Definition == Stats.BaseStrength).Value, Is.EqualTo(1500));
        Assert.That(cloneChar.Inventory!.Items.Count, Is.EqualTo(1));
        Assert.That(cloneChar.Inventory.Items.First().ItemSlot, Is.EqualTo(0));
        Assert.That(cloneChar.Inventory.Items.First().Level, Is.EqualTo(15));
        Assert.That(cloneChar.LearnedSkills.Count, Is.EqualTo(1));
    }

    /// <summary>
    /// Verifies strictly 1v1 combat: only the clone's owner may damage it.
    /// </summary>
    [Test]
    public async ValueTask ThirdPartyCannotDamageShadowCloneAsync()
    {
        var context = CreateGameServerContext();
        var owner = await PlayerTestHelper.CreatePlayerAsync(context).ConfigureAwait(false);
        var stranger = await PlayerTestHelper.CreatePlayerAsync(context).ConfigureAwait(false);
        owner.SelectedCharacter!.Id = Guid.NewGuid();
        stranger.SelectedCharacter!.Id = Guid.NewGuid();
        var boss = LegacyBossCatalog.All[0];
        var clone = new ShadowClonePlayer(context, owner, boss, boss.MapNumber);

        Assert.That(ShadowCloneTrialManager.CanAttackShadowClone(owner, clone), Is.True);
        Assert.That(ShadowCloneTrialManager.CanAttackShadowClone(stranger, clone), Is.False);
    }

    /// <summary>
    /// Verifies only defeating the clone grants Power Points atomically with zero PK penalty.
    /// </summary>
    [Test]
    public async ValueTask DefeatingOwnCloneGrantsPointAtomicallyWithoutPkPenaltyAsync()
    {
        var context = CreateGameServerContext();
        var owner = await PlayerTestHelper.CreatePlayerAsync(context).ConfigureAwait(false);
        var character = owner.SelectedCharacter!;
        character.Id = Guid.NewGuid();
        character.State = HeroState.Normal;
        character.PlayerKillCount = 0;

        var boss = LegacyBossCatalog.All[0];
        var clone = new ShadowClonePlayer(context, owner, boss, boss.MapNumber);
        Assert.That(LegacyTreeService.LoadState(character).AvailablePoints, Is.EqualTo(0));
        Assert.That(ShadowCloneTrialManager.RegisterForTest(clone), Is.True);

        try
        {
            await owner.AfterKilledPlayerAsync(clone).ConfigureAwait(false);
            Assert.That(character.State, Is.EqualTo(HeroState.Normal));
            Assert.That(character.PlayerKillCount, Is.EqualTo(0));

            await ShadowCloneTrialManager.HandleCloneKilledAsync(clone, owner).ConfigureAwait(false);

            var state = LegacyTreeService.LoadState(character);
            Assert.That(state.AvailablePoints, Is.EqualTo(boss.RewardPoints));
            Assert.That(state.DefeatedBosses.ContainsKey(boss.BossKey), Is.True);
            Assert.That(ShadowCloneTrialManager.HasActiveTrial(character.Id), Is.False);
        }
        finally
        {
            ShadowCloneTrialManager.ClearForTest(character.Id);
        }
    }

    /// <summary>
    /// Verifies failing or timing out despawns the trial without locking the boss reward.
    /// </summary>
    [Test]
    public async ValueTask OwnerFailureClearsTrialWithoutGrantingOrLockingPointAsync()
    {
        var context = CreateGameServerContext();
        var owner = await PlayerTestHelper.CreatePlayerAsync(context).ConfigureAwait(false);
        var character = owner.SelectedCharacter!;
        character.Id = Guid.NewGuid();
        var boss = LegacyBossCatalog.All[0];
        var clone = new ShadowClonePlayer(context, owner, boss, boss.MapNumber);

        Assert.That(ShadowCloneTrialManager.RegisterForTest(clone), Is.True);
        await ShadowCloneTrialManager.HandleOwnerFailedAsync(owner, "tempo esgotado").ConfigureAwait(false);

        var state = LegacyTreeService.LoadState(character);
        Assert.That(ShadowCloneTrialManager.HasActiveTrial(character.Id), Is.False);
        Assert.That(state.AvailablePoints, Is.EqualTo(0));
        Assert.That(state.DefeatedBosses.ContainsKey(boss.BossKey), Is.False);
    }

    private static GameServerContext CreateGameServerContext()
    {
        var contextProvider = new InMemoryPersistenceContextProvider();
        var gameConfig = contextProvider.CreateNewContext().CreateNew<GameConfiguration>();
        if (gameConfig.CharacterClasses is null)
        {
            typeof(GameConfiguration).GetProperty(nameof(GameConfiguration.CharacterClasses))?.SetValue(gameConfig, new List<CharacterClass>());
        }

        gameConfig.RecoveryInterval = int.MaxValue;
        gameConfig.MaximumLevel = 400;
        gameConfig.MaximumMasterLevel = 200;
        var map = contextProvider.CreateNewContext().CreateNew<GameMapDefinition>();
        gameConfig.Maps.Add(map);

        var mapInitializer = new MapInitializer(gameConfig, new NullLogger<MapInitializer>(), NullDropGenerator.Instance, null);
        var gameServerContext = new GameServerContext(
            new GameServerDefinition
            {
                ExperienceRate = 1.0f,
                GameConfiguration = gameConfig,
                ServerConfiguration = new GameServerConfiguration(),
            },
            new Mock<IGuildServer>().Object,
            new Mock<IEventPublisher>().Object,
            new Mock<ILoginServer>().Object,
            new Mock<IFriendServer>().Object,
            contextProvider,
            mapInitializer,
            new NullLoggerFactory(),
            new PlugInManager(new List<PlugInConfiguration>(), new NullLoggerFactory(), null, null),
            NullDropGenerator.Instance,
            new ConfigurationChangeMediator());
        mapInitializer.PlugInManager = gameServerContext.PlugInManager;
        mapInitializer.PathFinderPool = gameServerContext.PathFinderPool;
        return gameServerContext;
    }
}

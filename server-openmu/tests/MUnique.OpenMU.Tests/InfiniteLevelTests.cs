// <copyright file="InfiniteLevelTests.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Tests;

using System.Buffers.Binary;
using Microsoft.Extensions.Logging.Abstractions;
using Moq;
using MUnique.OpenMU.AttributeSystem;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameServer;
using MUnique.OpenMU.GameServer.RemoteView.Character;
using MUnique.OpenMU.Interfaces;
using MUnique.OpenMU.Persistence.InMemory;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// Unit tests for infinite cumulative leveling curve, progression past 400, dual master XP,
/// over-level XP floor, and <c>0xC1 0x3C 0xF3 0xE7</c> wire format.
/// </summary>
[TestFixture]
public class InfiniteLevelTests
{
    /// <summary>
    /// Verifies exact S6 table parity for 1..400, continuity at 400->401, strict monotonicity, and zero overflow.
    /// </summary>
    [Test]
    public void CurveParityContinuityAndNoOverflow()
    {
        var baseTable = BuildClassicSeason6Table();
        for (var level = 0; level < baseTable.Length; level++)
        {
            Assert.That(InfiniteLevelCurve.GetExperienceForLevel(baseTable, level), Is.EqualTo(baseTable[level]));
        }

        int[] checkpoints = [400, 401, 402, 500, 1000, 10_000, 100_000, 1_000_000, InfiniteLevelCurve.MaxSafeLevel];
        long prev = 0;
        foreach (var lv in checkpoints)
        {
            var exp = InfiniteLevelCurve.GetExperienceForLevel(baseTable, lv);
            Assert.That(exp, Is.GreaterThan(prev), $"Level {lv} must exceed previous checkpoint");
            Assert.That(exp, Is.LessThan(long.MaxValue), $"Level {lv} must not saturate before cap");
            prev = exp;
        }

        var (inLevel, needed) = InfiniteLevelCurve.GetLevelProgress(
            baseTable,
            500,
            InfiniteLevelCurve.GetExperienceForLevel(baseTable, 500) + 12345);
        Assert.That(inLevel, Is.EqualTo(12345UL));
        Assert.That(needed, Is.GreaterThan(12345UL));
    }

    /// <summary>
    /// Verifies leveling past 400 continuously accumulates LevelUpPoints without stopping.
    /// </summary>
    [Test]
    public async ValueTask LevelingPast400AccumulatesPointsAndLevelAsync()
    {
        var context = CreateGameServerContext(maximumLevel: 400, maximumMasterLevel: 200);
        var player = await CreatePlayerAsync(context, level: 399, isMasterClass: false).ConfigureAwait(false);
        player.SelectedCharacter!.Experience = context.GetExperienceForLevel(399);
        player.Attributes!.AddElement(new SimpleElement(5f, AggregateType.AddRaw), Stats.PointsPerLevelUp);
        player.SelectedCharacter.LevelUpPoints = 0;

        var targetExp = context.GetExperienceForLevel(405) + 100;
        var toGain = (int)(targetExp - player.SelectedCharacter.Experience);
        await player.AddExperienceAsync(toGain, null).ConfigureAwait(false);

        Assert.That((int)player.Attributes[Stats.Level], Is.EqualTo(405));
        Assert.That(player.SelectedCharacter.LevelUpPoints, Is.EqualTo(6 * 5));
    }

    /// <summary>
    /// Verifies a 3rd-class character at level 400 earns both normal infinite XP and master XP.
    /// </summary>
    [Test]
    public async ValueTask MasterClassAt400EarnsNormalAndMasterExperienceAsync()
    {
        var context = CreateGameServerContext(maximumLevel: 400, maximumMasterLevel: 200);
        var player = await CreatePlayerAsync(context, level: 400, isMasterClass: true).ConfigureAwait(false);
        player.SelectedCharacter!.Experience = context.GetExperienceForLevel(401) - 1;
        player.SelectedCharacter.MasterExperience = 0;
        player.Attributes!.AddElement(new SimpleElement(7f, AggregateType.AddRaw), Stats.PointsPerLevelUp);

        var killed = CreateKilledObject(level: 120);
        var gained = await player.AddExpAfterKillAsync(killed.Object).ConfigureAwait(false);

        Assert.That(gained, Is.GreaterThan(0));
        Assert.That((int)player.Attributes[Stats.Level], Is.GreaterThanOrEqualTo(401));
        Assert.That(player.SelectedCharacter.LevelUpPoints, Is.GreaterThanOrEqualTo(7));
        Assert.That(player.SelectedCharacter.MasterExperience, Is.GreaterThan(0));
    }

    /// <summary>
    /// Verifies killer levels above 400 do not suffer further XP collapse beyond the classic 400 baseline.
    /// </summary>
    [Test]
    public void BaseExperiencePenaltyCapsAtClassicMaxLevel()
    {
        var monster = CreateKilledObject(level: 100).Object;
        var expAt400 = monster.CalculateBaseExperience(400f);
        var expAt500 = monster.CalculateBaseExperience(500f);
        var expAt5000 = monster.CalculateBaseExperience(5000f);

        Assert.That(expAt500, Is.EqualTo(expAt400).Within(0.001));
        Assert.That(expAt5000, Is.EqualTo(expAt400).Within(0.001));
    }

    /// <summary>
    /// Verifies the 60-byte <c>0xC1 0x3C 0xF3 0xE7</c> wire format for values beyond 16-bit and 32-bit limits.
    /// </summary>
    [Test]
    public void SyncPacketWireLayoutIsExact()
    {
        Span<byte> buf = stackalloc byte[InfiniteLevelPacketExtensions.PacketLength];
        var written = InfiniteLevelPacketExtensions.WriteSyncPacket(
            buf,
            level: 70_000u,
            levelUpPoints: 350_000u,
            expInLevel: 5_000_000_000UL,
            expNeededInLevel: 10_000_000_000UL,
            strength: 80_000u,
            agility: 75_000u,
            vitality: 66_000u,
            energy: 90_000u,
            leadership: 70_000u,
            maxHealth: 250_000u,
            maxMana: 180_000u,
            flags: InfiniteLevelPacketExtensions.FlagInfiniteEnabled | InfiniteLevelPacketExtensions.FlagMasterClass);

        Assert.That(written, Is.EqualTo(60));
        Assert.That(buf[0], Is.EqualTo(0xC1));
        Assert.That(buf[1], Is.EqualTo(60));
        Assert.That(buf[2], Is.EqualTo(0xF3));
        Assert.That(buf[3], Is.EqualTo(0xE7));
        Assert.That(BinaryPrimitives.ReadUInt32LittleEndian(buf.Slice(4, 4)), Is.EqualTo(70_000u));
        Assert.That(BinaryPrimitives.ReadUInt32LittleEndian(buf.Slice(8, 4)), Is.EqualTo(350_000u));
        Assert.That(BinaryPrimitives.ReadUInt64LittleEndian(buf.Slice(12, 8)), Is.EqualTo(5_000_000_000UL));
        Assert.That(BinaryPrimitives.ReadUInt64LittleEndian(buf.Slice(20, 8)), Is.EqualTo(10_000_000_000UL));
        Assert.That(BinaryPrimitives.ReadUInt32LittleEndian(buf.Slice(28, 4)), Is.EqualTo(80_000u));
        Assert.That(BinaryPrimitives.ReadUInt32LittleEndian(buf.Slice(48, 4)), Is.EqualTo(250_000u));
        Assert.That(BinaryPrimitives.ReadUInt32LittleEndian(buf.Slice(56, 4)), Is.EqualTo(3u));
    }

    private static long[] BuildClassicSeason6Table()
    {
        var table = new long[402];
        for (var level = 1; level < table.Length; level++)
        {
            long lv = level;
            long val = 10L * (lv + 8) * (lv - 1) * (lv - 1);
            if (level >= 256)
            {
                val += 1000L * (lv - 247) * (lv - 256) * (lv - 256);
            }

            table[level] = val;
        }

        return table;
    }

    private static GameServerContext CreateGameServerContext(short maximumLevel, short maximumMasterLevel)
    {
        var contextProvider = new InMemoryPersistenceContextProvider();
        var gameConfig = contextProvider.CreateNewContext().CreateNew<GameConfiguration>();
        if (gameConfig.CharacterClasses is null)
        {
            typeof(GameConfiguration).GetProperty(nameof(GameConfiguration.CharacterClasses))?.SetValue(gameConfig, new List<CharacterClass>());
        }

        gameConfig.ExperienceRate = 1.0f;
        gameConfig.MasterExperienceRate = 1.0f;
        gameConfig.MaximumLevel = maximumLevel;
        gameConfig.MaximumMasterLevel = maximumMasterLevel;
        gameConfig.MinimumMonsterLevelForMasterExperience = 1;
        gameConfig.PreventExperienceOverflow = false;
        gameConfig.RecoveryInterval = int.MaxValue;
        var map = contextProvider.CreateNewContext().CreateNew<GameMapDefinition>();
        map.ExpMultiplier = 1.0f;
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

    private static async ValueTask<Player> CreatePlayerAsync(GameServerContext context, int level, bool isMasterClass)
    {
        var player = await PlayerTestHelper.CreatePlayerAsync(context).ConfigureAwait(false);
        player.SelectedCharacter!.CharacterClass!.IsMasterClass = isMasterClass;
        player.Attributes![Stats.Level] = level;
        player.Attributes[Stats.MasterLevel] = 0;
        player.Attributes.AddElement(new SimpleElement(level, AggregateType.AddRaw), Stats.TotalLevel);
        player.Attributes.AddElement(new SimpleElement(1.0f, AggregateType.AddRaw), Stats.ExperienceRate);
        player.Attributes.AddElement(new SimpleElement(1.0f, AggregateType.AddRaw), Stats.MasterExperienceRate);
        player.Attributes[Stats.MasterPointsPerLevelUp] = 1;
        return player;
    }

    private static Mock<IAttackable> CreateKilledObject(float level)
    {
        var attrs = new Mock<IAttributeSystem>();
        attrs.Setup(a => a[Stats.Level]).Returns(level);
        var killed = new Mock<IAttackable>();
        killed.SetupGet(x => x.Attributes).Returns(attrs.Object);
        killed.SetupGet(x => x.CurrentMap).Returns((GameMap?)null);
        return killed;
    }
}

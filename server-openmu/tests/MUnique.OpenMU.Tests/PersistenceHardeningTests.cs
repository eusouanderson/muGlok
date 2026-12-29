// <copyright file="PersistenceHardeningTests.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Tests;

using System.Threading;
using Moq;
using MUnique.OpenMU.DataModel;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.NPC;
using MUnique.OpenMU.GameLogic.PlayerActions;
using MUnique.OpenMU.GameLogic.PlayerActions.ItemConsumeActions;
using MUnique.OpenMU.GameLogic.PlayerActions.Items;
using MUnique.OpenMU.Persistence;

/// <summary>
/// Tests verifying immediate <see cref="Player.SaveProgressAsync"/> calls on Vault moves,
/// Vault closing, and Jewel item upgrades (<c>TASK-247</c>).
/// </summary>
[TestFixture]
public class PersistenceHardeningTests
{
    /// <summary>
    /// Moving an item from inventory into the vault must save progress immediately.
    /// </summary>
    [Test]
    public async ValueTask MoveItemToVaultSavesImmediatelyAsync()
    {
        var (player, saveCount) = await CreateTrackedPlayerAsync(withVault: true).ConfigureAwait(false);
        var item = CreateItem(CreateDefinition(1, 1, 1), level: 0);
        await player.Inventory!.AddItemAsync(12, item).ConfigureAwait(false);
        saveCount.Value = 0;

        var action = new MoveItemAction();
        await action.MoveItemAsync(player, 12, Storages.Inventory, 0, Storages.Vault).ConfigureAwait(false);

        Assert.That(player.Vault!.GetItem(0), Is.SameAs(item));
        Assert.That(saveCount.Value, Is.GreaterThanOrEqualTo(1));
    }

    /// <summary>
    /// Moving an item purely within the inventory must NOT trigger an immediate DB write.
    /// </summary>
    [Test]
    public async ValueTask MoveItemWithinInventoryDoesNotForceSaveAsync()
    {
        var (player, saveCount) = await CreateTrackedPlayerAsync(withVault: false).ConfigureAwait(false);
        var item = CreateItem(CreateDefinition(1, 1, 1), level: 0);
        await player.Inventory!.AddItemAsync(12, item).ConfigureAwait(false);
        saveCount.Value = 0;

        var action = new MoveItemAction();
        await action.MoveItemAsync(player, 12, Storages.Inventory, 13, Storages.Inventory).ConfigureAwait(false);

        Assert.That(player.Inventory.GetItem(13), Is.SameAs(item));
        Assert.That(saveCount.Value, Is.EqualTo(0));
    }

    /// <summary>
    /// Closing a Vault NPC dialog must save progress immediately.
    /// </summary>
    [Test]
    public async ValueTask ClosingVaultDialogSavesImmediatelyAsync()
    {
        var (player, saveCount) = await CreateTrackedPlayerAsync(withVault: true).ConfigureAwait(false);
        saveCount.Value = 0;

        var closeAction = new CloseNpcDialogAction();
        await closeAction.CloseNpcDialogAsync(player).ConfigureAwait(false);

        Assert.That(player.Vault, Is.Null);
        Assert.That(saveCount.Value, Is.GreaterThanOrEqualTo(1));
    }

    /// <summary>
    /// Upgrading an item with a Bless jewel must save progress immediately.
    /// </summary>
    [Test]
    public async ValueTask JewelUpgradeSavesImmediatelyAsync()
    {
        var (player, saveCount) = await CreateTrackedPlayerAsync(withVault: false).ConfigureAwait(false);
        var jewelDef = CreateDefinition(1, 1, 1);
        jewelDef.Group = 14;
        jewelDef.Number = 13;
        var jewel = CreateItem(jewelDef, level: 0);

        var targetDef = CreateDefinition(1, 2, 1);
        targetDef.MaximumItemLevel = 15;
        var slotType = new Mock<ItemSlotType>();
        slotType.Setup(s => s.ItemSlots).Returns(new List<int> { 0 });
        targetDef.ItemSlot = slotType.Object;
        targetDef.BasePowerUpAttributes.Add(new ItemBasePowerUpDefinition { TargetAttribute = Stats.DefenseBase, BaseValue = 5 });
        var target = CreateItem(targetDef, level: 0);

        await player.Inventory!.AddItemAsync(12, jewel).ConfigureAwait(false);
        await player.Inventory.AddItemAsync(14, target).ConfigureAwait(false);
        saveCount.Value = 0;

        var handler = new BlessJewelConsumeHandlerPlugIn();
        var ok = await handler.ConsumeItemAsync(player, jewel, target, FruitUsage.Undefined).ConfigureAwait(false);

        Assert.That(ok, Is.True);
        Assert.That(target.Level, Is.EqualTo(1));
        Assert.That(saveCount.Value, Is.GreaterThanOrEqualTo(1));
    }

    private static async ValueTask<(Player Player, Counter SaveCount)> CreateTrackedPlayerAsync(bool withVault)
    {
        var player = await PlayerTestHelper.CreatePlayerAsync().ConfigureAwait(false);
        var inner = player.PersistenceContext;
        var saveCount = new Counter();

        var spy = new Mock<IPlayerContext>();
        spy.Setup(c => c.SaveChangesAsync(It.IsAny<CancellationToken>()))
            .Returns((CancellationToken ct) =>
            {
                saveCount.Value++;
                return inner.SaveChangesAsync(ct);
            });
        spy.Setup(c => c.CreateNew<Item>())
            .Returns(() => inner.CreateNew<Item>());
        spy.Setup(c => c.DeleteAsync<Item>(It.IsAny<Item>()))
            .Returns((Item i) => inner.DeleteAsync(i));

        typeof(Player).GetField("<PersistenceContext>k__BackingField", System.Reflection.BindingFlags.Instance | System.Reflection.BindingFlags.NonPublic)!.SetValue(player, spy.Object);

        if (withVault)
        {
            var vaultStorage = new Mock<ItemStorage>();
            vaultStorage.SetupAllProperties();
            vaultStorage.Setup(s => s.Items).Returns(new List<Item>());
            player.Account!.Vault = vaultStorage.Object;
            player.Vault = new Storage(InventoryConstants.WarehouseSize, vaultStorage.Object);
            player.IsVaultLocked = false;

            var npcDef = new Mock<MonsterDefinition>();
            npcDef.SetupAllProperties();
            npcDef.Setup(m => m.ItemCraftings).Returns(new List<MUnique.OpenMU.DataModel.Configuration.ItemCrafting.ItemCrafting>());
            npcDef.Object.Number = 240;
            npcDef.Object.Designation = "Safety Guardian";
            npcDef.Object.NpcWindow = NpcWindow.VaultStorage;
            player.OpenedNpc = new NonPlayerCharacter(new MonsterSpawnArea(), npcDef.Object, player.CurrentMap!);
            await player.PlayerState.TryAdvanceToAsync(PlayerState.NpcDialogOpened).ConfigureAwait(false);
        }

        return (player, saveCount);
    }

    private static ItemDefinition CreateDefinition(byte width, byte height, byte durability)
    {
        var def = new Mock<ItemDefinition>();
        def.SetupAllProperties();
        def.Setup(d => d.BasePowerUpAttributes).Returns(new List<ItemBasePowerUpDefinition>());
        def.Setup(d => d.PossibleItemOptions).Returns(new List<ItemOptionDefinition>());
        def.Setup(d => d.PossibleItemSetGroups).Returns(new List<ItemSetGroup>());
        def.Setup(d => d.QualifiedCharacters).Returns(new List<CharacterClass>());
        def.Setup(d => d.DropItems).Returns(new List<ItemDropItemGroup>());
        def.Setup(d => d.Requirements).Returns(new List<AttributeRequirement>());
        def.Object.Width = width;
        def.Object.Height = height;
        def.Object.Durability = durability;
        def.Object.MaximumItemLevel = 15;
        def.Object.Group = 12;
        def.Object.Number = 1;
        def.Object.Name = "TestItem";
        def.Object.StorageLimitPerCharacter = 0;
        def.Object.DropsFromMonsters = false;
        def.Object.IsAmmunition = false;
        return def.Object;
    }

    private static Item CreateItem(ItemDefinition definition, byte level)
    {
        var item = new Mock<Item>();
        item.SetupAllProperties();
        item.Setup(i => i.ItemOptions).Returns(new List<ItemOptionLink>());
        item.Setup(i => i.ItemSetGroups).Returns(new List<ItemOfItemSet>());
        item.Object.Definition = definition;
        item.Object.Level = level;
        item.Object.Durability = definition.Durability;
        return item.Object;
    }

    private sealed class Counter
    {
        public int Value { get; set; }
    }
}

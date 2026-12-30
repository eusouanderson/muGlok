// <copyright file="AncientTestShopPricePlugInTests.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Tests;

using Moq;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic.NPC;
using MUnique.OpenMU.GameLogic.PlayerActions.Items;
using MUnique.OpenMU.GameLogic.PlugIns;
using MUnique.OpenMU.GameLogic.Views.Inventory;

/// <summary>
/// Unit and integration tests for <see cref="AncientTestShopPricePlugIn"/>.
/// </summary>
[TestFixture]
public class AncientTestShopPricePlugInTests
{
    private const byte StoreSlot = 0;

    /// <summary>
    /// Verifies that the plug-in overrides prices to 1 Zen only for Ancient Full test merchants.
    /// </summary>
    [TestCase("Ancient Full #1 (Agnis-Chrono)", true)]
    [TestCase("Ancient Full #6 (Warrior)||de=Ancient", true)]
    [TestCase("ancient full #2 (berserker)", true)]
    [TestCase("Hanzo the Blacksmith", false)]
    [TestCase("Potion Girl Amy", false)]
    [TestCase("", false)]
    public async ValueTask BeforePurchaseSetsOneZenOnlyForAncientTestMerchantsAsync(string designation, bool expectedOverride)
    {
        var plugIn = new AncientTestShopPricePlugIn();
        var item = CreateExpensiveItem();
        var merchant = CreateMerchant(designation, item);
        var args = new NpcItemPurchaseArgs(item);

        await plugIn.BeforePurchaseAsync(null!, merchant, args).ConfigureAwait(false);

        Assert.That(args.Price, Is.EqualTo(expectedOverride ? 1L : null));
    }

    /// <summary>
    /// Verifies end-to-end with <see cref="BuyNpcItemAction"/> that a player with 1 Zen can purchase
    /// an expensive item from an Ancient Full test merchant and ends up with 0 Zen.
    /// </summary>
    [Test]
    public async ValueTask BuyNpcItemActionChargesExactlyOneZenForAncientTestMerchantAsync()
    {
        var player = await PlayerTestHelper.CreatePlayerAsync().ConfigureAwait(false);
        player.GameContext.PlugInManager.RegisterPlugInAtPlugInPoint<INpcItemPurchasePlugIn>(new AncientTestShopPricePlugIn());
        player.Money = 1;

        var storeItem = CreateExpensiveItem();
        storeItem.ItemSlot = StoreSlot;
        player.OpenedNpc = CreateMerchant("Ancient Full #1 (Agnis-Chrono)", storeItem);

        await new BuyNpcItemAction().BuyItemAsync(player, StoreSlot).ConfigureAwait(false);

        Assert.That(player.Money, Is.EqualTo(0));
        Assert.That(player.Inventory!.Items.Count(), Is.EqualTo(1));
        Mock.Get(player.ViewPlugIns.GetPlugIn<INpcItemBoughtPlugIn>()!).Verify(p => p.NpcItemBoughtAsync(It.IsAny<Item>()), Times.Once);
        Mock.Get(player.ViewPlugIns.GetPlugIn<IBuyNpcItemFailedPlugIn>()!).Verify(p => p.BuyNpcItemFailedAsync(), Times.Never);
    }

    private static NonPlayerCharacter CreateMerchant(string designation, Item storeItem)
    {
        var store = new Mock<ItemStorage>();
        store.SetupAllProperties();
        store.Setup(s => s.Items).Returns(new List<Item> { storeItem });
        return new NonPlayerCharacter(
            null!,
            new MonsterDefinition
            {
                Designation = designation,
                MerchantStore = store.Object,
            },
            null!);
    }

    private static Item CreateExpensiveItem()
    {
        var def = new ItemDefinition
        {
            Group = 7,
            Number = 26,
            DropLevel = 60,
            Width = 2,
            Height = 2,
            Durability = 50,
            MaximumItemLevel = 15,
        };
        var item = new Mock<Item>();
        item.SetupAllProperties();
        item.Setup(i => i.ItemOptions).Returns(new List<ItemOptionLink>());
        item.Setup(i => i.ItemSetGroups).Returns(new List<ItemOfItemSet>());
        item.Object.Definition = def;
        item.Object.Level = 15;
        item.Object.Durability = 50;
        return item.Object;
    }
}

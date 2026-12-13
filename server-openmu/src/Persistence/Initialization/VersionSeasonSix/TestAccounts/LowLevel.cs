// <copyright file="LowLevel.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.TestAccounts;

using MUnique.OpenMU.DataModel;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.Persistence.Initialization.CharacterClasses;
using MUnique.OpenMU.Persistence.Initialization.Items;

/// <summary>
/// Initializer for an account with low level characters.
/// </summary>
internal class LowLevel : AccountInitializerBase
{
    /// <summary>
    /// Initializes a new instance of the <see cref="LowLevel"/> class.
    /// </summary>
    /// <param name="context">The context.</param>
    /// <param name="gameConfiguration">The game configuration.</param>
    /// <param name="accountName">Name of the account.</param>
    /// <param name="level">The level.</param>
    public LowLevel(IContext context, GameConfiguration gameConfiguration, string accountName, int level)
        : base(context, gameConfiguration, accountName, level)
    {
    }

    /// <inheritdoc/>
    protected override Character CreateDarkLord()
    {
        var character = this.CreateCharacter(this.AccountName + "Dl", CharacterClassNumber.DarkLord, this.Level, 3);
        character.Inventory!.Items.Add(this.CreateSmallAxe(0));
        character.Inventory.Items.Add(this.CreateArmorItem(52, 5, 8)); // Leather Armor
        character.Inventory.Items.Add(this.CreateArmorItem(49, 5, 9)); // Leather Pants
        character.Inventory.Items.Add(this.CreateArmorItem(63, 5, 10, Stats.DamageReflection)); // Leather Gloves
        character.Inventory.Items.Add(this.CreateArmorItem(65, 5, 11, Stats.DamageReflection)); // Leather Boots
        this.AddTestJewelsAndPotions(character.Inventory);
        return character;
    }

    /// <inheritdoc/>
    protected override Character CreateKnight()
    {
        var character = this.CreateCharacter(this.AccountName + "Dk", CharacterClassNumber.DarkKnight, this.Level, 0);
        character.Inventory!.Items.Add(this.CreateSmallAxe(0));
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.ArmorSlot, 5, 8)); // Leather Armor
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.HelmSlot, 5, 7)); // Leather Helm
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.PantsSlot, 5, 9)); // Leather Pants
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.GlovesSlot, 5, 10, Stats.DamageReflection)); // Leather Gloves
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.BootsSlot, 5, 11, Stats.DamageReflection)); // Leather Boots
        this.AddTestJewelsAndPotions(character.Inventory);
        this.AddPets(character.Inventory);
        return character;
    }

    /// <inheritdoc/>
    protected override Character CreateElf()
    {
        var character = this.CreateCharacter(this.AccountName + "Elf", CharacterClassNumber.FairyElf, this.Level, 2);
        character.Attributes.First(a => a.Definition == Stats.BaseStrength).Value += 20;
        character.Attributes.First(a => a.Definition == Stats.BaseAgility).Value += 30;

        character.Inventory!.Items.Add(this.CreateShortBow(1));
        character.Inventory.Items.Add(this.CreateArrows(0));
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.ArmorSlot, 10, 8)); // Vine Armor
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.HelmSlot, 10, 7)); // Vine Helm
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.PantsSlot, 10, 9)); // Vine Pants
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.GlovesSlot, 10, 10)); // Vine Gloves
        character.Inventory.Items.Add(this.CreateArmorItem(InventoryConstants.BootsSlot, 10, 11)); // Vine Boots

        character.Inventory.Items.Add(this.CreateOrb(67, 8)); // Healing Orb
        character.Inventory.Items.Add(this.CreateOrb(75, 9)); // Defense Orb
        character.Inventory.Items.Add(this.CreateOrb(68, 10)); // Damage Orb
        this.AddElfItems(character.Inventory);
        return character;
    }

    /// <inheritdoc/>
    protected override Character CreateWizard()
    {
        var character = this.CreateCharacter(this.AccountName + "Dw", CharacterClassNumber.DarkWizard, this.Level, 1);
        character.Inventory!.Items.Add(this.CreateSkullStaff(0));
        character.Inventory.Items.Add(this.CreateArmorItem(52, 2, 8)); // Pad Armor
        character.Inventory.Items.Add(this.CreateArmorItem(47, 2, 7)); // Pad Helm
        character.Inventory.Items.Add(this.CreateArmorItem(49, 2, 9)); // Pad Pants
        character.Inventory.Items.Add(this.CreateArmorItem(63, 2, 10)); // Pad Gloves
        character.Inventory.Items.Add(this.CreateArmorItem(65, 2, 11)); // Pad Boots
        this.AddTestJewelsAndPotions(character.Inventory);
        return character;
    }

    /// <inheritdoc/>
    protected override Character? CreateMagicGladiator()
    {
        if (this.AccountName != "test0")
        {
            return null;
        }

        var character = this.CreateCharacter("test0Full", CharacterClassNumber.BladeMaster, 400, 4);
        character.Attributes.First(a => a.Definition == Stats.BaseStrength).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseAgility).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseVitality).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseEnergy).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.MasterLevel).Value = 200;
        character.MasterLevelUpPoints = 200;
        character.LevelUpPoints = 0;
        character.Inventory!.Money = 1_000_000_000;

        // Best Season 6 Blade Master Weapons: Archangel Sword +15 +16 +Luck +Skill +Full Exc & Bone Blade +15 +16 +Luck +Skill +Full Exc
        var leftWeapon = this.CreateWeapon(InventoryConstants.LeftHandSlot, 0, 19, 15, 4, true, true);
        this.AddAllOptionsOfType(leftWeapon, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(leftWeapon);

        var rightWeapon = this.CreateWeapon(InventoryConstants.RightHandSlot, 0, 22, 15, 4, true, true);
        this.AddAllOptionsOfType(rightWeapon, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(rightWeapon);

        // Best Season 6 Blade Master Set: Dragon Knight +15 +16 +Luck +Full Excellent
        byte[] armorGroups = { 7, 8, 9, 10, 11 };
        byte[] armorSlots =
        {
            InventoryConstants.HelmSlot,
            InventoryConstants.ArmorSlot,
            InventoryConstants.PantsSlot,
            InventoryConstants.GlovesSlot,
            InventoryConstants.BootsSlot,
        };
        for (int i = 0; i < armorGroups.Length; i++)
        {
            var piece = this.CreateArmorItem(armorSlots[i], 29, armorGroups[i], null, 15, 4, true);
            this.AddAllOptionsOfType(piece, ItemOptionTypes.Excellent);
            character.Inventory.Items.Add(piece);
        }

        // Best 3rd Wings: Wing of Storm +15 +16 +Luck +All Wing Options
        var wings = this.CreateWings(InventoryConstants.WingsSlot, 36, 15);
        this.AddAllOptionsOfType(wings, ItemOptionTypes.Wing);
        this.AddSingleOptionOfType(wings, ItemOptionTypes.Luck, 0);
        this.AddSingleOptionOfType(wings, ItemOptionTypes.Option, 4);
        character.Inventory.Items.Add(wings);

        // Full Excellent Jewellery & Gold Fenrir
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.PendantSlot, 13)); // Pendant of Fire
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring1Slot, 8)); // Ring of Ice
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring2Slot, 9)); // Ring of Poison
        character.Inventory.Items.Add(this.CreateFenrir(InventoryConstants.PetSlot, ItemOptionTypes.GoldFenrir));

        this.AddDarkKnightItems(character.Inventory);
        this.AddTestJewelsAndPotions(character.Inventory);
        return character;
    }

    private void AddAllOptionsOfType(Item item, ItemOptionType optionType)
    {
        if (item.Definition is null)
        {
            return;
        }

        foreach (var possibleOption in item.Definition.PossibleItemOptions
            .SelectMany(o => o.PossibleOptions)
            .Where(o => o.OptionType == optionType))
        {
            if (item.ItemOptions.Any(existing => existing.ItemOption == possibleOption))
            {
                continue;
            }

            var optionLink = this.Context.CreateNew<ItemOptionLink>();
            optionLink.ItemOption = possibleOption;
            item.ItemOptions.Add(optionLink);
        }
    }

    private void AddSingleOptionOfType(Item item, ItemOptionType optionType, int level)
    {
        if (item.Definition is null)
        {
            return;
        }

        var possibleOption = item.Definition.PossibleItemOptions
            .SelectMany(o => o.PossibleOptions)
            .FirstOrDefault(o => o.OptionType == optionType);
        if (possibleOption is null || item.ItemOptions.Any(existing => existing.ItemOption == possibleOption))
        {
            return;
        }

        var optionLink = this.Context.CreateNew<ItemOptionLink>();
        optionLink.ItemOption = possibleOption;
        optionLink.Level = level;
        item.ItemOptions.Add(optionLink);
    }

    private Item CreateSkullStaff(byte itemSlot)
    {
        var skullStaff = this.Context.CreateNew<Item>();
        skullStaff.Definition = this.GameConfiguration.Items.FirstOrDefault(def => def.Group == 5 && def.Number == 0); // skull staff
        skullStaff.Durability = skullStaff.Definition?.Durability ?? 0;
        skullStaff.ItemSlot = itemSlot;
        return skullStaff;
    }

    private Item CreateSmallAxe(byte itemSlot)
    {
        var smallAxe = this.Context.CreateNew<Item>();
        smallAxe.Definition = this.GameConfiguration.Items.FirstOrDefault(def => def.Group == 1 && def.Number == 0); // small axe
        smallAxe.Durability = smallAxe.Definition?.Durability ?? 0;
        smallAxe.ItemSlot = itemSlot;
        return smallAxe;
    }

    private Item CreateShortBow(byte itemSlot)
    {
        var shortBow = this.Context.CreateNew<Item>();
        shortBow.Definition = this.GameConfiguration.Items.FirstOrDefault(def => def.Group == 4 && def.Number == 0); // short bow
        shortBow.Durability = shortBow.Definition?.Durability ?? 0;
        shortBow.ItemSlot = itemSlot;
        return shortBow;
    }
}
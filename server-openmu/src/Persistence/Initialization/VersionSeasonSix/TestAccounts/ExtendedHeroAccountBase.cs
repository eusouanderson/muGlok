// <copyright file="ExtendedHeroAccountBase.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.TestAccounts;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.Persistence.Initialization.CharacterClasses;

/// <summary>
/// Shared helper base for showcase accounts hosting the extended MuGlok classes (#10-#16).
/// </summary>
internal abstract class ExtendedHeroAccountBase : AccountInitializerBase
{
    protected ExtendedHeroAccountBase(IContext context, GameConfiguration gameConfiguration, string accountName)
        : base(context, gameConfiguration, accountName, 400)
    {
    }

    protected sealed record ShowcaseLoadout(
        string Name,
        CharacterClassNumber ClassNumber,
        byte Slot,
        (byte Group, byte Number) MainWeapon,
        (byte Group, byte Number)? OffHandItem,
        bool OffHandIsWeapon,
        short BloodangelSetNumber,
        byte WingNumber,
        short StarterSetNumber,
        (byte Group, byte Number) StarterWeapon,
        (byte Group, byte Number)? StarterShield,
        byte PendantNumber,
        short[]? InitialSkills = null);

    protected Character CreateShowcaseHero(ShowcaseLoadout spec)
    {
        var character = this.CreateCharacter(spec.Name, spec.ClassNumber, 400, spec.Slot);
        character.Attributes.First(a => a.Definition == Stats.BaseStrength).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseAgility).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseVitality).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseEnergy).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.MasterLevel).Value = 200;
        character.MasterLevelUpPoints = 200;
        character.LevelUpPoints = 0;
        character.Inventory!.Money = 1_000_000_000;

        character.Inventory.Items.Add(this.CreateFullExcWeapon(InventoryConstants.LeftHandSlot, spec.MainWeapon.Group, spec.MainWeapon.Number));
        if (spec.OffHandItem is { } off)
        {
            if (spec.OffHandIsWeapon)
            {
                character.Inventory.Items.Add(this.CreateFullExcWeapon(InventoryConstants.RightHandSlot, off.Group, off.Number));
            }
            else
            {
                var shield = this.CreateArmorItem(InventoryConstants.RightHandSlot, off.Number, off.Group, null, 15, 4, true);
                this.AddAllOptionsOfType(shield, ItemOptionTypes.Excellent);
                character.Inventory.Items.Add(shield);
            }
        }

        this.AddFullExcArmorSet(
            character.Inventory,
            spec.BloodangelSetNumber,
            new byte[] { 7, 8, 9, 10, 11 },
            new byte[]
            {
                InventoryConstants.HelmSlot,
                InventoryConstants.ArmorSlot,
                InventoryConstants.PantsSlot,
                InventoryConstants.GlovesSlot,
                InventoryConstants.BootsSlot,
            });
        character.Inventory.Items.Add(this.CreateFullWing(InventoryConstants.WingsSlot, spec.WingNumber));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.PendantSlot, spec.PendantNumber));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring1Slot, 8));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring2Slot, 9));
        character.Inventory.Items.Add(this.CreateFenrir(InventoryConstants.PetSlot, ItemOptionTypes.GoldFenrir));

        // Bag rows 0..3: starter set (2x2) + starter weapon (@ 30) + optional shield (@ 32)
        this.AddFullExcArmorSet(
            character.Inventory,
            spec.StarterSetNumber,
            new byte[] { 7, 8, 9, 10, 11 },
            new byte[] { 12, 14, 16, 18, 28 });
        character.Inventory.Items.Add(this.CreateFullExcWeapon(30, spec.StarterWeapon.Group, spec.StarterWeapon.Number));
        if (spec.StarterShield is { } stShield)
        {
            var bagShield = this.CreateArmorItem(32, stShield.Number, stShield.Group, null, 15, 4, true);
            this.AddAllOptionsOfType(bagShield, ItemOptionTypes.Excellent);
            character.Inventory.Items.Add(bagShield);
        }

        // Bag row 7 (slots 68..75): jewels & potions
        character.Inventory.Items.Add(this.CreateSimpleItem(68, 14, 13));
        character.Inventory.Items.Add(this.CreateSimpleItem(69, 14, 14));
        character.Inventory.Items.Add(this.CreateSimpleItem(70, 14, 16));
        character.Inventory.Items.Add(this.CreateSimpleItem(71, 12, 15));
        character.Inventory.Items.Add(this.CreateSimpleItem(72, 14, 3, 3));
        character.Inventory.Items.Add(this.CreateSimpleItem(73, 14, 3, 3));
        character.Inventory.Items.Add(this.CreateSimpleItem(74, 14, 6, 3));
        character.Inventory.Items.Add(this.CreateSimpleItem(75, 14, 6, 3));

        if (spec.InitialSkills is { Length: > 0 })
        {
            foreach (var skillId in spec.InitialSkills)
            {
                if (character.LearnedSkills.Any(s => s.Skill?.Number == skillId))
                {
                    continue;
                }

                var skillDef = this.GameConfiguration.Skills.FirstOrDefault(s => s.Number == skillId);
                if (skillDef is not null)
                {
                    var entry = this.Context.CreateNew<SkillEntry>();
                    entry.Skill = skillDef;
                    entry.Level = 0;
                    character.LearnedSkills.Add(entry);
                }
            }
        }

        return character;
    }

    private Item CreateSimpleItem(byte slot, byte group, byte number, double durability = 1)
    {
        var item = this.Context.CreateNew<Item>();
        item.Definition = this.GameConfiguration.Items.First(def => def.Group == group && def.Number == number);
        item.Durability = durability;
        item.ItemSlot = slot;
        return item;
    }

    private void AddFullExcArmorSet(ItemStorage storage, short setNumber, byte[] groups, byte[] slots)
    {
        for (int i = 0; i < groups.Length; i++)
        {
            var piece = this.CreateArmorItem(slots[i], setNumber, groups[i], null, 15, 4, true);
            this.AddAllOptionsOfType(piece, ItemOptionTypes.Excellent);
            storage.Items.Add(piece);
        }
    }

    private Item CreateFullExcWeapon(byte slot, byte group, byte number)
    {
        var weapon = this.CreateWeapon(slot, group, number, 15, 4, true, true);
        this.AddAllOptionsOfType(weapon, ItemOptionTypes.Excellent);
        return weapon;
    }

    private Item CreateFullWing(byte slot, byte number)
    {
        var wings = this.CreateWings(slot, number, 15);
        this.AddAllOptionsOfType(wings, ItemOptionTypes.Wing);
        this.AddSingleOptionOfType(wings, ItemOptionTypes.Luck, 0);
        this.AddSingleOptionOfType(wings, ItemOptionTypes.Option, 4);
        return wings;
    }

    private void AddAllOptionsOfType(Item item, ItemOptionType optionType)
    {
        if (item.Definition is null)
        {
            return;
        }

        foreach (var option in item.Definition.PossibleItemOptions.SelectMany(o => o.PossibleOptions).Where(o => o.OptionType == optionType))
        {
            var optionLink = this.Context.CreateNew<ItemOptionLink>();
            optionLink.ItemOption = option;
            item.ItemOptions.Add(optionLink);
        }
    }

    private void AddSingleOptionOfType(Item item, ItemOptionType optionType, int optionLevel)
    {
        if (item.Definition is null)
        {
            return;
        }

        foreach (var option in item.Definition.PossibleItemOptions.SelectMany(o => o.PossibleOptions).Where(o => o.OptionType == optionType && o.LevelDependentOptions.Any(l => l.Level == optionLevel)))
        {
            var optionLink = this.Context.CreateNew<ItemOptionLink>();
            optionLink.ItemOption = option;
            item.ItemOptions.Add(optionLink);
            break;
        }
    }
}

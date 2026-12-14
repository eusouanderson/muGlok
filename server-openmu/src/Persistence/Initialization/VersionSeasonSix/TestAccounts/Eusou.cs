// <copyright file="Eusou.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.TestAccounts;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.Persistence.Initialization.CharacterClasses;

/// <summary>
/// Initializer for the owner's account ("eusou") with a maxed Fist Master
/// character ("mama"), mirroring the full-gear template of test0Full for
/// Rage Fighters. Demo persistence is in-memory, so this initializer is what
/// makes the character survive server restarts.
/// Password of the account is its login name (initializers convention).
/// </summary>
internal class Eusou : AccountInitializerBase
{
    public Eusou(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration, "eusou", 400)
    {
        // NOTE: AddAllSkills stays false on purpose, mirroring LowLevel's
        // test0Full template. Granting every class skill broke RF skill
        // visuals in-game. Gear is the correct Rage Fighter set; its models
        // were copied from the example client (TASK-030) because this client
        // Data lacked the Phoenix Soul #73 pieces.
    }

    /// <inheritdoc />
    protected override Account CreateAccount()
    {
        var account = this.Context.CreateNew<Account>();
        account.LoginName = this.AccountName;
        account.PasswordHash = BCrypt.Net.BCrypt.HashPassword(this.AccountName);
        account.Vault = this.Context.CreateNew<ItemStorage>();

        account.Characters.Add(this.CreateMamaFull());

        foreach (var unlockableClass in this.GameConfiguration.CharacterClasses.Where(c => c.CanGetCreated && c.CreationAllowedFlag > 0))
        {
            account.UnlockedCharacterClasses.Add(unlockableClass);
        }

        return account;
    }

    private Character CreateMamaFull()
    {
        var character = this.CreateCharacter("mama", CharacterClassNumber.FistMaster, 400, 0);
        character.Attributes.First(a => a.Definition == Stats.BaseStrength).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseAgility).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseVitality).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseEnergy).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.MasterLevel).Value = 200;
        character.MasterLevelUpPoints = 200;
        character.LevelUpPoints = 0;
        character.Inventory!.Money = 1_000_000_000;

        // Correct Rage Fighter gear (TASK-030): Phoenix Soul Star + Piercing
        // Blade Glove, Phoenix Soul set. The #73 piece models were copied from
        // the example client (I:\RealMu *Male173) into the staging Data/Player
        // as *Male73 and registered in ZzzOpenData — without that they render
        // invisible in this client.
        var leftWeapon = this.CreateWeapon(InventoryConstants.LeftHandSlot, 0, 35, 15, 4, true, true);
        this.AddAllOptionsOfType(leftWeapon, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(leftWeapon);

        var rightWeapon = this.CreateWeapon(InventoryConstants.RightHandSlot, 0, 34, 15, 4, true, true);
        this.AddAllOptionsOfType(rightWeapon, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(rightWeapon);

        // Phoenix Soul set (no gloves piece exists): helm/armor/pants/boots
        byte[] armorGroups = { 7, 8, 9, 11 };
        byte[] armorSlots =
        {
            InventoryConstants.HelmSlot,
            InventoryConstants.ArmorSlot,
            InventoryConstants.PantsSlot,
            InventoryConstants.BootsSlot,
        };
        for (int i = 0; i < armorGroups.Length; i++)
        {
            var piece = this.CreateArmorItem(armorSlots[i], 73, armorGroups[i], null, 15, 4, true);
            this.AddAllOptionsOfType(piece, ItemOptionTypes.Excellent);
            character.Inventory.Items.Add(piece);
        }

        // Rage Fighter 3rd wings: Cape of Overrule +15 +16 +Luck +All Wing Options
        var wings = this.CreateWings(InventoryConstants.WingsSlot, 50, 15);
        this.AddAllOptionsOfType(wings, ItemOptionTypes.Wing);
        this.AddSingleOptionOfType(wings, ItemOptionTypes.Luck, 0);
        this.AddSingleOptionOfType(wings, ItemOptionTypes.Option, 4);
        character.Inventory.Items.Add(wings);

        // Full Excellent Jewellery & Gold Fenrir
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.PendantSlot, 13));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring1Slot, 8));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring2Slot, 9));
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

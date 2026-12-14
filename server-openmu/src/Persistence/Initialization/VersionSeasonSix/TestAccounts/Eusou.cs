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
        // visuals in-game, and Phoenix Soul items have no models in this
        // client Data (invisible gear) — so the gear below mirrors test0Full.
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

        // Gear mirrors test0Full (Blade Master) exactly: Phoenix Soul items
        // are invisible in this client Data, Dragon Knight/Archangel/Bone
        // Blade models are present and proven visible.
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

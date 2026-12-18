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
        // Password comes from the local env file (~/.config/muglok/admin.env,
        // loaded by tools/run-openmu.sh) so no credential is committed; falls
        // back to the account name (initializer convention) when unset.
        var password = Environment.GetEnvironmentVariable("OPENMU_EUSOU_PASSWORD");
        account.PasswordHash = BCrypt.Net.BCrypt.HashPassword(string.IsNullOrWhiteSpace(password) ? this.AccountName : password);
        account.Vault = this.Context.CreateNew<ItemStorage>();

        account.Characters.Add(this.CreateMamaFull());
        account.Characters.Add(this.CreateLancerFull());
        account.Characters.Add(this.CreateRuneWizFull());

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
        // Agility lowered to 1500 at the owner's request: 32767 triggered the
        // client PlaySpeed agility bug (animations ending in a single frame).
        character.Attributes.First(a => a.Definition == Stats.BaseAgility).Value = 1500;
        character.Attributes.First(a => a.Definition == Stats.BaseVitality).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseEnergy).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.MasterLevel).Value = 200;
        character.MasterLevelUpPoints = 200;
        character.LevelUpPoints = 0;
        character.Inventory!.Money = 1_000_000_000;

        // Equip Phoenix Soul (#73, BMD v15) + RF Weapons & Cape of Overrule.
        character.Inventory.Items.Add(this.CreateFullExcWeapon(InventoryConstants.LeftHandSlot, 0, 35));
        character.Inventory.Items.Add(this.CreateFullExcWeapon(InventoryConstants.RightHandSlot, 0, 34));
        this.AddFullExcArmorSet(
            character.Inventory,
            73,
            new byte[] { 7, 8, 9, 11 },
            new byte[]
            {
                InventoryConstants.HelmSlot,
                InventoryConstants.ArmorSlot,
                InventoryConstants.PantsSlot,
                InventoryConstants.BootsSlot,
            });
        character.Inventory.Items.Add(this.CreateFullWing(InventoryConstants.WingsSlot, 50));

        // Full Excellent Jewellery & Gold Fenrir
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.PendantSlot, 13));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring1Slot, 8));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring2Slot, 9));
        character.Inventory.Items.Add(this.CreateFenrir(InventoryConstants.PetSlot, ItemOptionTypes.GoldFenrir));

        // Inventory test grid (rows 0..5 = Piercing #61 BMD v15 + Cape of Fighter + all 4 RF claws; rows 6..7 = jewels/pots)
        // Row 0..2: Armor (2x3 @ 12), Helm (2x2 @ 14), Pants (2x2 @ 16), Boots (2x2 @ 18)
        this.AddFullExcArmorSet(
            character.Inventory,
            61,
            new byte[] { 8, 7, 9, 11 },
            new byte[] { 12, 14, 16, 18 });

        // Row 3..5: Cape of Fighter (2x3 @ 36), Sacred Glove (38), Holy Storm Claw (39), Piercing Blade Glove (40), Phoenix Soul Star (41)
        character.Inventory.Items.Add(this.CreateFullWing(36, 49));
        character.Inventory.Items.Add(this.CreateFullExcWeapon(38, 0, 32));
        character.Inventory.Items.Add(this.CreateFullExcWeapon(39, 0, 33));
        character.Inventory.Items.Add(this.CreateFullExcWeapon(40, 0, 34));
        character.Inventory.Items.Add(this.CreateFullExcWeapon(41, 0, 35));

        // Row 6..7 (slots 60..71): Compact jewels & potions without colliding with rows 0..5
        character.Inventory.Items.Add(this.CreateSimpleItem(60, 14, 13)); // Jewel of Bless
        character.Inventory.Items.Add(this.CreateSimpleItem(61, 14, 13));
        character.Inventory.Items.Add(this.CreateSimpleItem(62, 14, 14)); // Jewel of Soul
        character.Inventory.Items.Add(this.CreateSimpleItem(63, 14, 14));
        character.Inventory.Items.Add(this.CreateSimpleItem(64, 14, 16)); // Jewel of Life
        character.Inventory.Items.Add(this.CreateSimpleItem(65, 14, 16));
        character.Inventory.Items.Add(this.CreateSimpleItem(66, 12, 15)); // Jewel of Chaos
        character.Inventory.Items.Add(this.CreateSimpleItem(67, 12, 15));
        character.Inventory.Items.Add(this.CreateSimpleItem(68, 14, 3, 3)); // Large Healing Potion
        character.Inventory.Items.Add(this.CreateSimpleItem(69, 14, 3, 3));
        character.Inventory.Items.Add(this.CreateSimpleItem(70, 14, 6, 3)); // Large Mana Potion
        character.Inventory.Items.Add(this.CreateSimpleItem(71, 14, 6, 3));

        return character;
    }

    private Character CreateLancerFull()
    {
        var character = this.CreateCharacter("lancer", CharacterClassNumber.MirageLancer, 400, 1);
        character.Attributes.First(a => a.Definition == Stats.BaseStrength).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseAgility).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseVitality).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseEnergy).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.MasterLevel).Value = 200;
        character.MasterLevelUpPoints = 200;
        character.LevelUpPoints = 0;
        character.Inventory!.Money = 1_000_000_000;

        // Bloodangel Lance (3:19) + Bloodangel Lancer Shield (6:60) + Bloodangel Lancer Set (#105) + Wing of Storm (12:36)
        character.Inventory.Items.Add(this.CreateFullExcWeapon(InventoryConstants.LeftHandSlot, 3, 19));
        var shield = this.CreateArmorItem(InventoryConstants.RightHandSlot, 60, 6, null, 15, 4, true);
        this.AddAllOptionsOfType(shield, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(shield);
        this.AddFullExcArmorSet(
            character.Inventory,
            105,
            new byte[] { 7, 8, 9, 10, 11 },
            new byte[]
            {
                InventoryConstants.HelmSlot,
                InventoryConstants.ArmorSlot,
                InventoryConstants.PantsSlot,
                InventoryConstants.GlovesSlot,
                InventoryConstants.BootsSlot,
            });
        character.Inventory.Items.Add(this.CreateFullWing(InventoryConstants.WingsSlot, 36));

        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.PendantSlot, 13));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring1Slot, 8));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring2Slot, 9));
        character.Inventory.Items.Add(this.CreateFenrir(InventoryConstants.PetSlot, ItemOptionTypes.GoldFenrir));

        // Bag rows 0..3: Robust starter set (#91, 2x2 each) + Lapid Lance (3:13, 1x4 @ 30)
        this.AddFullExcArmorSet(
            character.Inventory,
            91,
            new byte[] { 7, 8, 9, 10, 11 },
            new byte[] { 12, 14, 16, 18, 28 });
        character.Inventory.Items.Add(this.CreateFullExcWeapon(30, 3, 13));
        character.Inventory.Items.Add(this.CreateFullExcWeapon(31, 3, 26)); // Divine Lance of the Archangel

        var smallShield = this.CreateArmorItem(32, 0, 6, null, 15, 4, true);
        this.AddAllOptionsOfType(smallShield, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(smallShield);

        var dragonSlayerShield = this.CreateArmorItem(34, 5, 6, null, 15, 4, true);
        this.AddAllOptionsOfType(dragonSlayerShield, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(dragonSlayerShield);

        var lapidShield = this.CreateArmorItem(44, 29, 6, null, 15, 4, true);
        this.AddAllOptionsOfType(lapidShield, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(lapidShield);

        var graceShield = this.CreateArmorItem(48, 40, 6, null, 15, 4, true);
        this.AddAllOptionsOfType(graceShield, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(graceShield);

        character.Inventory.Items.Add(this.CreateFullExcWeapon(50, 0, 2)); // Rapier

        // Bag row 7 (slots 68..75): Compact jewels & potions
        character.Inventory.Items.Add(this.CreateSimpleItem(68, 14, 13)); // Jewel of Bless
        character.Inventory.Items.Add(this.CreateSimpleItem(69, 14, 14)); // Jewel of Soul
        character.Inventory.Items.Add(this.CreateSimpleItem(70, 14, 16)); // Jewel of Life
        character.Inventory.Items.Add(this.CreateSimpleItem(71, 12, 15)); // Jewel of Chaos
        character.Inventory.Items.Add(this.CreateSimpleItem(72, 14, 3, 3)); // Large Healing Potion
        character.Inventory.Items.Add(this.CreateSimpleItem(73, 14, 3, 3));
        character.Inventory.Items.Add(this.CreateSimpleItem(74, 14, 6, 3)); // Large Mana Potion
        character.Inventory.Items.Add(this.CreateSimpleItem(75, 14, 6, 3));

        foreach (short skillId in new short[] { 41, 42, 43 }) // Twisting Slash, Rageful Blow, Death Stab
        {
            var skillDef = this.GameConfiguration.Skills.FirstOrDefault(s => s.Number == skillId);
            if (skillDef is not null)
            {
                var entry = this.Context.CreateNew<SkillEntry>();
                entry.Skill = skillDef;
                character.LearnedSkills.Add(entry);
            }
        }

        return character;
    }

    private Character CreateRuneWizFull()
    {
        var character = this.CreateCharacter("runewiz", CharacterClassNumber.GrandRuneMaster, 400, 2);
        character.Attributes.First(a => a.Definition == Stats.BaseStrength).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseAgility).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseVitality).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.BaseEnergy).Value = 32767;
        character.Attributes.First(a => a.Definition == Stats.MasterLevel).Value = 200;
        character.MasterLevelUpPoints = 200;
        character.LevelUpPoints = 0;
        character.Inventory!.Money = 1_000_000_000;

        // Bloodangel Rune Mace (2:32) + Bloodangel Rune Wizard Shield (6:87) + Bloodangel Rune Mage Set (#122) + Wing of Eternal (12:37)
        character.Inventory.Items.Add(this.CreateFullExcWeapon(InventoryConstants.LeftHandSlot, 2, 32));
        var shield = this.CreateArmorItem(InventoryConstants.RightHandSlot, 87, 6, null, 15, 4, true);
        this.AddAllOptionsOfType(shield, ItemOptionTypes.Excellent);
        character.Inventory.Items.Add(shield);
        this.AddFullExcArmorSet(
            character.Inventory,
            122,
            new byte[] { 7, 8, 9, 10, 11 },
            new byte[]
            {
                InventoryConstants.HelmSlot,
                InventoryConstants.ArmorSlot,
                InventoryConstants.PantsSlot,
                InventoryConstants.GlovesSlot,
                InventoryConstants.BootsSlot,
            });
        character.Inventory.Items.Add(this.CreateFullWing(InventoryConstants.WingsSlot, 37));

        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.PendantSlot, 12));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring1Slot, 8));
        character.Inventory.Items.Add(this.CreateFullOptionJewellery(InventoryConstants.Ring2Slot, 9));
        character.Inventory.Items.Add(this.CreateFenrir(InventoryConstants.PetSlot, ItemOptionTypes.GoldFenrir));

        // Bag rows 0..3: Rune Padded starter set (#116, 2x2 each) + Elemental Rune Mace (2:28, 1x3 @ 30)
        this.AddFullExcArmorSet(
            character.Inventory,
            116,
            new byte[] { 7, 8, 9, 10, 11 },
            new byte[] { 12, 14, 16, 18, 28 });
        character.Inventory.Items.Add(this.CreateFullExcWeapon(30, 2, 28));

        // Bag row 7 (slots 68..75): Compact jewels & potions
        character.Inventory.Items.Add(this.CreateSimpleItem(68, 14, 13)); // Jewel of Bless
        character.Inventory.Items.Add(this.CreateSimpleItem(69, 14, 14)); // Jewel of Soul
        character.Inventory.Items.Add(this.CreateSimpleItem(70, 14, 16)); // Jewel of Life
        character.Inventory.Items.Add(this.CreateSimpleItem(71, 12, 15)); // Jewel of Chaos
        character.Inventory.Items.Add(this.CreateSimpleItem(72, 14, 3, 3)); // Large Healing Potion
        character.Inventory.Items.Add(this.CreateSimpleItem(73, 14, 3, 3));
        character.Inventory.Items.Add(this.CreateSimpleItem(74, 14, 6, 3)); // Large Mana Potion
        character.Inventory.Items.Add(this.CreateSimpleItem(75, 14, 6, 3));

        foreach (short skillId in new short[] { 17, 6, 9, 39 }) // EnergyBall, Teleport, EvilSpirit, IceStorm
        {
            var skillDef = this.GameConfiguration.Skills.FirstOrDefault(s => s.Number == skillId);
            if (skillDef is not null)
            {
                var entry = this.Context.CreateNew<SkillEntry>();
                entry.Skill = skillDef;
                character.LearnedSkills.Add(entry);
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

    private void AddFullExcArmorSet(ItemStorage storage, byte setNumber, byte[] groups, byte[] slots)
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

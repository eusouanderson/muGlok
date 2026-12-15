// <copyright file="Herois.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.TestAccounts;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.Persistence.Initialization.CharacterClasses;

/// <summary>
/// Showcase account ("herois" / "herois") featuring classes #10-#14 at Lv 400 full.
/// </summary>
internal class Herois : ExtendedHeroAccountBase
{
    public Herois(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration, "herois")
    {
    }

    /// <inheritdoc />
    protected override Account CreateAccount()
    {
        var account = this.Context.CreateNew<Account>();
        account.LoginName = this.AccountName;
        account.PasswordHash = BCrypt.Net.BCrypt.HashPassword(this.AccountName);
        account.Vault = this.Context.CreateNew<ItemStorage>();

        var loadouts = new ShowcaseLoadout[]
        {
            new("slayer", CharacterClassNumber.MasterSlayer, 0, (0, 71), (0, 71), true, 180, 36, 174, (0, 66), null, 13, new short[] { 41, 43, 262, 266 }),
            new("guncrush", CharacterClassNumber.MasterGunCrusher, 1, (4, 48), null, false, 212, 37, 206, (4, 42), null, 12, new short[] { 52, 235, 78, 238 }),
            new("whitewiz", CharacterClassNumber.MasterWhiteWizard, 2, (5, 41), (5, 73), true, 241, 37, 235, (5, 68), null, 12, new short[] { 14, 16, 26, 40, 233 }),
            new("lemuria", CharacterClassNumber.MasterMage, 3, (5, 86), (6, 120), false, 259, 37, 252, (5, 81), null, 12, new short[] { 9, 39, 215, 237 }),
            new("illusion", CharacterClassNumber.MasterIllusionKnight, 4, (0, 105), (0, 105), true, 306, 36, 302, (0, 101), null, 13, new short[] { 41, 55, 232, 263 }),
        };

        foreach (var spec in loadouts)
        {
            account.Characters.Add(this.CreateShowcaseHero(spec));
        }

        return account;
    }
}

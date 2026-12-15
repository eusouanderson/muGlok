// <copyright file="Herois2.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.TestAccounts;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.Persistence.Initialization.CharacterClasses;

/// <summary>
/// Showcase account ("herois2" / "herois2") featuring classes #15-#16 at Lv 400 full plus 3 empty slots.
/// </summary>
internal class Herois2 : ExtendedHeroAccountBase
{
    public Herois2(IContext context, GameConfiguration gameConfiguration)
        : base(context, gameConfiguration, "herois2")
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
            new("alche", CharacterClassNumber.MasterAlchemist, 0, (5, 114), null, false, 341, 37, 335, (5, 109), null, 12, new short[] { 1, 38, 214, 217 }),
            new("crusader", CharacterClassNumber.MasterCrusader, 1, (2, 60), (6, 102), false, 395, 36, 387, (2, 54), (6, 98), 13, new short[] { 41, 232, 264, 64 }),
        };

        foreach (var spec in loadouts)
        {
            account.Characters.Add(this.CreateShowcaseHero(spec));
        }

        return account;
    }
}

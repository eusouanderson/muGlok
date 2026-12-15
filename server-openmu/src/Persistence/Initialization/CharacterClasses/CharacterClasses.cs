// <copyright file="CharacterClasses.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Persistence.Initialization.CharacterClasses;

/// <summary>
/// Defines the character classes as flags enum.
/// </summary>
[Flags]
public enum CharacterClasses : long
{
    /// <summary>
    /// None of the classes.
    /// </summary>
    None = 0,

    /// <summary>
    /// All of the classes.
    /// </summary>
    All = -1L,

    /// <summary>
    /// The dark wizard.
    /// </summary>
    DarkWizard = 0b0000_0001,

    /// <summary>
    /// The soul master.
    /// </summary>
    SoulMaster = 0b0000_0010,

    /// <summary>
    /// The grand master.
    /// </summary>
    GrandMaster = 0b0000_0100,

    /// <summary>
    /// The dark knight.
    /// </summary>
    DarkKnight = 0b0001_0000,

    /// <summary>
    /// The blade knight.
    /// </summary>
    BladeKnight = 0b0010_0000,

    /// <summary>
    /// The blade master.
    /// </summary>
    BladeMaster = 0b0100_0000,

    /// <summary>
    /// The fairy elf.
    /// </summary>
    FairyElf = 0b0001_000_0000,

    /// <summary>
    /// The muse elf.
    /// </summary>
    MuseElf = 0b0010_0000_0000,

    /// <summary>
    /// The high elf.
    /// </summary>
    HighElf = 0b0100_0000_0000,

    /// <summary>
    /// The magic gladiator.
    /// </summary>
    MagicGladiator = 0b0001_0000_0000_0000,

    /// <summary>
    /// The duel master.
    /// </summary>
    DuelMaster = 0b0010_0000_0000_0000,

    /// <summary>
    /// The dark lord.
    /// </summary>
    DarkLord = 0b0001_0000_0000_0000_0000,

    /// <summary>
    /// The lord emperor.
    /// </summary>
    LordEmperor = 0b0010_0000_0000_0000_0000,

    /// <summary>
    /// The summoner.
    /// </summary>
    Summoner = 0b0001_0000_0000_0000_0000_0000,

    /// <summary>
    /// The bloody summoner.
    /// </summary>
    BloodySummoner = 0b0010_0000_0000_0000_0000_0000,

    /// <summary>
    /// The dimension master.
    /// </summary>
    DimensionMaster = 0b0100_0000_0000_0000_0000_0000,

    /// <summary>
    /// The rage fighter.
    /// </summary>
    RageFighter = 0b0001_0000_0000_0000_0000_0000_0000,

    /// <summary>
    /// The fist master.
    /// </summary>
    FistMaster = 0b0010_0000_0000_0000_0000_0000_0000,

    /// <summary>
    /// The grow lancer.
    /// </summary>
    GrowLancer = 1L << 28,

    /// <summary>
    /// The mirage lancer.
    /// </summary>
    MirageLancer = 1L << 29,

    /// <summary>
    /// The rune wizard.
    /// </summary>
    RuneWizard = 1L << 32,

    /// <summary>
    /// The grand rune master.
    /// </summary>
    GrandRuneMaster = 1L << 33,

    /// <summary>
    /// The slayer.
    /// </summary>
    Slayer = 1L << 36,

    /// <summary>
    /// The master slayer.
    /// </summary>
    MasterSlayer = 1L << 37,

    /// <summary>
    /// The gun crusher.
    /// </summary>
    GunCrusher = 1L << 40,

    /// <summary>
    /// The master gun crusher.
    /// </summary>
    MasterGunCrusher = 1L << 41,

    /// <summary>
    /// The white wizard.
    /// </summary>
    WhiteWizard = 1L << 44,

    /// <summary>
    /// The master white wizard.
    /// </summary>
    MasterWhiteWizard = 1L << 45,

    /// <summary>
    /// The mage (Lemuria).
    /// </summary>
    Mage = 1L << 48,

    /// <summary>
    /// The master mage (Lemuria).
    /// </summary>
    MasterMage = 1L << 49,

    /// <summary>
    /// The illusion knight.
    /// </summary>
    IllusionKnight = 1L << 52,

    /// <summary>
    /// The master illusion knight.
    /// </summary>
    MasterIllusionKnight = 1L << 53,

    /// <summary>
    /// The alchemist.
    /// </summary>
    Alchemist = 1L << 56,

    /// <summary>
    /// The master alchemist.
    /// </summary>
    MasterAlchemist = 1L << 57,

    /// <summary>
    /// The crusader.
    /// </summary>
    Crusader = 1L << 60,

    /// <summary>
    /// The master crusader.
    /// </summary>
    MasterCrusader = 1L << 61,

    /// <summary>
    /// All wizards.
    /// </summary>
    AllWizards = DarkWizard | SoulMaster | GrandMaster,

    /// <summary>
    /// All knights.
    /// </summary>
    AllKnights = DarkKnight | BladeKnight | BladeMaster,

    /// <summary>
    /// All elfs.
    /// </summary>
    AllElfs = FairyElf | MuseElf | HighElf,

    /// <summary>
    /// All summoners.
    /// </summary>
    AllSummoners = Summoner | BloodySummoner | DimensionMaster,

    /// <summary>
    /// All magic gladiators.
    /// </summary>
    AllMGs = MagicGladiator | DuelMaster,

    /// <summary>
    /// All lords.
    /// </summary>
    AllLords = DarkLord | LordEmperor,

    /// <summary>
    /// All fighters.
    /// </summary>
    AllFighters = RageFighter | FistMaster,

    /// <summary>
    /// All lancers.
    /// </summary>
    AllLancers = GrowLancer | MirageLancer,

    /// <summary>
    /// All rune wizards.
    /// </summary>
    AllRuneWizards = RuneWizard | GrandRuneMaster,

    /// <summary>
    /// All slayers.
    /// </summary>
    AllSlayers = Slayer | MasterSlayer,

    /// <summary>
    /// All gun crushers.
    /// </summary>
    AllGunCrushers = GunCrusher | MasterGunCrusher,

    /// <summary>
    /// All white wizards.
    /// </summary>
    AllWhiteWizards = WhiteWizard | MasterWhiteWizard,

    /// <summary>
    /// All mages (Lemuria).
    /// </summary>
    AllMages = Mage | MasterMage,

    /// <summary>
    /// All illusion knights.
    /// </summary>
    AllIllusionKnights = IllusionKnight | MasterIllusionKnight,

    /// <summary>
    /// All alchemists.
    /// </summary>
    AllAlchemists = Alchemist | MasterAlchemist,

    /// <summary>
    /// All crusaders.
    /// </summary>
    AllCrusaders = Crusader | MasterCrusader,

    /// <summary>
    /// All magicians (wizards and magic gladiators).
    /// </summary>
    AllMagicians = AllWizards | AllMGs,

    /// <summary>
    /// All knights, lords and magic gladiators.
    /// </summary>
    AllKnightsLordsAndMGs = AllKnights | AllLords | AllMGs,

    /// <summary>
    /// The soul master and grand master.
    /// </summary>
    SoulMasterAndGrandMaster = SoulMaster | GrandMaster,

    /// <summary>
    /// The blade knight and blade master.
    /// </summary>
    BladeKnightAndBladeMaster = BladeKnight | BladeMaster,

    /// <summary>
    /// The muse elf and high elf.
    /// </summary>
    MuseElfAndHighElf = MuseElf | HighElf,

    /// <summary>
    /// The bloody summoner and dimension master.
    /// </summary>
    BloodySummonerAndDimensionMaster = BloodySummoner | DimensionMaster,

    /// <summary>
    /// All masters.
    /// </summary>
    AllMasters = GrandMaster | BladeMaster | HighElf | DimensionMaster | DuelMaster | LordEmperor | FistMaster | MirageLancer | GrandRuneMaster | MasterSlayer | MasterGunCrusher | MasterWhiteWizard | MasterMage | MasterIllusionKnight | MasterAlchemist | MasterCrusader,

    /// <summary>
    /// All masters except fist master.
    /// </summary>
    AllMastersExceptFistMaster = GrandMaster | BladeMaster | HighElf | DimensionMaster | DuelMaster | LordEmperor,

    /// <summary>
    /// All second classes.
    /// </summary>
    AllSecondClass = SoulMaster | BladeKnight | MuseElf | BloodySummoner | MagicGladiator | DarkLord | RageFighter | GrowLancer | RuneWizard | Slayer | GunCrusher | WhiteWizard | Mage | IllusionKnight | Alchemist | Crusader,

    /// <summary>
    /// All masters and second classes.
    /// </summary>
    AllMastersAndSecondClass = AllMasters | AllSecondClass,
}
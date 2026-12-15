# Magias e Mapas do MuGlok (conteúdo real — Season 6)

Relação extraída das definições reais deste projeto em 2026-12-13, **não** de listas genéricas:

- **Magias:** `server-openmu/src/Persistence/Initialization/VersionSeasonSix/SkillsInitializer.cs` (definições `CreateSkill`/`AddMasterSkillDefinition`), números de `Skills/SkillNumber.cs`, nomes de `Properties/SkillNames.resx` e classes de `CharacterClasses/CharacterClasses.cs`.
- **Mapas (servidor):** `VersionSeasonSix/GameMapsInitializer.cs` + classes em `VersionSeasonSix/Maps/` (e herança 095d/075), nomes de `Properties/MapNames.resx`.
- **Mapas (cliente):** enum `WD_*` em `client-crossplatform/source/MapManager.h` e pastas `Data/World*` do staging `I:\MuGlok-Dev\run-pc-test\Data` (o cliente carrega `World{mapa+1}`; eventos Blood/Chaos/Kalima/Illusion compartilham a pasta base).

> **Atualização (`2026-12-15`, 16 classes — `TASK-042`):** para o levantamento completo de Orbs, Scrolls, Armas e a proposta de distribuição das skills para as 9 classes estendidas (`#8 Grow Lancer` até `#16 Crusader`), consulte [`docs/SKILLS_16_CLASSES_MAP.md`](./docs/SKILLS_16_CLASSES_MAP.md).

**Resumo:** 387 magias/habilidades definidas no servidor (inclui skills de monstro/pet/evento), 172 master skills adicionais, 73 mapas no servidor Season 6, 57 pastas `World*` no cliente.

Legenda de classes: Wizard=Dark Wizard, SM=Soul Master, GM=Grand Master, BK=Blade Knight, BM=Blade Master, Elf=Fairy Elf, ME=Muse Elf, HE=High Elf, MG=Magic Gladiator, DM=Duel Master (ou Dimension Master no Summoner), DL=Dark Lord, LE=Lord Emperor, BS=Bloody Summoner, RF=Rage Fighter, FM=Fist Master.

## 1. Magias por classe (definições `CreateSkill` do servidor)

Ordenadas por número da skill. Onde o `SkillNames.resx` não tem nome localizado, usa-se o identificador do enum (comum nas master skills).

| Nº | Magia | Classes |
| --- | --- | --- |
| 1 | Poison | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 2 | Meteorite | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master; Summoner/Bloody Summoner/Dimension Master |
| 3 | Lightning | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 4 | Fire Ball | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master; Summoner/Bloody Summoner/Dimension Master |
| 5 | Flame | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 6 | Teleport | Soul Master/Grand Master |
| 7 | Ice | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master; Summoner/Bloody Summoner/Dimension Master |
| 8 | Twister | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 9 | Evil Spirit | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 10 | Hellfire | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 11 | Power Wave | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master; Summoner/Bloody Summoner/Dimension Master |
| 12 | Aqua Beam | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 13 | Cometfall | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 14 | Inferno | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 15 | Teleport Ally | Soul Master/Grand Master |
| 16 | Soul Barrier | Soul Master/Grand Master |
| 17 | Energy Ball | Wizard/Soul Master/Grand Master + Magic Gladiator/Duel Master |
| 18 | Defense | BK/Blade Master + Dark Lord/Lord Emperor + MG/Duel Master |
| 19 | Falling Slash | BK/Blade Master + Dark Lord/Lord Emperor + MG/Duel Master; Rage Fighter/Fist Master |
| 20 | Lunge | BK/Blade Master + Dark Lord/Lord Emperor + MG/Duel Master |
| 21 | Uppercut | BK/Blade Master + Dark Lord/Lord Emperor + MG/Duel Master |
| 22 | Cyclone | BK/Blade Master + Dark Lord/Lord Emperor + MG/Duel Master |
| 23 | Slash | BK/Blade Master + Dark Lord/Lord Emperor + MG/Duel Master |
| 24 | Triple Shot | Elf/Muse Elf/High Elf |
| 26 | Heal | Elf/Muse Elf/High Elf |
| 27 | Greater Defense | Elf/Muse Elf/High Elf |
| 28 | Greater Damage | Elf/Muse Elf/High Elf |
| 30 | Summon Goblin | Elf/Muse Elf/High Elf |
| 31 | Summon Stone Golem | Elf/Muse Elf/High Elf |
| 32 | Summon Assassin | Elf/Muse Elf/High Elf |
| 33 | Summon Elite Yeti | Elf/Muse Elf/High Elf |
| 34 | Summon Dark Knight | Elf/Muse Elf/High Elf |
| 35 | Summon Bali | Elf/Muse Elf/High Elf |
| 36 | Summon Soldier | Elf/Muse Elf/High Elf |
| 38 | Decay | Soul Master/Grand Master |
| 39 | Ice Storm | Soul Master/Grand Master |
| 40 | Nova | Soul Master/Grand Master |
| 41 | Twisting Slash | Dark Knight/Blade Knight/Blade Master; AllMGs |
| 42 | Rageful Blow | Blade Knight/Blade Master |
| 43 | Death Stab | Blade Knight/Blade Master |
| 44 | Crescent Moon Slash | Dark Knight/Blade Knight/Blade Master |
| 45 | Lance | Soul Master/Grand Master; Summoner/Bloody Summoner/Dimension Master |
| 46 | Starfall | Elf/Muse Elf/High Elf |
| 47 | Impale | Dark Knight/Blade Knight/Blade Master; AllMGs |
| 48 | Swell Life | Dark Knight/Blade Knight/Blade Master |
| 49 | Fire Breath | Dark Knight/Blade Knight/Blade Master |
| 50 | Flame of Evil (Monster) | — (monstro/pet/evento) |
| 51 | Ice Arrow | Muse Elf/High Elf |
| 52 | Penetration | Elf/Muse Elf/High Elf |
| 55 | Fire Slash | AllMGs |
| 56 | Power Slash | AllMGs |
| 57 | Spiral Slash | AllMGs |
| 58 | Nova (Start) | Soul Master/Grand Master |
| 60 | Force | Dark Lord/Lord Emperor |
| 61 | Fire Burst | Dark Lord/Lord Emperor |
| 62 | Earthshake | Dark Lord/Lord Emperor |
| 63 | Summon | Dark Lord/Lord Emperor |
| 64 | Increase Critical Damage | Dark Lord/Lord Emperor |
| 65 | Electric Spike | Dark Lord/Lord Emperor |
| 66 | Force Wave | Dark Lord/Lord Emperor |
| 67 | Stun | todas as classes |
| 68 | Cancel Stun | todas as classes |
| 69 | Swell Mana | todas as classes |
| 70 | Invisibility | todas as classes |
| 71 | Cancel Invisibility | todas as classes |
| 72 | Abolish Magic | Dark Lord/Lord Emperor |
| 73 | Mana Rays | AllMGs |
| 74 | Fire Blast | Dark Lord/Lord Emperor |
| 76 | Plasma Storm | todas (2ª e mestras) |
| 77 | Infinity Arrow | Muse Elf/High Elf |
| 78 | Fire Scream | Dark Lord/Lord Emperor |
| 79 | Explosion | — |
| 150 | Generic Monster Skill | — (monstro/pet/evento) |
| 200 | Summon Monster | — (monstro/pet/evento) |
| 201 | Magic Attack Immunity | — (monstro/pet/evento) |
| 202 | Physical Attack Immunity | — (monstro/pet/evento) |
| 203 | Potion of Bless | — (monstro/pet/evento) |
| 204 | Potion of Soul | — (monstro/pet/evento) |
| 210 | Spell of Protection | todas as classes |
| 211 | Spell of Restriction | todas as classes |
| 212 | Spell of Pursuit | todas as classes |
| 213 | Shield-Burn | todas as classes |
| 214 | Drain Life | Summoner/Bloody Summoner/Dimension Master |
| 215 | Chain Lightning | Summoner/Bloody Summoner/Dimension Master |
| 217 | Damage Reflection | Summoner/Bloody Summoner/Dimension Master |
| 218 | Berserker | Summoner/Bloody Summoner/Dimension Master |
| 219 | Sleep | Summoner/Bloody Summoner/Dimension Master |
| 221 | Weakness | Summoner/Bloody Summoner/Dimension Master |
| 222 | Innovation | Summoner/Bloody Summoner/Dimension Master |
| 223 | Explosion | Summoner/Bloody Summoner/Dimension Master |
| 224 | Requiem | Summoner/Bloody Summoner/Dimension Master |
| 225 | Pollution | Summoner/Bloody Summoner/Dimension Master |
| 230 | Lightning Shock | Summoner/Bloody Summoner/Dimension Master |
| 232 | Strike of Destruction | Blade Knight/Blade Master |
| 233 | Expansion of Wizardry | Soul Master/Grand Master |
| 234 | Recovery | Muse Elf/High Elf |
| 235 | Multi-Shot | Muse Elf/High Elf |
| 236 | Flame Strike | AllMGs |
| 237 | Gigantic Storm | AllMGs |
| 238 | Chaotic Diseier | Dark Lord/Lord Emperor |
| 239 | Doppelganger Self Explosion | — |
| 250 | Selupan Poison | — (monstro/pet/evento) |
| 251 | Selupan Ice Storm | — (monstro/pet/evento) |
| 252 | Selupan Ice Strike | — (monstro/pet/evento) |
| 253 | Selupan Fall | — (monstro/pet/evento) |
| 260 | Killing Blow | Rage Fighter/Fist Master |
| 261 | Beast Uppercut | Rage Fighter/Fist Master |
| 262 | Chain Drive | Rage Fighter/Fist Master |
| 263 | Dark Side | Rage Fighter/Fist Master |
| 264 | Dragon Roar | Rage Fighter/Fist Master |
| 265 | Dragon Slasher | Rage Fighter/Fist Master |
| 266 | Ignore Defense | Rage Fighter/Fist Master |
| 267 | Increase Health | Rage Fighter/Fist Master |
| 268 | Increase Block | Rage Fighter/Fist Master |
| 269 | Charge | Rage Fighter/Fist Master |
| 270 | Phoenix Shot | Rage Fighter/Fist Master |
| 300 | Durability Reduction (1) | mestras (exceto Fist Master) |
| 301 | PvP Defence Rate Inc | mestras (exceto Fist Master) |
| 302 | Maximum SD increase | mestras (exceto Fist Master) |
| 303 | Automatic Mana Rec Inc | mestras (exceto Fist Master) |
| 304 | Poison Resistance Inc | mestras (exceto Fist Master) |
| 305 | Durability Reduction (2) | mestras (exceto Fist Master) |
| 306 | SD Recovery Speed Inc | mestras (exceto Fist Master) |
| 307 | Automatic HP Rec Inc | mestras (exceto Fist Master) |
| 308 | Lightning Resistance Inc | mestras (exceto Fist Master) |
| 309 | Defense Increase | mestras (exceto Fist Master) |
| 310 | Automatic AG Rec Inc | mestras (exceto Fist Master) |
| 311 | Ice Resistance Increase | mestras (exceto Fist Master) |
| 312 | Durability Reduction (3) | mestras (exceto Fist Master) |
| 313 | Defense Success Rate Inc | mestras (exceto Fist Master) |
| 314 | CastInvincibility | mestras (exceto Fist Master) |
| 315 | ArmorSetBonusInc | mestras (exceto Fist Master) |
| 316 | Vengeance | mestras (exceto Fist Master) |
| 317 | EnergyIncrease | mestras (exceto Fist Master) |
| 318 | StaminaIncrease | mestras (exceto Fist Master) |
| 319 | AgilityIncrease | mestras (exceto Fist Master) |
| 320 | StrengthIncrease | mestras (exceto Fist Master) |
| 321 | WingofStormAbsPowUp | Blade Master |
| 322 | WingofStormDefPowUp | Blade Master |
| 323 | IronDefense | classes mestras |
| 324 | WingofStormAttPowUp | Blade Master |
| 325 | Attack Succ Rate Inc | mestras (exceto Fist Master) |
| 326 | Cyclone Strengthener | Blade Master |
| 327 | Slash Strengthener | Blade Master |
| 328 | Falling Slash Streng | Blade Master |
| 329 | Lunge Strengthener | Blade Master |
| 330 | Twisting Slash Streng | Blade Master |
| 331 | Rageful Blow Streng | Blade Master |
| 332 | Twisting Slash Mastery | Blade Master |
| 333 | Rageful Blow Mastery | Blade Master |
| 334 | Maximum Life Increase | mestras (exceto Fist Master) |
| 335 | Weapon Mastery | Blade Master |
| 336 | Death Stab Strengthener | Blade Master |
| 337 | Strike of Destr Str | Blade Master |
| 338 | Maximum Mana Increase | mestras (exceto Fist Master) |
| 339 | DeathStabProficiency | Blade Master |
| 340 | StrikeofDestrProf | Blade Master |
| 341 | MaximumAgIncrease | mestras (exceto Fist Master) |
| 342 | DeathStabMastery | Blade Master |
| 343 | StrikeofDestrMast | Blade Master |
| 344 | BloodStorm | Blade Master; Duel Master |
| 345 | ComboStrengthener | Blade Master |
| 346 | BloodStormStrengthener | Blade Master; Duel Master |
| 347 | PvP Attack Rate | mestras (exceto Fist Master) |
| 348 | Two-handed Sword Stren | Blade Master; Duel Master |
| 349 | One-handed Sword Stren | Blade Master; Duel Master |
| 350 | Mace Strengthener | Blade Master |
| 351 | Spear Strengthener | Blade Master |
| 352 | Two-handed Sword Mast | Blade Master; Duel Master |
| 353 | One-handed Sword Mast | Blade Master; Duel Master |
| 354 | Mace Mastery | Blade Master |
| 355 | Spear Mastery | Blade Master |
| 356 | Swell Life Strengt | Blade Master |
| 357 | Mana Reduction | mestras (exceto Fist Master) |
| 358 | Monster Attack SD Inc | mestras (exceto Fist Master) |
| 359 | Monster Attack Life Inc | mestras (exceto Fist Master) |
| 360 | Swell Life Proficiency | Blade Master |
| 361 | Minimum Attack Power Inc | Blade Master; Duel Master; Lord Emperor |
| 362 | Monster Attack Mana Inc | mestras (exceto Fist Master) |
| 363 | SwellLifeMastery | Blade Master |
| 364 | MaximumAttackPowerInc | Blade Master; Duel Master; Lord Emperor |
| 366 | Inccritdamagerate | mestras (exceto Fist Master) |
| 367 | RestoresallMana | mestras (exceto Fist Master) |
| 368 | RestoresallHp | mestras (exceto Fist Master) |
| 369 | Incexcdamagerate | mestras (exceto Fist Master) |
| 370 | Incdoubledamagerate | mestras (exceto Fist Master) |
| 371 | IncchanceofignoreDef | mestras (exceto Fist Master) |
| 372 | RestoresallSd | mestras (exceto Fist Master) |
| 373 | Inctripledamagerate | mestras (exceto Fist Master) |
| 374 | EternalWingsAbsPowUp | Grand Master |
| 375 | EternalWingsDefPowUp | Grand Master |
| 377 | EternalWingsAttPowUp | Grand Master |
| 378 | Flame Strengthener | Grand Master |
| 379 | Lightning Strengthener | Grand Master |
| 380 | Expansion of Wiz Streng | Grand Master |
| 381 | Inferno Strengthener | Grand Master |
| 382 | Blast Strengthener | Grand Master |
| 383 | Expansion of Wiz Mas | Grand Master |
| 384 | Poison Strengthener | Grand Master |
| 385 | Evil Spirit Streng | Grand Master |
| 386 | Magic Mastery | Grand Master |
| 387 | Decay Strengthener | Grand Master |
| 388 | Hellfire Strengthener | Grand Master |
| 389 | Ice Strengthener | Grand Master |
| 390 | MeteorStrengthener | Grand Master |
| 391 | IceStormStrengthener | Grand Master |
| 392 | NovaStrengthener | Grand Master |
| 393 | IceStormMastery | Grand Master |
| 394 | MeteorMastery | Grand Master |
| 395 | NovaCastStrengthener | Grand Master |
| 397 | One-handed Staff Stren | Grand Master; Duel Master |
| 398 | Two-handed Staff Stren | Grand Master; Duel Master |
| 399 | Shield Strengthener | Grand Master |
| 400 | One-handed Staff Mast | Grand Master; Duel Master |
| 401 | Two-handed Staff Mast | Grand Master; Duel Master |
| 402 | Shield Mastery | Grand Master |
| 403 | Soul Barrier Strength | Grand Master |
| 404 | Soul Barrier Proficie | Grand Master |
| 405 | Minimum Wizardry Inc | Grand Master; Duel Master |
| 406 | SoulBarrierMastery | Grand Master |
| 407 | MaximumWizardryInc | Grand Master; Duel Master |
| 409 | IllusionWingsAbsPowUp | High Elf |
| 410 | IllusionWingsDefPowUp | High Elf |
| 411 | MultiShotStreng | High Elf |
| 412 | IllusionWingsAttPowUp | High Elf |
| 413 | Heal Strengthener | High Elf |
| 414 | Triple Shot Strengthener | High Elf |
| 415 | Summoned Monster Str (1) | High Elf |
| 416 | Penetration Strengthener | High Elf |
| 417 | Defense Increase Str | High Elf |
| 418 | Triple Shot Mastery | High Elf |
| 419 | Summoned Monster Str (2) | High Elf |
| 420 | Attack Increase Str | High Elf |
| 421 | Weapon Mastery | High Elf |
| 422 | Attack Increase Mastery | High Elf |
| 423 | Defense Increase Mastery | High Elf |
| 424 | Ice Arrow Strengthener | High Elf |
| 425 | Cure | High Elf |
| 426 | PartyHealing | High Elf |
| 427 | PoisonArrow | High Elf |
| 428 | SummonedMonsterStr3 | High Elf |
| 429 | PartyHealingStr | High Elf |
| 430 | Bless | High Elf |
| 431 | MultiShotMastery | High Elf |
| 432 | SummonSatyros | High Elf |
| 433 | BlessStrengthener | High Elf |
| 434 | PoisonArrowStr | High Elf |
| 435 | Bow Strengthener | High Elf |
| 436 | Crossbow Strengthener | High Elf |
| 437 | Shield Strengthener | High Elf |
| 438 | Bow Mastery | High Elf |
| 439 | Crossbow Mastery | High Elf |
| 440 | Shield Mastery | High Elf |
| 441 | Infinity Arrow Str | High Elf |
| 442 | Minimum Att Power Inc | High Elf |
| 443 | MaximumAttPowerInc | High Elf |
| 445 | DimensionWingsAbsPowUp | Dimension Master |
| 446 | DimensionWingsDefPowUp | Dimension Master |
| 447 | DimensionWingsAttPowUp | Dimension Master |
| 448 | Fire Tome Strengthener | Dimension Master |
| 449 | Wind Tome Strengthener | Dimension Master |
| 450 | Lightning Tome Stren | Dimension Master |
| 451 | Fire Tome Mastery | Dimension Master |
| 452 | Wind Tome Mastery | Dimension Master |
| 453 | Lightning Tome Mastery | Dimension Master |
| 454 | Sleep Strengthener | Dimension Master |
| 455 | Chain Lightning Str | Dimension Master |
| 456 | Lightning Shock Str | Dimension Master |
| 457 | Magic Mastery | Dimension Master |
| 458 | Drain Life Strengthener | Dimension Master |
| 459 | WeaknessStrengthener | Dimension Master |
| 460 | InnovationStrengthener | Dimension Master |
| 461 | Blind | Dimension Master |
| 462 | DrainLifeMastery | Dimension Master |
| 463 | BlindStrengthener | Dimension Master |
| 465 | Stick Strengthener | Dimension Master |
| 466 | Other World Tome Streng | Dimension Master |
| 467 | Stick Mastery | Dimension Master |
| 468 | Other World Tome Mastery | Dimension Master |
| 469 | Berserker Strengthener | Dimension Master |
| 470 | Berserker Proficiency | Dimension Master |
| 471 | Minimum Wiz/Curse Inc | Dimension Master |
| 472 | BerserkerMastery | Dimension Master |
| 473 | MaximumWizCurseInc | Dimension Master |
| 475 | WingofRuinAbsPowUp | Duel Master |
| 476 | WingofRuinDefPowUp | Duel Master |
| 478 | WingofRuinAttPowUp | Duel Master |
| 479 | Cyclone Strengthener | Duel Master |
| 480 | Lightning Strengthener | Duel Master |
| 481 | Twisting Slash Stren | Duel Master |
| 482 | Power Slash Streng | Duel Master |
| 483 | Flame Strengthener | Duel Master |
| 484 | Blast Strengthener | Duel Master |
| 485 | Weapon Mastery | Duel Master |
| 486 | Inferno Strengthener | Duel Master |
| 487 | Evil Spirit Strengthen | Duel Master |
| 488 | Magic Mastery | Duel Master |
| 489 | Ice Strengthener | Duel Master |
| 490 | Blood Attack Strengthen | Duel Master |
| 491 | IceMasteryDuelMaster | Duel Master |
| 492 | FlameStrikeStrengthen | Duel Master |
| 493 | FireSlashMastery | Duel Master |
| 494 | FlameStrikeMastery | Duel Master |
| 495 | EarthPrison | Grand Master; Duel Master |
| 496 | GiganticStormStr | Duel Master |
| 497 | EarthPrisonStr | Grand Master; Duel Master |
| 504 | EmperorCapeAbsPowUp | Lord Emperor |
| 505 | EmperorCapeDefPowUp | Lord Emperor |
| 506 | AddsCommandStat | Lord Emperor |
| 507 | EmperorCapeAttPowUp | Lord Emperor |
| 508 | Fire Burst Streng | Lord Emperor |
| 509 | Force Wave Streng | Lord Emperor |
| 510 | Dark Horse Streng (1) | Lord Emperor |
| 511 | Critical DMG Inc PowUp | Lord Emperor |
| 512 | Earthshake Streng | Lord Emperor |
| 513 | Weapon Mastery | Lord Emperor |
| 514 | Fire Burst Mastery | Lord Emperor |
| 515 | Crit DMG Inc PowUp (2) | Lord Emperor |
| 516 | Earthshake Mastery | Lord Emperor |
| 517 | Crit DMG Inc PowUp (3) | Lord Emperor |
| 518 | Fire Scream Stren | Lord Emperor |
| 519 | ElectricSparkStreng | Lord Emperor |
| 520 | FireScreamMastery | Lord Emperor |
| 521 | IronDefenseLordEmperor | Lord Emperor |
| 522 | CriticalDamageIncM | Lord Emperor |
| 523 | ChaoticDiseierStr | Lord Emperor |
| 524 | IronDefenseStr | Lord Emperor |
| 526 | Dark Spirit Str | Lord Emperor |
| 527 | Scepter Strengthener | Lord Emperor |
| 528 | Shield Strengthener | Lord Emperor |
| 529 | Use Scepter : Pet Str | Lord Emperor |
| 530 | Dark Spirit Str (2) | Lord Emperor |
| 531 | Scepter Mastery | Lord Emperor |
| 532 | Shield Mastery | Lord Emperor |
| 533 | Command Attack Inc | Lord Emperor |
| 534 | Dark Spirit Str (3) | Lord Emperor |
| 535 | Pet Durability Str | Lord Emperor |
| 536 | DarkSpiritStr4 | Lord Emperor |
| 538 | DarkSpiritStr5 | Lord Emperor |
| 539 | SpiritLord | Lord Emperor |
| 551 | Killing Blow Strengthener | Fist Master |
| 552 | Beast Uppercut Strengthener | Fist Master |
| 554 | Killing Blow Mastery | Fist Master |
| 555 | Beast Uppercut Mastery | Fist Master |
| 557 | Weapon Mastery | Fist Master |
| 558 | Chain Drive Strengthener | Fist Master |
| 559 | Dark Side Strengthener | Fist Master |
| 560 | Dragon Roar Strengthener | Fist Master |
| 568 | Equipped Weapon Strengthener | Fist Master |
| 569 | Def SuccessRate IncPowUp | Fist Master |
| 571 | Equipped Weapon Mastery | Fist Master |
| 572 | DefSuccessRate IncMastery | Fist Master |
| 573 | Stamina Increase Strengthener | Fist Master |
| 578 | Durability Reduction (1) | Fist Master |
| 579 | Increase PvP Defense Rate | Fist Master |
| 580 | Increase Maximum SD | Fist Master |
| 581 | Increase Mana Recovery Rate | Fist Master |
| 582 | Increase Poison Resistance | Fist Master |
| 583 | Durability Reduction (2) | Fist Master |
| 584 | Increase SD Recovery Rate | Fist Master |
| 585 | Increase HP Recovery Rate | Fist Master |
| 586 | Increase Lightning Resistance | Fist Master |
| 587 | Increases Defense | Fist Master |
| 588 | Increases AG Recovery Rate | Fist Master |
| 589 | Increase Ice Resistance | Fist Master |
| 590 | Durability Reduction(3) | Fist Master |
| 591 | Increase Defense Success Rate | Fist Master |
| 592 | CastInvincibilityFistMaster | Fist Master |
| 599 | Increase Attack Success Rate | Fist Master |
| 600 | Increase Maximum HP | Fist Master |
| 601 | Increase Maximum Mana | Fist Master |
| 602 | IncreaseMaximumAg | Fist Master |
| 603 | Increase PvP Attack Rate | Fist Master |
| 604 | Decrease Mana | Fist Master |
| 605 | Recover SD from Monster Kills | Fist Master |
| 606 | Recover HP from Monster Kills | Fist Master |
| 607 | Increase Minimum Attack Power | Fist Master |
| 608 | Recover Mana Monster Kills | Fist Master |
| 609 | IncreaseMaximumAttackPower | Fist Master |
| 610 | IncreasesCritDamageChance | Fist Master |
| 611 | RecoverManaFully | Fist Master |
| 612 | RecoversHpFully | Fist Master |
| 613 | IncreaseExcDamageChance | Fist Master |
| 614 | IncreaseDoubleDamageChance | Fist Master |
| 615 | IncreaseIgnoreDefChance | Fist Master |
| 616 | RecoversSdFully | Fist Master |
| 617 | IncreaseTripleDamageChance | Fist Master |

## 2. Master skills (`AddMasterSkillDefinition` / passivas)

| Nº | Master skill | Tipo |
| --- | --- | --- |
| 300 | DurabilityReduction1 | passiva |
| 301 | PvPDefenceRateInc | passiva |
| 302 | MaximumSDincrease | passiva |
| 303 | AutomaticManaRecInc | passiva |
| 304 | PoisonResistanceInc | passiva |
| 305 | DurabilityReduction2 | passiva |
| 306 | SdRecoverySpeedInc | passiva |
| 307 | AutomaticHpRecInc | passiva |
| 308 | LightningResistanceInc | passiva |
| 309 | DefenseIncrease | passiva |
| 310 | AutomaticAgRecInc | passiva |
| 311 | IceResistanceIncrease | passiva |
| 312 | DurabilityReduction3 | passiva |
| 313 | DefenseSuccessRateInc | passiva |
| 325 | AttackSuccRateInc | passiva |
| 326 | CycloneStrengthener | ativa |
| 327 | SlashStrengthener | ativa |
| 328 | FallingSlashStreng | ativa |
| 329 | LungeStrengthener | ativa |
| 330 | TwistingSlashStreng | ativa |
| 331 | RagefulBlowStreng | ativa |
| 332 | TwistingSlashMastery | ativa |
| 333 | RagefulBlowMastery | ativa |
| 334 | MaximumLifeIncrease | passiva |
| 335 | WeaponMasteryBladeMaster | passiva |
| 336 | DeathStabStrengthener | ativa |
| 337 | StrikeofDestrStr | ativa |
| 338 | MaximumManaIncrease | passiva |
| 347 | PvPAttackRate | passiva |
| 348 | TwoHandedSwordStrengthener | passiva |
| 349 | OneHandedSwordStrengthener | passiva |
| 350 | MaceStrengthener | passiva |
| 351 | SpearStrengthener | passiva |
| 352 | TwoHandedSwordMaster | passiva |
| 353 | OneHandedSwordMaster | passiva |
| 354 | MaceMastery | passiva |
| 355 | SpearMastery | passiva |
| 356 | SwellLifeStrengt | ativa |
| 357 | ManaReduction | passiva |
| 358 | MonsterAttackSdInc | passiva |
| 359 | MonsterAttackLifeInc | passiva |
| 360 | SwellLifeProficiency | ativa |
| 361 | MinimumAttackPowerInc | passiva |
| 362 | MonsterAttackManaInc | passiva |
| 378 | FlameStrengthener | ativa |
| 379 | LightningStrengthener | ativa |
| 380 | ExpansionofWizStreng | ativa |
| 381 | InfernoStrengthener | ativa |
| 382 | BlastStrengthener | ativa |
| 383 | ExpansionofWizMas | ativa |
| 384 | PoisonStrengthener | ativa |
| 385 | EvilSpiritStreng | ativa |
| 386 | MagicMasteryGrandMaster | passiva |
| 387 | DecayStrengthener | ativa |
| 388 | HellfireStrengthener | ativa |
| 389 | IceStrengthener | ativa |
| 397 | OneHandedStaffStrengthener | passiva |
| 398 | TwoHandedStaffStrengthener | passiva |
| 399 | ShieldStrengthenerGrandMaster | passiva |
| 400 | OneHandedStaffMaster | passiva |
| 401 | TwoHandedStaffMaster | passiva |
| 402 | ShieldMasteryGrandMaster | passiva |
| 403 | SoulBarrierStrength | ativa |
| 404 | SoulBarrierProficie | ativa |
| 405 | MinimumWizardryInc | passiva |
| 413 | HealStrengthener | ativa |
| 414 | TripleShotStrengthener | ativa |
| 415 | SummonedMonsterStr1 | passiva |
| 416 | PenetrationStrengthener | ativa |
| 417 | DefenseIncreaseStr | ativa |
| 418 | TripleShotMastery | ativa |
| 419 | SummonedMonsterStr2 | passiva |
| 420 | AttackIncreaseStr | ativa |
| 421 | WeaponMasteryHighElf | passiva |
| 422 | AttackIncreaseMastery | ativa |
| 423 | DefenseIncreaseMastery | ativa |
| 424 | IceArrowStrengthener | ativa |
| 435 | BowStrengthener | passiva |
| 436 | CrossbowStrengthener | passiva |
| 437 | ShieldStrengthenerHighElf | passiva |
| 438 | BowMastery | passiva |
| 439 | CrossbowMastery | passiva |
| 440 | ShieldMasteryHighElf | passiva |
| 441 | InfinityArrowStr | ativa |
| 442 | MinimumAttPowerInc | passiva |
| 448 | FireTomeStrengthener | passiva |
| 449 | WindTomeStrengthener | passiva |
| 450 | LightningTomeStren | passiva |
| 451 | FireTomeMastery | passiva |
| 452 | WindTomeMastery | passiva |
| 453 | LightningTomeMastery | passiva |
| 454 | SleepStrengthener | ativa |
| 455 | ChainLightningStr | ativa |
| 456 | LightningShockStr | ativa |
| 457 | MagicMasterySummoner | passiva |
| 458 | DrainLifeStrengthener | ativa |
| 465 | StickStrengthener | passiva |
| 466 | OtherWorldTomeStreng | passiva |
| 467 | StickMastery | passiva |
| 468 | OtherWorldTomeMastery | passiva |
| 469 | BerserkerStrengthener | ativa |
| 470 | BerserkerProficiency | ativa |
| 471 | MinimumWizCurseInc | passiva |
| 479 | CycloneStrengthenerDuelMaster | ativa |
| 480 | LightningStrengthenerDuelMaster | ativa |
| 481 | TwistingSlashStrengthenerDuelMaster | ativa |
| 482 | PowerSlashStreng | ativa |
| 483 | FlameStrengthenerDuelMaster | ativa |
| 484 | BlastStrengthenerDuelMaster | ativa |
| 485 | WeaponMasteryDuelMaster | passiva |
| 486 | InfernoStrengthenerDuelMaster | ativa |
| 487 | EvilSpiritStrengthenerDuelMaster | ativa |
| 488 | MagicMasteryDuelMaster | passiva |
| 489 | IceStrengthenerDuelMaster | ativa |
| 490 | BloodAttackStrengthen | ativa |
| 508 | FireBurstStreng | ativa |
| 509 | ForceWaveStreng | ativa |
| 510 | DarkHorseStreng1 | passiva |
| 511 | CriticalDmgIncPowUp | ativa |
| 512 | EarthshakeStreng | ativa |
| 513 | WeaponMasteryLordEmperor | passiva |
| 514 | FireBurstMastery | ativa |
| 515 | CritDmgIncPowUp2 | ativa |
| 516 | EarthshakeMastery | ativa |
| 517 | CritDmgIncPowUp3 | ativa |
| 518 | FireScreamStren | ativa |
| 526 | DarkSpiritStr | passiva |
| 527 | ScepterStrengthener | passiva |
| 528 | ShieldStrengthenerLordEmperor | passiva |
| 529 | UseScepterPetStr | passiva |
| 530 | DarkSpiritStr2 | passiva |
| 531 | ScepterMastery | passiva |
| 532 | ShieldMastery | passiva |
| 533 | CommandAttackInc | passiva |
| 534 | DarkSpiritStr3 | passiva |
| 535 | PetDurabilityStr | passiva |
| 551 | KillingBlowStrengthener | ativa |
| 552 | BeastUppercutStrengthener | ativa |
| 554 | KillingBlowMastery | ativa |
| 555 | BeastUppercutMastery | ativa |
| 557 | WeaponMasteryFistMaster | passiva |
| 558 | ChainDriveStrengthener | ativa |
| 559 | DarkSideStrengthener | ativa |
| 560 | DragonRoarStrengthener | ativa |
| 568 | EquippedWeaponStrengthener | passiva |
| 569 | DefSuccessRateIncPowUp | ativa |
| 571 | EquippedWeaponMastery | passiva |
| 572 | DefSuccessRateIncMastery | ativa |
| 573 | StaminaIncreaseStrengthener | ativa |
| 578 | DurabilityReduction1FistMaster | passiva |
| 579 | IncreasePvPDefenseRate | passiva |
| 580 | IncreaseMaximumSd | passiva |
| 581 | IncreaseManaRecoveryRate | passiva |
| 582 | IncreasePoisonResistance | passiva |
| 583 | DurabilityReduction2FistMaster | passiva |
| 584 | IncreaseSdRecoveryRate | passiva |
| 585 | IncreaseHpRecoveryRate | passiva |
| 586 | IncreaseLightningResistance | passiva |
| 587 | IncreasesDefense | passiva |
| 588 | IncreasesAgRecoveryRate | passiva |
| 589 | IncreaseIceResistance | passiva |
| 590 | DurabilityReduction3FistMaster | passiva |
| 591 | IncreaseDefenseSuccessRate | passiva |
| 599 | IncreaseAttackSuccessRate | passiva |
| 600 | IncreaseMaximumHp | passiva |
| 601 | IncreaseMaximumMana | passiva |
| 603 | IncreasePvPAttackRate | passiva |
| 604 | DecreaseMana | passiva |
| 605 | RecoverSDfromMonsterKills | passiva |
| 606 | RecoverHPfromMonsterKills | passiva |
| 607 | IncreaseMinimumAttackPower | passiva |
| 608 | RecoverManaMonsterKills | passiva |

## 3. Mapas do servidor Season 6 × cliente

| Nº | Mapa | Pasta no cliente | Presente |
| --- | --- | --- | --- |
| 0 | Lorencia | World1 | ✅ |
| 1 | Dungeon | World2 | ✅ |
| 2 | Devias | World3 | ✅ |
| 3 | Noria | World4 | ✅ |
| 4 | Lost Tower | World5 | ✅ |
| 5 | Exile | World6 | ❌ **ausente** |
| 6 | Arena | World7 | ✅ |
| 7 | Atlans | World8 | ✅ |
| 8 | Tarkan | World9 | ✅ |
| 9 | Devil Square 1 (disc 1) | World10 | ✅ |
| 9 | Devil Square 2 (disc 2) | World10 | ✅ |
| 9 | Devil Square 3 (disc 3) | World10 | ✅ |
| 9 | Devil Square 4 (disc 4) | World10 | ✅ |
| 10 | Icarus | World11 | ✅ |
| 11 | Blood Castle 1 | World12 (base Blood Castle) | ✅ |
| 12 | Blood Castle 2 | World12 (base Blood Castle) | ✅ |
| 13 | Blood Castle 3 | World12 (base Blood Castle) | ✅ |
| 14 | Blood Castle 4 | World12 (base Blood Castle) | ✅ |
| 15 | Blood Castle 5 | World12 (base Blood Castle) | ✅ |
| 16 | Blood Castle 6 | World12 (base Blood Castle) | ✅ |
| 17 | Blood Castle 7 | World12 (base Blood Castle) | ✅ |
| 18 | Chaos Castle 1 | World19 (base Chaos Castle) | ✅ |
| 19 | Chaos Castle 2 | World19 (base Chaos Castle) | ✅ |
| 20 | Chaos Castle 3 | World19 (base Chaos Castle) | ✅ |
| 21 | Chaos Castle 4 | World19 (base Chaos Castle) | ✅ |
| 22 | Chaos Castle 5 | World19 (base Chaos Castle) | ✅ |
| 23 | Chaos Castle 6 | World19 (base Chaos Castle) | ✅ |
| 24 | Kalima 1 | World25 (base Kalima) | ✅ |
| 25 | Kalima 2 | World25 (base Kalima) | ✅ |
| 26 | Kalima 3 | World25 (base Kalima) | ✅ |
| 27 | Kalima 4 | World25 (base Kalima) | ✅ |
| 28 | Kalima 5 | World25 (base Kalima) | ✅ |
| 29 | Kalima 6 | World25 (base Kalima) | ✅ |
| 30 | Valley of Loren | World31 | ✅ |
| 31 | Land_of_Trials | World32 | ✅ |
| 32 | Devil Square 5 (disc 5) | World33 | ❌ **ausente** |
| 32 | Devil Square 6 (disc 6) | World33 | ❌ **ausente** |
| 32 | Devil Square 7 (disc 7) | World33 | ❌ **ausente** |
| 33 | Aida | World34 | ✅ |
| 34 | Crywolf Fortress | World35 | ✅ |
| 36 | Kalima 7 | World25 (base Kalima) | ✅ |
| 37 | Kanturu_I | World38 | ✅ |
| 38 | Kanturu_III | World39 | ✅ |
| 39 | Kanturu Event | World40 | ✅ |
| 40 | Silent Map? | World41 | ✅ |
| 41 | Barracks of Balgass | World42 | ✅ |
| 42 | Balgass Refuge | World43 | ✅ |
| 45 | Illusion Temple 1 | World47 (base Illusion Temple) | ✅ |
| 46 | Illusion Temple 2 | World47 (base Illusion Temple) | ✅ |
| 47 | Illusion Temple 3 | World47 (base Illusion Temple) | ✅ |
| 48 | Illusion Temple 4 | World47 (base Illusion Temple) | ✅ |
| 49 | Illusion Temple 5 | World47 (base Illusion Temple) | ✅ |
| 50 | Illusion Temple 6 | World47 (base Illusion Temple) | ✅ |
| 51 | Elvenland | World52 | ✅ |
| 52 | Blood Castle 8 | World12 (base Blood Castle) | ✅ |
| 53 | Chaos Castle 7 | World19 (base Chaos Castle) | ✅ |
| 56 | Swamp Of Calmness | World57 | ✅ |
| 57 | LaCleon | World58 | ✅ |
| 58 | LaCleon Boss | World59 | ✅ |
| 62 | Santa Village | World63 | ✅ |
| 63 | Vulcanus | World64 | ✅ |
| 64 | Duel Arena | World65 | ✅ |
| 65 | Doppelgaenger 1 | World66 | ✅ |
| 66 | Doppelgaenger 2 | World67 | ✅ |
| 67 | Doppelgaenger 3 | World68 | ✅ |
| 68 | Doppelgaenger 4 | World69 | ✅ |
| 69 | Fortress of Imperial Guardian 1 | World70 | ✅ |
| 70 | Fortress of Imperial Guardian 2 | World71 | ✅ |
| 71 | Fortress of Imperial Guardian 3 | World72 | ✅ |
| 72 | Fortress of Imperial Guardian 4 | World73 | ✅ |
| 79 | LorenMarket | World80 | ✅ |
| 80 | Karutan 1 | World81 | ✅ |
| 81 | Karutan 2 | World82 | ✅ |

Pastas `World*` no cliente **sem mapa correspondente no servidor Season 6** (conteúdo extra/custom do Data, não jogável via OpenMU S6): World0, World55, World56, World74, World75, World76, World77, World78, World79, World83, World84, World85, World86, World88, World93.

> Notas: `World55`/`World56` e `World74`–`World79` são cenas de login/seleção de personagem do cliente (WD 54/55/73/74/77/78), não mapas jogáveis. `World0` e `World83`+ vêm do Data de cliente mais novo que o enum `WD_*` deste cliente (0–81) e sem definição no OpenMU Season 6 — não entram no jogo pelas gates atuais. `Exile` (World6) e Devil Square 5–7 (World33) existem no servidor, mas a pasta está ausente neste Data do cliente.


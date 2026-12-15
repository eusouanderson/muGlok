# Mapeamento Completo de Skills — 16 Classes (`TASK-042`)

Documento consolidado (`2026-12-15`) com **todas as skills existentes no servidor OpenMU Season 6** e a proposta de distribuição entre todas as **16 classes** do MuGlok (especialmente das novas classes `#8`–`#16`), pronto para revisão e implementação incremental.

> **Fontes reais auditadas no repositório:**
> - `server-openmu/src/Persistence/Initialization/VersionSeasonSix/SkillsInitializer.cs`
> - `server-openmu/src/Persistence/Initialization/Skills/SkillNumber.cs`
> - `server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Orbs.cs`
> - `server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Scrolls.cs`
> - `server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Weapons.cs`
> - `server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/RealMuImportedWeapons.g.cs`
> - `server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Pets.cs`
> - `server-openmu/src/Persistence/Initialization/CharacterClasses/ClassExtendedHeroes.cs`
> - `server-openmu/src/Persistence/Initialization/VersionSeasonSix/TestAccounts/Herois.cs` e `Herois2.cs`
> - `client-crossplatform/source/SkillManager.cpp`, `UIGuildInfo.cpp` e `I:\MuGlok-Dev\run-pc-test\Data\Local\RealMuClassReq.tsv`

---

## Legenda das 16 Classes do MuGlok

### Clássicas (`#1`–`#7`, índices `0..6`)
- `DW` = **#1 Dark Wizard** (`0/1/2`) · Cajado + Escudo
- `DK` = **#2 Dark Knight** (`4/5/6`) · Espada/Machado/Lança/Maça + Escudo
- `Elf` (`ME`/`HE`) = **#3 Fairy Elf** (`8/9/10`) · Arco/Besta + Aljava/Cura/Buffs
- `MG` = **#4 Magic Gladiator** (`12/13`) · Espada + Cajado (híbrido)
- `DL` = **#5 Dark Lord** (`16/17`) · Cetro + Escudo + Dark Horse/Raven
- `Sum` (`BS`/`DM`) = **#6 Summoner** (`20/21/22`) · Stick + Book (curse/summon/drain)
- `RF` = **#7 Rage Fighter** (`24/25`) · Garra dual + Pergaminhos físicos

### Novas classes estendidas (`#8`–`#16`, índices `7..15`)
- `GL` = **#8 Grow Lancer** (`28/29`) · Lança + Escudo
- `RW` = **#9 Rune Wizard** (`32/33`) · Rune Mace + Escudo
- `SL` = **#10 Slayer** (`36/37`) · Espadas curtas dual
- `GC` = **#11 Gun Crusher** (`40/41`) · Magic Guns (sem consumo de flecha)
- `WW` = **#12 White Wizard** (`44/45`) · Cajado + Livro (mago sagrado/suporte)
- `LM` = **#13 Mage / Lemuria** (`48/49`) · Orb + Escudo (mago elemental/raio)
- `IK` = **#14 Illusion Knight** (`52/53`) · Espadas dual
- `AL` = **#15 Alchemist** (`56/57`) · Cajado (veneno, maldições, cura e buffs)
- `CR` = **#16 Crusader** (`60/61`) · Martelo + Escudo (paladino físico + suporte)

---

## 1. Scrolls & Parchments — Grupo `15` (36 itens / 36 skills)

Todos os 36 itens abaixo estão disponíveis na loja do **Thompson / Skill Master (`231`)** em Lorencia `(124,136)`.

| Item | ID | Skill | Classes atuais (S6) | Proposta novas classes (`#8`–`#16`) |
| --- | ---: | --- | --- | --- |
| `15:0` | 1 | **Poison** | DW, MG | `AL` |
| `15:1` | 2 | **Meteorite** | DW, MG, Sum | `GC`, `WW`, `LM` |
| `15:2` | 3 | **Lightning** | DW, MG, **RW** | `RW` (já tem), `GC`, `WW`, `LM` |
| `15:3` | 4 | **Fire Ball** | DW, MG, Sum | `GC`, `WW`, `AL` |
| `15:4` | 5 | **Flame** | DW, MG | `WW`, `AL` |
| `15:5` | 6 | **Teleport** | DW/SM/GM, **RW** | `RW` (já tem), `WW`, `LM` |
| `15:6` | 7 | **Ice** | DW, MG, Sum | `RW`, `LM` |
| `15:7` | 8 | **Twister** | DW, MG | `WW`, `LM` |
| `15:8` | 9 | **Evil Spirit** | DW, MG, **RW** | `RW` (já tem), `LM` |
| `15:9` | 10 | **Hellfire** | DW, MG, **RW** | `RW` (já tem), `WW`, `AL` |
| `15:10` | 11 | **Power Wave** | DW, MG, Sum, **RW** | `RW` (já tem), `GC`, `WW`, `LM` |
| `15:11` | 12 | **Aqua Beam** | DW, MG, **RW** | `RW` (já tem), `LM` |
| `15:12` | 13 | **Cometfall** | DW, MG | `WW` |
| `15:13` | 14 | **Inferno** | DW, MG | `WW`, `AL` |
| `15:14` | 15 | **Teleport Ally** | SM/GM | `WW` |
| `15:15` | 16 | **Soul Barrier** | DW/SM/GM, **RW** | `RW` (já tem), `WW`, `LM` |
| `15:16` | 38 | **Decay** | SM/GM, **RW** | `RW` (já tem), `LM`, `AL` |
| `15:17` | 39 | **Ice Storm** | SM/GM, **RW** | `RW` (já tem), `LM` |
| `15:18` | 40 | **Nova** | SM/GM | `WW` |
| `15:19` | 215 | **Chain Lightning** | Sum | `RW`, `LM` |
| `15:20` | 214 | **Drain Life** | Sum | `AL` |
| `15:21` | 230 | **Lightning Shock** | Sum | `RW`, `LM` |
| `15:22` | 217 | **Damage Reflection** | Sum | `AL`, `CR` |
| `15:23` | 218 | **Berserker** | Sum | `SL`, `AL` |
| `15:24` | 219 | **Sleep** | Sum | `AL`, `WW` |
| `15:26` | 221 | **Weakness** | BS/DM | `AL` |
| `15:27` | 222 | **Innovation** | BS/DM | `AL` |
| `15:28` | 233 | **Expansion of Wizardry** | SM/GM | `RW`, `WW`, `LM` |
| `15:29` | 237 | **Gigantic Storm** | MG | `RW`, `LM`, `GC` |
| `15:30` | 262 | **Chain Drive** | RF | `SL`, `IK` |
| `15:31` | 263 | **Dark Side** | RF | `SL`, `IK` |
| `15:32` | 264 | **Dragon Roar** | RF | `CR` |
| `15:33` | 265 | **Dragon Slasher** | RF | `GL`, `IK` |
| `15:34` | 266 | **Ignore Defense** | RF | `GL`, `SL`, `IK` |
| `15:35` | 267 | **Increase Health** | RF | `CR`, `GL` |
| `15:36` | 268 | **Increase Block** | RF | `GL`, `CR` |

---

## 2. Orbs, Crystals & DL Scrolls — Grupo `12` (22 itens → 28 skills)

Todos os 28 itens (`+0` a `+6` no `Orb of Summoning`) estão disponíveis na loja do **Thompson / Skill Master (`231`)**.

| Item | ID | Skill | Classes atuais (S6) | Proposta novas classes (`#8`–`#16`) |
| --- | ---: | --- | --- | --- |
| `12:7` | 41 | **Twisting Slash** | DK, MG *(skill já libera `GL`, Orb ainda não)* | `GL`, `SL`, `IK`, `CR` |
| `12:8` | 26 | **Heal** | Elf | `WW`, `LM`, `AL`, `CR` |
| `12:9` | 27 | **Greater Defense** | Elf | `WW`, `AL`, `CR` |
| `12:10` | 28 | **Greater Damage** | Elf | `WW`, `AL`, `CR` |
| `12:11` `+0..+6` | 30–36 | **Summon** (Goblin, Stone Golem, Assassin, Elite Yeti, Dark Knight, Bali, Soldier) | Elf | Manter exclusivo da Elf *(opcional liberar `AL`)* |
| `12:12` | 42 | **Rageful Blow** | BK/BM *(skill já libera `GL`, Orb ainda não)* | `GL`, `SL`, `IK`, `CR` |
| `12:13` | 47 | **Impale** | DK, MG | `GL` (lança!), `CR` |
| `12:14` | 48 | **Swell Life** | DK | `GL`, `CR` |
| `12:16` | 55 | **Fire Slash** | MG | `SL`, `IK` |
| `12:17` | 52 | **Penetration** | Elf | `GC` |
| `12:18` | 51 | **Ice Arrow** | ME/HE | `GC` |
| `12:19` | 43 | **Death Stab** | BK/BM *(skill já libera `GL`, Orb ainda não)* | `GL`, `SL`, `IK` |
| `12:44` | 232 | **Strike of Destruction** | BK/BM | `GL`, `SL`, `IK`, `CR` |
| `12:45` | 235 | **Multi-Shot** | ME/HE | `GC` |
| `12:46` | 234 | **Recovery** | ME/HE | `WW`, `LM`, `AL`, `CR` |
| `12:47` | 236 | **Flame Strike** | MG | `GC`, `IK`, `SL` |
| `12:21` | 61 | **Fire Burst** | DL | `GC`, `CR` |
| `12:22` | 63 | **Summon (Party)** | DL | `CR`, `WW` *(opcional)* |
| `12:23` | 64 | **Increase Critical Damage** | DL | `CR`, `GL` |
| `12:24` | 65 | **Electric Spike** | DL | `GC`, `CR` |
| `12:35` | 78 | **Fire Scream** | DL | `GC` |
| `12:48` | 238 | **Chaotic Diseier** | DL | `GC` |

---

## 3. Skills de Arma, Escudo, Livros Summoner e Montarias/Pets (18 skills)

| Origem | ID | Skill | Classes atuais (S6) | Proposta novas classes (`#8`–`#16`) |
| --- | ---: | --- | --- | --- |
| Escudos | 18 | **Defense** | DK, DL, MG, **GL** | `GL`, `RW`, `LM`, `CR` *(todas que equipam escudo)* |
| Espada/Machado/Martelo | 19 | **Falling Slash** | DK, DL, MG, RF, **GL** | `GL`, `SL`, `IK`, `CR` |
| Espada/Lança | 20 | **Lunge** | DK, DL, MG, **GL** | `GL`, `SL`, `IK` |
| Espada/Maça | 21 | **Uppercut** | DK, DL, MG, **GL** | `GL`, `SL`, `IK`, `CR` |
| Espada/Lança/Machado | 22 | **Cyclone** | DK, DL, MG, **GL** | `GL`, `SL`, `IK`, `CR` |
| Espadas | 23 | **Slash** | DK, DL, MG, **GL** | `GL`, `SL`, `IK` |
| Arco / Magic Gun | 24 | **Triple Shot** | Elf | `GC` *(habilitar nas armas de fogo do Gun Crusher)* |
| Rune Blade / Espada MG | 56 | **Power Slash** | MG | `IK`, `SL` |
| Scepter | 66 | **Force Wave** | DL | `CR` |
| Book of Sahamutt (`5:21`) | 223 | **Explosion** | Sum | `AL` *(opcional)* |
| Book of Neil (`5:22`) | 224 | **Requiem** | Sum | `AL` *(opcional)* |
| Book of Lagle (`5:23`) | 225 | **Pollution** | Sum | `AL` *(opcional)* |
| Garra RF | 260 | **Killing Blow** | RF | Exclusiva RF |
| Garra RF | 261 | **Beast Uppercut** | RF | Exclusiva RF |
| Garra RF (`Phoenix Soul Star`) | 270 | **Phoenix Shot** | RF | Exclusiva RF |
| Pet Dinorant (`13:3`) | 49 | **Fire Breath** | DK | Pode liberar `All` *(pet montável)* |
| Pet Dark Horse (`13:4`) | 62 | **Earthshake** | DL | Exclusiva DL |
| Pet Fenrir (`13:37`) | 76 | **Plasma Storm** | `AllMastersAndSecondClass` | Já cobre Masters `#8`–`#16` via `AllSecondClass`/`AllMasters` |

---

## 4. Demais Skills no Servidor (Inatas, Eventos, Monstros e Master Tree)

1. **Inatas / Quest (5):**
   - `17` **Energy Ball** (DW, MG, **RW** → sugerido liberar também `WW`, `LM`, `AL`)
   - `58` **Nova Start** (SM/GM — estado interno da Nova)
   - `60` **Force** (DL — opcional `CR`)
   - `77` **Infinity Arrow** (Muse Elf / High Elf)
   - `269` **Charge** (RF)
2. **Castle Siege (12):** `44` Crescent Moon Slash, `45` Lance, `46` Starfall, `57` Spiral Slash, `67` Stun, `68` Cancel Stun, `69` Swell Mana, `70` Invisibility, `71` Cancel Invisibility, `72` Abolish Magic, `73` Mana Rays, `74` Fire Blast.
3. **Illusion Temple (4):** `210` Spell of Protection, `211` Spell of Restriction, `212` Spell of Pursuit, `213` Shield Burn (já configuradas para `All`).
4. **Monstros / Bosses / Consumíveis internos (13 — não são skills de jogador):** `50` Flame of Evil, `79` Explosion, `150` MonsterSkill, `200` SummonMonster, `201` MagicAttackImmunity, `202` PhysicalAttackImmunity, `203` PotionofBless, `204` PotionofSoul, `239` DoppelgangerSelfExplosion, `250` SelupanPoison, `251` SelupanIceStorm, `252` SelupanIceStrike, `253` SelupanFall.
5. **Master Skill Tree (`300`–`617`):** passivas e upgrades (`Strengthener` / `Proficiency` / `Mastery`) das 7 classes clássicas. *(Nota: a UI da Master Skill Tree no cliente ainda indexa apenas as 7 árvores base `0..6`.)*

---

## 5. Kit Consolidado Proposto por Classe Nova (`#8`–`#16`)

| Classe | Combate / Dano | Buffs / Suporte / Mobilidade |
| --- | --- | --- |
| **#8 Grow Lancer** | `FallingSlash`, `Lunge`, `Uppercut`, `Cyclone`, `Slash`, `Impale`, `TwistingSlash`, `RagefulBlow`, `DeathStab`, `StrikeOfDestruction`, `DragonSlasher` | `Defense`, `SwellLife`, `IgnoreDefense`, `IncreaseHealth`, `IncreaseBlock`, `IncreaseCriticalDamage` |
| **#9 Rune Wizard** | `EnergyBall`, `PowerWave`, `Lightning`, `Ice`, `EvilSpirit`, `Hellfire`, `AquaBeam`, `Decay`, `IceStorm`, `ChainLightning`, `LightningShock`, `GiganticStorm` | `Teleport`, `SoulBarrier`, `ExpansionOfWizardry`, `Defense` |
| **#10 Slayer** | `FallingSlash`, `Lunge`, `Uppercut`, `Cyclone`, `Slash`, `TwistingSlash`, `DeathStab`, `RagefulBlow`, `StrikeOfDestruction`, `FireSlash`, `PowerSlash`, `FlameStrike`, `ChainDrive`, `DarkSide` | `IgnoreDefense`, `Berserker` |
| **#11 Gun Crusher** | `TripleShot`, `Penetration`, `IceArrow`, `MultiShot`, `PowerWave`, `FireBall`, `Lightning`, `Meteorite`, `FireBurst`, `FireScream`, `ElectricSpike`, `ChaoticDiseier`, `FlameStrike`, `GiganticStorm` | — *(foco em disparos e projéteis)* |
| **#12 White Wizard** | `EnergyBall`, `PowerWave`, `FireBall`, `Lightning`, `Meteorite`, `Flame`, `Twister`, `Hellfire`, `Cometfall`, `Inferno`, `Nova` | `Teleport`, `TeleportAlly`, `SoulBarrier`, `ExpansionOfWizardry`, `Heal`, `GreaterDefense`, `GreaterDamage`, `Recovery`, `Sleep` |
| **#13 Mage (Lemuria)** | `EnergyBall`, `PowerWave`, `Ice`, `Lightning`, `Meteorite`, `Twister`, `AquaBeam`, `EvilSpirit`, `Decay`, `IceStorm`, `ChainLightning`, `LightningShock`, `GiganticStorm` | `Teleport`, `SoulBarrier`, `ExpansionOfWizardry`, `Heal`, `Recovery`, `Defense` |
| **#14 Illusion Knight** | `FallingSlash`, `Lunge`, `Uppercut`, `Cyclone`, `Slash`, `TwistingSlash`, `DeathStab`, `RagefulBlow`, `StrikeOfDestruction`, `FireSlash`, `PowerSlash`, `FlameStrike`, `ChainDrive`, `DarkSide`, `DragonSlasher` | `IgnoreDefense` |
| **#15 Alchemist** | `EnergyBall`, `Poison`, `Decay`, `FireBall`, `Flame`, `Hellfire`, `Inferno`, `DrainLife` *(+ opcional livros `Explosion`, `Requiem`, `Pollution`)* | `Sleep`, `Weakness`, `Innovation`, `DamageReflection`, `Berserker`, `Heal`, `Recovery`, `GreaterDefense`, `GreaterDamage` |
| **#16 Crusader** | `FallingSlash`, `Uppercut`, `Cyclone`, `Impale`, `TwistingSlash`, `RagefulBlow`, `StrikeOfDestruction`, `DragonRoar`, `ForceWave`, `FireBurst`, `ElectricSpike` | `Defense`, `SwellLife`, `IncreaseCriticalDamage`, `IncreaseHealth`, `IncreaseBlock`, `DamageReflection`, `Heal`, `GreaterDefense`, `GreaterDamage`, `Recovery` |

---

## 6. Checklist Técnico para Implementação (`TASK-042`)

Para que uma skill funcione ponta a ponta (comprável no Thompson, utilizável sem aparecer em vermelho no inventário, aprendível com clique direito e conjurável com animação/dano), é obrigatório alinhar **4 camadas**:

1. **`SkillsInitializer.cs` (servidor):** incluir o grupo da classe (`CharacterClasses.AllLancers`, `AllRuneWizards`, `AllSlayers`, `AllGunCrushers`, `AllWhiteWizards`, `AllMages`, `AllIllusionKnights`, `AllAlchemists`, `AllCrusaders`) em `CreateSkill(...)`.
2. **`Orbs.cs` / `Scrolls.cs` / `Weapons.cs` (servidor):**
   - Liberar os mesmos grupos em `QualifiedCharacters` de `Orbs.cs` e `Scrolls.cs` (senão o player tem a skill, mas não consegue clicar direito no pergaminho/orb para aprender).
   - Para armas/escudos novos (ex.: Magic Guns do Gun Crusher receberem `SkillNumber.TripleShot`), associar `Skill` em `RealMuImportedWeapons.g.cs` / `import_realmu_items.py` / `Weapons.cs`.
3. **`RealMuClassReq.tsv` (cliente):** atualizar a tabela estendida gerada por `tools/import_realmu_items.py` (ou entrada complementar) para que `Item_Eng.bmd` + `RealMuModelRegistry` saibam que `12:*` e `15:*` podem ser usados pelas classes `7..15` no inventário/loja.
4. **Animações e casts no cliente C++ (`ZzzCharacter.cpp` / `SkillManager.cpp` / `ZzzEffect*.cpp`):**
   - Auditar pontos onde o cliente restringe conjuração ou seleção de animação por `GetBaseClass(...)` para garantir que `#8`–`#16` conjurem as skills mapeadas sem travar o personagem.
   - Executar a implementação **em lotes pequenos** (ex.: Lote 1 `#8–#9`, Lote 2 `#10–#11`, Lote 3 `#12–#13`, Lote 4 `#14–#16`) respeitando os guardrails de build/memória do [AGENTS.md](../AGENTS.md).

# Árvore do Legado (Legacy of Power) — Auditoria e Arquitetura V1

> **Status:** Aprovado para implantação V1 (`2026-12-28`).
> **Escopo:** `server-openmu/` (C# `.NET 10`) + `client-crossplatform/` (C++ Windows Win32/OpenGL 1.1 & Android `arm64-v8a`/OpenGL ES 2.0).

## 1. Arquitetura Base Confirmada
- **16 Classes (`0..15`, `Number 0..63`):** `CharacterClassNumber.cs` / `CharacterClassInitialization.cs` (OpenMU) e `Defined_Global.h` / `CharacterManager.h` / `Platform/Class16Codec.h` (cliente).
- **Atributos em Cache Lock-Free:** `ComposableAttribute.cs` (`Value => _cachedValue ?? GetAndCacheValue()`) + `Stats.cs`. Bônus passivos entram via `LegacyTreePowerUps : IDisposable` (espelhando `AccountAttributeGrantPowerUps.cs`), acoplado em `Player.cs` (`ReleaseAttributeSystem()` e `OnPlayerEnteredWorldAsync()`). Zero código da árvore dentro de `AttackableExtensions.CalculateDamageAsync`.
- **Morte Atômica de Monstros:** `NpcHealth.cs` usa `Interlocked.CompareExchange` garantindo exatamente um golpe `DamageOutcome.Lethal`. `AttackableNpcBase.cs` dispara `IAttackableGotHitPlugIn` e `IAttackableGotKilledPlugIn`.
- **Persistência Dual-Mode:** `Character.LegacyTreeState` (`byte[]?`, serialização binária determinística `"MGLT"` v1), herdado por `BasicModel` (`-demo` InMemory) e `EntityFramework` (PostgreSQL), exatamente no mesmo padrão de `MuHelperConfiguration`.
- **Protocolo `0xF3`:** `0xF3 0xE2` já está em uso por `MonsterHealthPacketExtensions.cs`. Faixa `0xF3 0xE3..0xE6` é livre em ambas as direções.
- **UI & Tecla `T`:** Em `NewUIHotKey.cpp`, `'T'` estava dentro de `#ifdef BUTTONS_SEASON6` (não definido no build atual; Quests abrem por `'C'`). V1 vincula **`T`** à `INTERFACE_LEGACY_TREE` no PC e adiciona botão **`LEGADO`** (com badge de pontos disponíveis) no menu expansível Android (`MobileHudLayout`).

## 2. Catálogo Inicial de 14 Chefes Reais (`LegacyBossCatalog`, 24 Pontos Totais)
| BossKey | Nome | Monster# | Mapa (ID) | Tier | Pontos |
| :---: | :--- | :---: | :--- | :---: | :---: |
| `101` | Ice Queen | `25` | Devias (`2`) | 1 | 1 |
| `102` | Gorgon | `18` | Dungeon (`1`) | 1 | 1 |
| `103` | Red Dragon | `44` | Lorencia (`0`) | 1 | 1 |
| `104` | White Wizard | `135` | Lorencia (`0`) | 1 | 1 |
| `201` | Balrog | `38` | LostTower (`4`) | 2 | 1 |
| `202` | Hydra | `49` | Atlans (`7`) | 2 | 1 |
| `301` | Zaikan | `59` | Tarkan (`8`) | 3 | 2 |
| `302` | Hell Maine | `309` | Aida (`33`) | 3 | 2 |
| `303` | Dark Phoenix | `77` | Icarus (`10`) | 3 | 2 |
| `401` | Erohim | `295` | Land of Trials (`31`) | 4 | 2 |
| `402` | Balgass | `349` | Crywolf (`34`) | 4 | 2 |
| `403` | Nightmare | `361` | Kanturu Event (`39`) | 4 | 2 |
| `501` | Selupan | `459` | Raklion Boss (`58`) | 5 | 3 |
| `502` | Kundun | `275` | Kalima 7 (`36`) | 5 | 3 |

*Cidades/regiões para expansão futura (`M5`+):* Lorencia residente (Skeleton King), Noria residente, Elvenland, Swamp of Calmness (Medusa), Vulcanus, Karutan 2, Swamp of Darkness e mapas custom (`TASK-103`/`TASK-107`).

## 3. Regras de Recompensa & Segurança (Server-Authoritative)
- **Primeira derrota única por personagem e por `BossKey`** (sem farm infinito).
- **Elegibilidade na morte:** autor do golpe fatal + membros da Party no mesmo mapa (`<= 25` tiles) + qualquer atacante online no mesmo mapa com `>= 5%` do HP máximo nos últimos `120s`.
- **Atomicidade:** lock por `Character` (`ConditionalWeakTable<Character, object>`) + `NpcHealth` single-lethal + invariante `spent + available == earned`.
- **Anti-Tamper:** cliente nunca envia valor de bônus, custo ou saldo; apenas `nodeId` + `expectedCurrentRank`. Rate-limit: `200 ms` (`0xE4`), `1000 ms` (`0xE3`/`0xE6`). Rejeita upgrade morto/em Trade.

## 4. Protocolo `0xF3 0xE3..0xE6` (Little-Endian)
- `C→S 0xC1 0xF3 0xE3` (5 B): `SyncRequest` (`[C1][05][F3][E3][catalogVer:u8]`).
- `S→C 0xC2 0xF3 0xE3`: `Snapshot` (`[C2][lenHi][lenLo][F3][E3][flags:u8][availPts:u16][spentPts:u16][resetCount:u16][nodeCount:u8][bossCount:u8]` + nodes `{nodeId:u16, rank:u8}` + bosses `{bossKey:u16, defeated:u8, rewardPts:u8}`).
- `C→S 0xC1 0xF3 0xE4` (7 B): `UpgradeNodeRequest` (`[C1][07][F3][E4][nodeId:u16][expectedRank:u8]`).
- `S→C 0xC1 0xF3 0xE4` (12 B): `UpgradeNodeResponse` (`[C1][10][F3][E4][result:u8][nodeId:u16][newRank:u8][availPts:u16][spentPts:u16]`).
- `S→C 0xC1 0xF3 0xE5` (13 B): `BossRewardNotify` (`[C1][12][F3][E5][bossKey:u16][pointsGained:u8][newAvailPts:u16][defeatedCount:u16][totalBosses:u16]`).
- `C→S 0xC1 0xF3 0xE6` (5 B): `ResetRequest` (`[C1][05][F3][E6][confirmToken:u8]`).
- `S→C 0xC1 0xF3 0xE6` (9 B): `ResetResponse` (`[C1][09][F3][E6][result:u8][availPts:u16][resetCount:u16]`).

## 5. Os 6 Ramos (30 Nós, Base Compartilhada para 16 Classes)
Orçamento V1 = **24 pts** (1 ramo completo = **16 pts**; 6 ramos = **96 pts**), incentivando escolhas de build (`+8%` a `+15%` de poder efetivo máximo).
1. **Força (`101..105`, Rubi):** `PhysicalBaseDmg`, `TotalStrength`, `CriticalDamageBonus`, `DefenseIgnoreChance`, `AttackDamageIncrease`.
2. **Proteção (`201..205`, Âmbar):** `DefenseFinal`, `DefenseRatePvm`, `ArmorDamageDecrease`, `MaximumShield`, `DamageReceiveDecrement` (mult).
3. **Energia (`301..305`, Safira):** `WizardryBaseDmg`+`CurseBaseDmg`, `MaximumMana`+`TotalEnergy`, `ManaUsageReduction`, `ManaRecoveryMultiplier`, `WizardryAttackDamageIncrease`+`CurseAttackDamageIncrease`.
4. **Agilidade (`401..405`, Esmeralda):** `AttackSpeedAny` (cap 200), `AttackRatePvm`, `TotalAgility`, `CriticalDamageChance`, `DoubleDamageChance`.
5. **Vitalidade (`501..505`, Jade):** `MaximumHealth`, `TotalVitality`, `HealthRecoveryMultiplier`, `HealthAfterMonsterKillAbsolute`, `MaximumHealth` (mult).
6. **Maestria (`601..605`, Ouro):** `SkillDamageBonus`, `BonusExperienceRate`, `ExcellentDamageChance`, `BonusItemDropRate`+`MoneyAmountRate`, `FinalDamageBonus`.

## 6. ADRs
- **`ADR-LT-01`:** Bônus via `AttributeSystem` (`LegacyTreePowerUps`), sem alterar `AttackableExtensions.cs`.
- **`ADR-LT-02`:** Persistência em `Character.LegacyTreeState` (`byte[]?`, `"MGLT"` v1) compatível com `BasicModel` e `EF Core` sem quebrar `SourceGenerator`.
- **`ADR-LT-03`:** Opcodes `0xF3 0xE3..0xE6` seguindo o precedente `0xF3 0xE2`.
- **`ADR-LT-04`:** Catálogo data-driven versionado com `AllowedClassMask` (16 bits) para expansão futura por classe.
- **`ADR-LT-05`:** Núcleo C++17 puro em `Platform/LegacyTree/` testável offline via `g++`.
- **`ADR-LT-06`:** UI Grimório *Obsidian & Antique Gold* sobre `EnhancedUiStyle` + pool fixo de 64 partículas 2D obedecendo `EnhancedConfig::particles_quality`; tecla **`T`** no PC e botão **`LEGADO`** com badge no Android.

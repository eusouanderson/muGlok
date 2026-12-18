# Mapas do jogo e comandos `/move` — MU ALL SEASONS (servidor Season 6)

> Levantamento no código do servidor em 2026-12-18. Fontes:
> registro de mapas em `server-openmu/src/Persistence/Initialization/VersionSeasonSix/GameMapsInitializer.cs`,
> números de mapa nas classes de `Maps/` (S6/095d/075) e WarpList em `VersionSeasonSix/Gates.cs`
> (nomes em `Properties/WarpNames.resx`).
> **Problemas de warp reportados pelo utilizador em 2026-12-18 estão na seção 4 (task TASK-104).**

## 1. Resumo

| Item | Quantidade | Fonte |
|---|---|---|
| Mapas definidos na configuração S6 | **81** | `GameMapsInitializer.MapInitializerTypes` |
| Destinos de `/move` (WarpList) | **50 entradas** | `VersionSeasonSix/Gates.cs` |
| Mapas sem `/move` (instâncias/eventos por NPC) | 31 definições* | Blood/Chaos/DevilSquare/Kalima/Illusion/Doppelganger/ImperialElite etc. |

\* Várias entradas da WarpList apontam para o **mesmo mapa** em gates/níveis diferentes
(ex.: `Devias`, `Devias2`, `Devias3`, `Devias4` → mapa Devias nº 2). Nem todo mapa definido
tem warp: os de evento são instâncias criadas pelo sistema de eventos/NPC, não pelo `/move`.

O `/move` de jogador normal (`MoveChatCommandPlugIn`) aceita:

- o **nome** da entrada da WarpList (inglês, sem diferenciar maiúsculas/minúsculas), ou
- o **número do mapa** (`ushort`), resolvido contra o gate da WarpList daquele mapa.

Cada entrada tem custo em zen e nível mínimo definidos em `Gates.cs` (detalhe por entrada no arquivo).

## 2. Mapa: número → nome no servidor

Números extraídos das constantes `Number`/overrides `MapNumber` de cada classe de mapa.
Instâncias de evento compartilham o número do mapa-base (ex.: DevilSquare 1–4 = nº 9).

| Nº | Mapa | Nº | Mapa | Nº | Mapa |
|---|---|---|---|---|---|
| 0 | Lorencia | 24 | Kalima1 | 53 | ChaosCastle7 |
| 1 | Dungeon | 25 | Kalima2 | 56 | SwampOfCalmness |
| 2 | Devias | 26 | Kalima3 | 57 | Raklion |
| 3 | Noria | 27 | Kalima4 | 58 | RaklionBoss |
| 4 | LostTower | 28 | Kalima5 | 62 | SantaVillage |
| 5 | Exile | 29 | Kalima6 | 63 | Vulcanus |
| 6 | Arena | 30 | ValleyOfLoren | 64 | DuelArena |
| 7 | Atlans | 31 | LandOfTrials | 65-68 | Doppelgaenger1-4 |
| 8 | Tarkan | 32 | DevilSquare5, 6, 7 | 69-72 | FortressOfImperialGuardian1-4 |
| 9 | DevilSquare1, 2, 3, 4 | 33 | Aida | 75 | UrukCoast |
| 10 | Icarus | 34 | CrywolfFortress | 76 | AcheronSanctuary |
| 11-17 | BloodCastle1-7 | 36 | Kalima7 | 79 | LorenMarket |
| 18-23 | ChaosCastle1-6 | 37 | KanturuRuins | 80 | Karutan1 |
| 52 | BloodCastle8 | 38 | KanturuRelics | 81 | Karutan2 |
|  |  | 39 | KanturuEvent | 82 | EventSquare |
|  |  | 40 | SilentMap | 83 | SwampOfDarkness |
|  |  | 41 | BarracksOfBalgass | 84 | Acheron |
|  |  | 42 | BalgassRefuge | 85 | Debenter |
|  |  | 45-50 | IllusionTemple1-6 | 87 | Ferea |
|  |  |  |  | 92 | CustomArena |

- **Elvenland:** número não resolvido pelas constantes pesquisadas (arquivos S6/095d/075) — confirmar (TASK-104).
- Buracos na numeração (35, 43, 44, 51, 54-55, 59-61, 73-74, 77-78, 86, 88-91) são números não usados nesta configuração.

## 3. Comandos `/move` (WarpList completa — 50 entradas)

Grafias com underline são literais e devem ser digitadas exatamente assim.

```text
/move Arena
/move Lorencia
/move Noria
/move Devias
/move Devias2
/move Devias3
/move Devias4
/move Dungeon
/move Dungeon2
/move Dungeon3
/move Atlans
/move Atlans2
/move Atlans3
/move LostTower
/move LostTower2
/move LostTower3
/move LostTower4
/move LostTower5
/move LostTower6
/move LostTower7
/move Tarkan
/move Tarkan2
/move Icarus
/move LorenDeep
/move Aida1
/move Crywolf
/move Aida2
/move KanturuRuins1
/move KanturuRuins2
/move KanturuRelics
/move Elveland
/move Elveland2
/move PeaceSwamp
/move Raklion
/move Vulcanus
/move Elveland3
/move LorenMarket
/move KanturuRuins3
/move Karutan1
/move Karutan2
/move LaCleon
/move Swamp_of_Darkness
/move Barracks
/move Uruk_Coast
/move Acheron_Sanctuary
/move Event_Square
/move Acheron
/move Debenter
/move Ferea
/move Custom_Arena
```

Equivalências úteis (warp → mapa): `Devias2/3/4`→Devias (2); `Atlans2/3`→Atlans (7);
`LostTower2-7`→LostTower (4); `Dungeon2/3`→Dungeon (1); `Tarkan2`→Tarkan (8);
`Aida1/Aida2`→Aida (33); `Elveland/2/3`→Elvenland; `KanturuRuins1/2/3`→KanturuRuins (37);
`PeaceSwamp`/`LaCleon`→gates de SwampOfCalmness (56) [confirmar gates na TASK-104].

## 4. Problemas reportados (2026-12-18) — warp cai na tela de login

Sintoma relatado pelo utilizador: o `/move` **executa** (warp acontece), mas a tela exibida é o
**mapa/fundo da tela de login/seleção de servidor**, em vez do mundo de destino.
Warps afetados (15):

```text
/move KanturuRuins1
/move KanturuRuins2
/move KanturuRelics
/move Elveland
/move Elveland2
/move PeaceSwamp
/move Ferea
/move Vulcanus
/move Elveland3
/move LorenMarket
/move KanturuRuins3
/move LaCleon
/move Uruk_Coast
/move Acheron_Sanctuary
/move Event_Square
```

Hipóteses a investigar (TASK-104, não são conclusões):

1. O cliente não tem mapeamento de cena (`WD_*`/`LoadWorld`) para o número do mapa de destino
   e cai no fallback da cena de login — provável nos mapas novos (UrukCoast 75, AcheronSanctuary 76,
   EventSquare 82, Ferea 87) e a verificar nos mundos clássicos (Kanturu 37-39, Elvenland, LorenMarket 79, Vulcanus 63).
2. Arquivos do mundo (`Data\WorldXX\...`) ausentes no staging `run-pc-test` para esses mapas.
3. Warp do servidor correto, mas cena do cliente não recarrega ao trocar de mapa (cache de mundo).

Correção e validação: ver `TASK-104` em `PROJECT_MEMORY/BACKLOG.md`.

## 5. Mapas sem `/move` (acesso por evento/NPC/instância)

BloodCastle1-8 (11-17, 52), ChaosCastle1-7 (18-23, 53), DevilSquare1-7 (9, 32),
Kalima1-7 (24-29, 36), IllusionTemple1-6 (45-50), Doppelgaenger1-4 (65-68),
FortressOfImperialGuardian1-4 (69-72), DuelArena (64), RaklionBoss (58, dentro de Raklion),
KanturuEvent (39, dentro de Kanturu), Exile (5), SantaVillage (62), SilentMap (40),
LandOfTrials (31), ValleyOfLoren (30) e Barragens/eventos correlatos — acesso e pré-requisitos
são definidos pelos respectivos sistemas de evento/gates, fora da WarpList de `/move`.

## 6. Spawn de monstros por mapa (levantamento 2026-12-18)

Método: análise das classes de mapa registradas (cadeia de herança S6 → 095d → 075);
conta como "tem spawn" quem define `CreateMonsterSpawns` com `yield return`,
`MonsterSpawnLayout.Select(...)` ou spawns dinâmicos do initializer
(ex.: `ImperialGuardianSpawns.GetSpawns(...)` nos Fortress of Imperial Guardian).

**63 dos 81 mapas têm spawn de monstro no initializer**, incluindo as cidades de campo
clássicas (Lorencia, Dungeon, Devias, Noria, LostTower, Atlans, Tarkan, Icarus, Elvenland)
e todas as instâncias (Blood Castle, Chaos Castle, Devil Square, Kalima, Illusion Temple,
Doppelganger via evento, Imperial Guardian).

**18 mapas sem spawn de monstro no initializer:**

| Grupo | Mapas | Observação |
|---|---|---|
| Cidades/áreas sem monstros por desenho | LorenMarket (79), SantaVillage (62), Arena (6), DuelArena (64), Exile (5), SilentMap (40) | Provavelmente intencional (mercado/evento/PvP/vazio); SilentMap e Exile a confirmar |
| Mapas novos/custom vazios | UrukCoast (75), AcheronSanctuary (76), EventSquare (82), Acheron (84), Debenter (85), Ferea (87), CustomArena (92) | Definidos e com `/move`, mas sem nenhum monstro configurado — ver TASK-107 |
| Monstros só em runtime (evento/minigame) | Doppelgaenger1-4 (65-68), ValleyOfLoren (30) | Doppelganger: spawns pelo minigame (`DoppelgangerMonsterSpawn.cs`); ValleyOfLoren: mapa de siege/evento, sem spawn estático |

Popular os mapas novos vazios: `TASK-107` em `PROJECT_MEMORY/BACKLOG.md`.

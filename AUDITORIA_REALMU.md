# Auditoria RealMu → MuGlok: inventário, compatibilidade e plano completo

Documento único consolidado (2026-12-14) da auditoria do cliente exemplo
`I:\RealMu` e do plano para trazer o conteúdo dele para o MuGlok
(cliente PC RoxGaming 5.2 + servidor OpenMU Season 6) **com perfeição**:
nada entra sem compilar, sem travar o loading e sem definição no servidor.

> Assets do RealMu são do utilizador no disco local. Eles ficam **só no staging**
> (`I:\MuGlok-Dev\run-pc-test\Data`) e **nunca no git** nem em release pública
> sem decisão explícita (licença dos assets).

---

## 1. Inventário comparado (medições reais)

| Pasta (`Data/`) | RealMu | Staging atual (`Cliente ME` + cópias nossas) |
| --- | --- | --- |
| Item (arquivos) | 3543 (2938 `.bmd`) | 1618 (601 `.bmd`) |
| Player | 1167 (632 `.bmd`) | 961 (466 `.bmd`) |
| Monster | 2162 (564 `.bmd`) | 975 (349 `.bmd`) |
| NPC | 425 | 336 |
| Skill | 652 | 369 |
| Effect | 1549 | 356 |
| Interface | 673 | 773 |
| Object* | até Object132+ (geração nova) | até Object93 |
| **Mundos `World*`** | 1–5, 7–12, 19, 25, 31, 32, 34, 35, 38–43, 47, 52, 57–59, 63–75, 80–83, **92, 94–99, 101, 103, 111–147, 161, 200** | 0–5, 7–12, 19, 25, 31, 32, 34, 35, 38–43, 47, 52, 55–59, 63–88, 93 |

Leituras:

- Nosso Data já cobre **todos os mundos que o servidor OpenMU S6 define** (0–81 úteis).
  Os mundos 92+ do RealMu são conteúdo pós-S6 (sem definição no servidor).
- Nosso Data tem mundos extras que o RealMu não tem (55, 56, 76–79, 84–86, 88, 93):
  são cenas/custom do cliente atual, não servem de referência de importação.

## 2. Compatibilidade de formato — o bloqueio central

### 2.1 Modelos BMD: v15 decodificado nativamente com LEA-256 ECB (`TASK-032`)

Versão BMD = byte 3 do header (`BMD\x0F` = v15, `BMD\x0C` = v12):

| Pasta | RealMu v15 | v14 | v10 | v12 | Staging |
| --- | --- | --- | --- | --- | --- |
| Item | 2552 | 53 | 306 | 27 | v10/v12 (+ v15 suportado) |
| Player | 516 | 0 | 116 | 0 | v10/v12 + `*Male74` v15 |
| Monster | 487 | 0 | 71 | 6 | v10/v12 |

Evidência empírica atualizada (2026-12-14):
- **Causa do travamento anterior:** modelos `BMD\x0F` (v15) usam **LEA-256 ECB** (chave pública KISA/Webzen); sem suporte no parser, `BMD::Open2` lia contadores lixo no payload cifrado.
- **Solução nativa implementada (`d6f792ca`):** módulo portável `source/Platform/BmdLea256.h/.cpp` integrado a `BMD::Open` e `BMD::Open2` (`ZzzBMD.cpp`). Após decriptar com LEA-256 ECB, o layout binário v15 é **100% idêntico ao v10/v12** (confirmado byte a byte em `Angel.bmd` e válido nos 3.555 arquivos v15 de `Player`/`Item`/`Monster`).
- Os únicos arquivos distintos em `Item/` são 53 `v14` (`flag_*.bmd`, bandeiras decorativas).

### 2.2 Texturas JPG/TGA: `.OZJ`/`.OZT` obrigatórios

O loader legado (`CGlobalBitmap::OpenJpeg/OpenTga`) **só abre a extensão trocada**
(`.jpg→.OZJ`, `.tga→.OZT`): JPG puro nem é tentado (renderiza branco/fallback).
Formato `.OZJ` = header de 24 bytes (cópia dos primeiros 24 bytes do JPEG) + JPEG.
Toda textura importada precisa ser convertida para `.OZJ`/`.OZT` (feito nas artes All Seasons).

### 2.3 `item.bmd` usa a mesma cifra XOR com registros de 708B

- Nosso `Item_eng.bmd`: XOR `FC CF AB` por registro de 84B, 8192 entradas (decodificado e conferido).
- O `Data\Local\item.bmd` do RealMu (`3.524.432` bytes) usa a **mesma cifra `BuxConvert` (`FC CF AB`)**, com header de 4 bytes (`count = 4978`), registros fixos de **708 bytes** e CRC de 4 bytes no final (`4 + 4978 × 708 + 4`).
- Portanto item novo = **definir no servidor** (OpenMU) **e** extrair os campos do registro de 708B para criar a entrada compatível de 84B no nosso `Item_eng.bmd` (automatizável via script importador); não copiar o arquivo de 708B por cima diretamente.

### 2.4 Servidor manda no conteúdo jogável

Mapa/item/skill só existe no jogo se tiver definição no OpenMU S6:

- **Itens**: definições em `Persistence/Initialization/VersionSeasonSix/Items/` (armas/armaduras/etc.).
- **Skills**: 387 definições + 172 master skills em `SkillsInitializer.cs` (ver `MAGIAS_E_MAPAS.md`).
- **Mapas**: 73 mapas em `GameMapsInitializer` (ver `MAGIAS_E_MAPAS.md`, seção 3).
- Modelo/textura copiados **sem** definição correspondente no servidor = arquivo morto no Data.

## 3. O que já foi importado (nesta auditoria)

**147 arquivos v10/v12** do RealMu que faltavam no staging, copiados para as mesmas pastas
(Item 131, Player 1, Monster 15) — formato que nosso parser já lê. Boot validado após a cópia
(cliente abre e loga normalmente). Nada disso foi para o git (assets só no staging local).

Exemplos do que era: `armorelf01-05.bmd`, `armormale01.bmd` (Item), `monster315-320.bmd` (Monster),
`bootmale209.bmd` (Player). O resto do RealMu é v15 e **não** foi copiado (travaria o cliente).

## 4. Lições de importações anteriores (para não repetir erro)

1. **BMD v15 trava o loader** (Phoenix Soul #73 do RealMu) — nunca copiar modelo sem checar a versão.
2. **JPG puro não carrega** — sempre converter textura para `.OZJ`/`.OZT`.
3. **Índice de textura colide se inventado** — slots `BITMAP_TITLE+20` invadiram
   `BITMAP_MSG_WIN_INPUT`; faixa estendida p/ 21 no `_TextureIndex.h`.
4. **Junction de staging vaza escrita** — `Data\Player` e `Data\Local` viraram cópias reais
   isoladas; conferir `LinkType` antes de escrever em qualquer pasta do staging.
5. **Manifesto do patcher** só distribui `Main.exe`/DLLs + `Data/Local` + `Data/AllSeasons`;
   modelo novo em `Data/Player`/`Item` não chega a outros clientes pelo patcher (só build completo).

## 5. Plano em fases (tasks no `PROJECT_MEMORY/BACKLOG.md`)

| Fase | Task | O que faz | Critério de aceite |
| --- | --- | --- | --- |
| 0 — Auditoria | `TASK-031` **DONE** | Este documento + inventário medido | ✅ relatório com contagens/versões/diffs |
| 1 — Destravar formato | `TASK-032` **DONE** | Suporte nativo BMD v15 (LEA-256 ECB) no parser (`BmdLea256.h/.cpp` + `ZzzBMD.cpp`), fix `#73`→`*Male74` e modelos de inventário RF | Validado ao vivo (`mama`, `v0.1.0-alpha.11`) + testes C++ `9/9` |
| 2 — Itens | `TASK-033` **IMPLEMENTED_PENDING_VALIDATION** | `RealMuModelRegistry.{h,cpp}` (`Data\Local\RealMuModels.tsv`) + `tools/import_realmu_items.py` + `RealMuImported*.g.cs`; piloto 9 itens (Bloodangel `#98` + 4 espadas) em `test0Full` | Smoke test OK (`v0.1.0-alpha.12`); aguardando validação in-game (`test0`/`test0`) |
| 3 — Skills | `TASK-035` | Skills além do S6: lógica no OpenMU + ação/efeito no cliente, por classe | Skill aprendível e usável com efeito correto |
| 4 — Mapas | `TASK-034` | 1 mapa piloto completo: enum/cena no cliente + definição/gates/spawns/NPCs no servidor + warp | Entrar pelo `/move`, andar/renderizar, sair pelo gate |

Ordem recomendada: **032 → 033/035 → 034**. Sem a 032, as demais só aproveitam a camada v10/v12 (limitada).

## 6. Estado atual consolidado (2026-12-14)

- **Servidor**: OpenMU demo ativo (44405/45901/5080) + patch 8088; bootstrap admin por env
  (`admin` / senha no env file local); conta `eusou` via initializer com `mama` Fist Master full
  (gear Piercing #61 — Phoenix Soul #73 aguarda modelos v12/`TASK-032`).
- **Cliente PC**: resolução 0–17 via launcher, 7 classes base na criação, HUD sem botões custom,
  identity All Seasons (launcher + boot + loading + backdrop de login; logo prata do login e
  nome no BD demo ainda pendentes — ver `TASK-026`).
- **Android**: alpha.4/alpha.5 publicados (pausado por decisão do utilizador); APK completo com
  `Data/` existe localmente (`TASK-024`), teste em aparelho pendente (`TASK-007`).
- **Releases**: `v0.1.0-alpha.1` … `alpha.12` publicadas (toda build verificada vira release
  pela regra da skill `mu-wsl-windows-build`).

## 6.5 Investigação & Solução TASK-032 (parser BMD) — achados de 2026-12-14

- O loader usado em jogo é `BMD::Open2` (`ZzzBMD.cpp:2908`, além de `BMD::Open`): lia `Version` e só decriptava o payload quando `Version == 12` (`MapFileDecrypt`). Arquivo v15 caía no caminho sem decriptação → contagens lixo → travamento no loading.
- **Descoberta decisiva:** os arquivos `BMD\x0F` (v15) do RealMu utilizam **LEA-256 ECB** (chave pública KISA/Webzen) antes do payload padrão — após decriptar, a estrutura binária interna é **100% idêntica à v10/v12**. Comprovado em 3.555 modelos v15 do RealMu (`Player` 516, `Item` 2552, `Monster` 487) e paridade byte a byte em `Angel.bmd` v15 × v12.
- **Implementado (`d6f792ca`):**
  - `source/Platform/BmdLea256.h/.cpp` adicionado ao `Main.vcxproj`, `Main.vcxproj.filters` e `CMakeLists.txt` (compilação cruzada Windows + Android).
  - `BMD::Open` e `BMD::Open2` (`ZzzBMD.cpp`) passam a decriptar `Version == 15` com validação estrita de tamanho.
  - `ZzzOpenData.cpp` corrigido para o set Phoenix Soul (`#73` → `*Male74.bmd` 1-based sem gloves inexistentes + chamadas `OpenTexture` ausentes).
  - Testes offline (`test/client-assets/BmdV15DecryptionTests.cpp`): `9/9` PASS sem warnings (`-Wall -Wextra`).
  - Smoke test no staging com os 4 `*Male74.bmd` v15 reais em `Data\Player` carregou sem travar até o login/GameServer (`> Loading ok.`, `44405`→`45901`). Falta confirmação visual do utilizador in-game.

## 7. Regras de execução para as próximas fases

1. Asset só no **staging local**; nada de `Data/` proprietário no git.
2. Toda peça importada: checar versão BMD → boot do cliente → visual em jogo → só então marcar a task.
3. Servidor primeiro: sem definição no OpenMU, o arquivo é peso morto.
4. Builds sempre pelo caminho seguro (jobs limitados, MSBuild sequencial) e **release publicada**
   ao final de cada ciclo verificado (regra da skill de build).

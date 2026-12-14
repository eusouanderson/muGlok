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

### 2.1 Modelos BMD: RealMu é v15, nosso parser só lê v10/v12

Versão BMD = byte 3 do header (`BMD\x0F` = v15, `BMD\x0C` = v12):

| Pasta | RealMu v15 | v14 | v10 | v12 | Staging |
| --- | --- | --- | --- | --- | --- |
| Item | 2552 | 53 | 306 | 27 | só v10/v12 |
| Player | 516 | 0 | 116 | 0 | só v10/v12 |
| Monster | 487 | 0 | 71 | 6 | só v10/v12 |

Evidência empírica: modelos `*Male173.bmd` (v15) copiados para o staging **travam o loading**
(CPU girando após `First Load Files OK`); removidos, o cliente carrega até o login.
Conclusão: importar o grosso do RealMu exige antes **suporte a BMD v15 no parser**
(`ZzzBMD.cpp`) **ou um conversor v15→v12** — é a `TASK-032`, pré-requisito de quase tudo.

### 2.2 Texturas JPG/TGA: `.OZJ`/`.OZT` obrigatórios

O loader legado (`CGlobalBitmap::OpenJpeg/OpenTga`) **só abre a extensão trocada**
(`.jpg→.OZJ`, `.tga→.OZT`): JPG puro nem é tentado (renderiza branco/fallback).
Formato `.OZJ` = header de 24 bytes (cópia dos primeiros 24 bytes do JPEG) + JPEG.
Toda textura importada precisa ser convertida para `.OZJ`/`.OZT` (feito nas artes All Seasons).

### 2.3 `item.bmd` com criptografia distinta

- Nosso `Item_eng.bmd`: XOR `FC CF AB` por registro de 84B, 8192 entradas (decodificado e conferido).
- O `Data\Local\item.bmd` do RealMu usa outra criptografia/estrutura — decodificar com a nossa chave gera lixo.
- Portanto item novo = **definir no servidor** (OpenMU) **e** criar a entrada compatível no nosso
  `Item.bmd`; não dá para copiar o arquivo deles por cima sem quebrar os índices existentes.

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
| 1 — Destravar formato | `TASK-032` | Suporte BMD v15 no parser **ou** conversor v15→v12; amostras: `HelmMale173`, armas RF | Modelo v15 renderiza em jogo sem travar; regressão zero nos v12 |
| 2 — Itens | `TASK-033` | Itens além do S6: definição no servidor + entrada no nosso `Item.bmd` + modelo (v12 ou via 032), por relevância | Item dropável/equipável/usável ponta a ponta |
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
- **Releases**: `v0.1.0-alpha.1` … `alpha.8` publicadas (toda build verificada vira release
  pela regra da skill `mu-wsl-windows-build`).

## 6.5 Investigação TASK-032 (parser BMD) — achados de 2026-12-14

- O loader usado em jogo é `BMD::Open2` (`ZzzBMD.cpp:2908`): ele lê `Version` e **só decripta o payload se `Version==12`**
  (payload = `int32 encSize` + bytes cifrados com `MapFileDecrypt`, chave rolante em `ZzzLodTerrain.h:150`).
  Arquivo v15 cai no caminho sem decriptação → contadores de mesh/vertex/triângulo viram lixo →
  alocações/cópias gigantes e loop de `FindNearTriangle` = travamento observado no loading.
- Tentativa de decriptar o payload v15 com o mesmo algoritmo **não** produz header válido
  (nome/contagens lixo), ou seja: o v15 usa **criptografia e/ou layout diferentes** (provavelmente
  compressão + chaves novas da geração IGC) — não é só trocar a condição `Version==12` para aceitar 15.
- Nem o layout v12 foi trivialmente reproduzível em Python (`Vertex_t`/`Triangle_t2` com tamanhos
  compilados 16/60 não alinham os nomes de textura nos offsets esperados), então um conversor
  v15→v12 exige primeiro mapear o formato v15 com amostras pareadas v12/v15 do mesmo modelo
  (ideal: mesmo item nas duas versões) — trabalho de reverse engineering dedicado, não um patch rápido.
- Próximo passo sugerido da TASK-032: (1) conseguir amostras do **mesmo modelo** em v12 e v15;
  (2) decodificar o header v15 (localizar onde nome/contagens ficam legíveis sob alguma chave);
  (3) só então decidir parser vs. conversor. Até lá, modelos v15 **não** devem voltar ao staging.

## 7. Regras de execução para as próximas fases

1. Asset só no **staging local**; nada de `Data/` proprietário no git.
2. Toda peça importada: checar versão BMD → boot do cliente → visual em jogo → só então marcar a task.
3. Servidor primeiro: sem definição no OpenMU, o arquivo é peso morto.
4. Builds sempre pelo caminho seguro (jobs limitados, MSBuild sequencial) e **release publicada**
   ao final de cada ciclo verificado (regra da skill de build).

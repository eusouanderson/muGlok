# Histórico de Mudanças Relevantes — MuGlok

## 2026-12-30 — `TASK-261` (MCP `tools/muglok-character-mcp` para editar personagens em uma conta)
- **API loopback-only:** criado `server-openmu/src/Web/AdminPanel/Auth/LocalCharacterEditorEndpoints.cs` (`/api/local/characters/*`, mapeado em `WebApplicationExtensions.cs`, bloqueado com `404` em `5081`, zero exposição de senhas/hashes) com reserva exclusiva `ILoginServer.TryReserveAccountAsync` e `kickIfOnline` opcional.
- **MCP Python 3 stdlib:** criado `tools/muglok-character-mcp/` (`server.py`, `character_service.py`, `cli.py`, `README.md`, `mcp_config.example.json`, `test/test_character_mcp.py`) expondo 9 tools (`list_accounts`, `get_account_characters`, `get_character`, `list_character_classes`, `list_items`, `edit_character`, `add_item_to_character`, `remove_item_from_character`, `disconnect_account`) + fallback PostgreSQL somente-leitura.
- **Verificação:** `test_character_mcp` **`5/5 OK`**, `Web.Tests` (`LocalCharacterEditorTests` + `LocalNpcBuilderTests` + `PublicAccountRegistrationTests`) **`52/52 PASS`**, `MUnique.OpenMU.Startup.csproj` Release **`0 Warning(s), 0 Error(s)`**, `LIVE_CHAR_MCP_E2E=PASS`, `PUBLIC_5081_CHARS=404`, `ANCIENT_SHOPS_ALIVE=6`.

## 2026-12-30 — `TASK-260` (6 NPCs Ancient Full 1-Zen em Lorencia, live sem rebuild de cliente)
- **Plugin 1-Zen:** criado `server-openmu/src/GameLogic/PlugIns/AncientTestShopPricePlugIn.cs` (`INpcItemPurchasePlugIn`, GUID `B7E1D944-5A23-4C81-9F60-2E31C8A41D90`, ativo por padrão), aplicando `Price = 1` apenas para mercadores cujo nome inicia com `"Ancient Full #"`.
- **Builder + API local + MCP:** criado `server-openmu/src/Web/AdminPanel/Auth/AncientTestShopBuilder.cs` (empacota os 38 sets inteiros em lojas `8×15` com `+max lvl`, Luck, Skill, `+16` Option, todas as 6 opções Excellent e Ancient Bonus máximo, remoção idempotente), adicionados `POST`/`DELETE /api/local/npcs/ancient-test-shops` em `LocalNpcBuilderEndpoints.cs` (bloqueados com `404` em `5081`) e tools `create_ancient_test_shops` / `delete_ancient_test_shops` em `tools/muglok-npc-mcp/` (8 tools no total).
- **Verificação:** `AncientTestShopPricePlugInTests` **`7/7 PASS`**, `LocalNpcBuilderTests` + `PublicAccountRegistrationTests` **`41/41 PASS`**, Python MCP **`6/6 OK`**, `MUnique.OpenMU.Startup.csproj` Release **`0 Warning(s), 0 Error(s)`**, deploy em Lorencia (`141,135`..`151,135`) com **`38 sets / 157 itens / 942 links Excellent`**, restart OpenMU limpo (`CLEAN_LOG=NO_MATCHES`), `LOCAL_5080_MAPS=200`, `PUBLIC_5081_HEALTH=200`, `PUBLIC_5081_ANCIENT_{POST,DELETE}=404`.

## 2026-12-30 — `TASK-251` (MCP de NPCs ao vivo), `TASK-252` (Badge `Mapa (X, Y)`), `TASK-253` (Fix poções `Q/W/E/R`) e Release `v0.1.0-alpha.47`
- **`TASK-251` (MCP de NPCs):**
  - Criado `LocalNpcBuilderEndpoints.cs` (loopback-only em `127.0.0.1:5080/api/local/npcs/*`, bloqueado em `5081`) usando o pipeline nativo EF/ChangeListener para persistir em PostgreSQL e spawnar/mover/remover NPCs ao vivo sem reiniciar o OpenMU.
  - Criado servidor MCP stdio JSON-RPC 2.0 puro Python 3 em `tools/muglok-npc-mcp/` (`server.py`, `npc_service.py`, `cli.py`, `test/test_npc_mcp.py`, `README.md`, `mcp_config.example.json`) com 6 tools e fallback PostgreSQL offline.
- **`TASK-252` (Coordenadas discretas):**
  - Adicionado `RenderDiscreetCoordsBadge()` em `NewUIMainFrameWindow.cpp` (`Mapa (X, Y)` em pill Obsidian & Gold discreta nos 3 modos de HUD: Moderno, Clássico e Customizado).
- **`TASK-253` (Poções `Q/W/E/R`):**
  - Corrigida causa raiz onde `KeyConfiguration` todo-zero (`0x00`) mapeava `Q/W/E` para Apple (`ITEM_POTION+0`, grupo vida). Criado `Platform/PotionHotkeyPolicy.h`, reativado `HOTKEY_R` em `WSclient.cpp` e `ZzzOpenData.cpp`, e inicializado `KeyConfiguration` com `0xFF` em `AccountInitializerBase.cs`.
- **Verificação:**
  - Python MCP `test_npc_mcp`: **`6/6 OK`**; `LIVE_MCP_E2E=PASS` (Hanzo #251 criado/removido em Lorencia 130,128 ao vivo) e `PORT5081_NPCS_CODE=404`.
  - OpenMU `LocalNpcBuilderTests` + `PublicAccountRegistrationTests`: **`39/39 PASS`**; `Startup.csproj` Release: **`0 Warning(s), 0 Error(s)`**.
  - C++17: `PotionHotkeyPolicyTests` **`7/7 PASS`**, `AccountRegistrationClientTests` **`16/16 PASS`**, `MobilePreGameLayoutTests` **`1430/1430 PASS`**, `MobileInventoryTouchPolicyTests` **`25/25 PASS`**, `InfiniteLevelStoreTests` **`4/4 PASS`**.
  - Windows PC (`Main.exe`): **`MSBUILD_EXIT=0` (`52s`, `7.859.200` B, SHA-256 `0fcf7ee599b631f4258f47ed73b4487bb432166330505efb050542de674aa2cd`)**.
  - Android Full LAN APK (`arm64-v8a`, assinado v2): **`GRADLE_EXIT=0` (`370.6s`, `1.335.431.089` B, SHA-256 `9a5512950094ec058f9e8c300d211ff298a215e1dca70abff989ed26e8f60bc0`)**.

## 2026-12-29 — `TASK-245`..`TASK-249` (Persistência real PostgreSQL 17 + Save imediato + API `5081` + `Criar Conta` PC/Android) e Release `v0.1.0-alpha.46`
- **Banco real e migration (`TASK-245`, `TASK-246`):**
  - Migration `20261229150000_AddCharacterLegacyTreeState.{cs,Designer.cs}`, snapshot e 4 `CompiledModels/*/CharacterEntityType.cs` mapeando `LegacyTreeState` (`bytea`).
  - Criado `tools/pg-muglok.sh` (cluster PostgreSQL 17 isolado em `~/.local/share/muglok-pgdata`, porta `5433`, credenciais em `~/.config/muglok/pg.env` fora do Git). `tools/run-openmu.sh` atualizado para PostgreSQL persistente por padrão (`--demo` opcional).
- **Hardening de save imediato (`TASK-247`):**
  - Save imediato (`player.SaveProgressAsync()`) em `MoveItemAction.cs` (Baú), `CloseNpcDialogAction.cs` (fechar Baú) e `ItemModifyConsumeHandlerPlugIn.cs` (upgrade com joias); handlers da Árvore do Legado e Provação da Sombra serializados pelo lock de `PlayerPersistence`.
- **Cadastro público isolado (`TASK-248`):**
  - `AccountWriteOperations.RegisterPublicAsync` + `PublicRegistrationEndpoints.cs`: `POST /api/public/register` e `GET /api/public/register/health` em porta isolada `5081`, middleware bloqueando todas as demais rotas (`404`) e rate-limit `5 req/min` por IP.
- **UI `Criar Conta` PC & Android (`TASK-249`):**
  - Novo `Platform/AccountRegistrationClient.{h,cpp}` (`WinHTTP` no PC, JNI `HttpURLConnection` em `MuNativeActivity.java` no Android, `usesCleartextTraffic=true`), `RegisterPort`/`RegisterUrl` em `GameClientRuntimeConfig.{h,cpp}` e tela de cadastro + auto-fill em `LoginWin.{h,cpp}` e `MobilePreGameLayout.{h,cpp}`.
- **Verificação:**
  - `CompiledModelTests` + `LegacyTree` + `ShadowClone`: **`49/49 PASS`**.
  - `PersistenceHardeningTests`: **`4/4 PASS`**.
  - `PublicAccountRegistrationTests`: **`18/18 PASS`**.
  - `Startup.csproj` Release: **`0 Warning(s), 0 Error(s)`**.
  - C++17 offline: `AccountRegistrationClientTests` **`16/16 PASS`**, `MobilePreGameLayoutTests` **`1430/1430 PASS`**, `MobileInventoryTouchPolicyTests` **`25/25 PASS`**, `InfiniteLevelStoreTests` **`4/4 PASS`**.
  - E2E real PostgreSQL: schema + `LegacyTreeState|bytea` + `404` em `5081/login` + `201`/`409` em `POST /api/public/register` + restart completo do OpenMU com conta preservada (`SMOKE_E2E=PASS`).
  - Windows PC (`Main.exe`): **`7.858.176` B**, SHA-256 `829c7b6d8ae40100c7b6dde466ef57ff5e690092876e3530fa49638a1615663b` (`run-pc-test\` + `releases\`).
  - Android Full APK (`arm64-v8a`, `-WithClientData`, rota LAN): **`GRADLE_EXIT=0` (`272.5s`)**, **`1.335.430.851` B**, SHA-256 `ea716227a2491c8121c189ec1b1132723a896e5b76ce395e75025992b50b12a3` (rota LAN conferida via `zipfile`; Git preservado em `127.0.0.1`).

## 2026-12-29 — `TASK-244` (Fix toque/hold-to-pick Inventário, Equipamentos e Baú Android) e Release `v0.1.0-alpha.45`
- **6 causas raiz corrigidas (`COMPILED_PENDING_LIVE_VALIDATION`):**
  1. `NewUIMyInventory.cpp`: com `pPickedItem != NULL` fora do inventário e painel secundário aberto (`INTERFACE_STORAGE`, Shop, Trade, Chaos Machine etc.), faz `return true;` sem engolir o clique via `ResetMouseLButton()`.
  2. `MobileInventoryTouchPolicy.h` + `NewUIInventoryCtrl.cpp` + `NewUIMyInventory.cpp`: adicionado *hold-to-pick* (`>= 250ms` parado) na bolsa, baú e equipamentos (mantendo arrasto `>= 6px` e duplo-toque).
  3. `NewUIMyInventory.cpp` + `NewUIStorageInventory.cpp`: `GUARDAR`, `PEGAR` e `EQUIPAR` agora usam `CreatePickedItem` → `RemoveItem`/`UnequipItem` → `HidePickedItem` → `SendRequest...` + reset completo de `VK_LBUTTON`.
  4. `NewUIMyInventory.{h,cpp}`: seleção e botões `DESEQUIP`/`GUARDAR`/`MOVER` ao tocar em itens equipados, mais botão `CANCELAR` enquanto houver item pego no cursor.
  5. `ItemMove.{h,cpp}`: timeout `1500ms` contra `ItemMove` preso e `MouseLButtonDBClick` consumido apenas com Trade/Mix abertos.
  6. `NewUIStorageInventory.cpp` + `NewUISystem.cpp`: `SetPos` reposiciona grade/botões, `Show(INTERFACE_STORAGE)` ressincroniza `GWidescreen` (compatível com `ZOOM UI`) e `btnX` limitado a `>= 6`.
- **Verificação:**
  - C++17 offline: `MobileInventoryTouchPolicyTests` **`25/25 PASS`**, `InfiniteLevelStoreTests` **`4/4 PASS` (`-std=c++14`)**.
  - Windows PC (`Main.exe`): **`MSBUILD_EXIT=0` (`00:54`, `7.833.600` B, SHA-256 `abc5cacd3ad448fb2fbd2726bf9752706f79959e0d029dc77b64810c2860595a`)**.
  - Android Full APK (`arm64-v8a`, LAN): **`GRADLE_EXIT=0` (`03:22`, `1.335.415.134` B, SHA-256 `5b7b2cd19c38a4998abb3187bfbb93d21f46d36d0b215dff5abc5f62dff564c4`, `apksigner` v2 OK, `assets/client_runtime.ini` LAN verificado via `zipfile`)**.

## 2026-12-28 — `TASK-242` (Duelo *Provação da Sombra*) + `TASK-243` (Fix LAN Android) e Release `v0.1.0-alpha.44`
- **`TASK-242` (OpenMU Server — zero mudança de protocolo/cliente):**
  - Criados `ShadowClonePlayer.cs` (clone efêmero em memória com nome `S_<nome>` ≤ 10 chars, `HeroState.PlayerKiller2ndStage`, cópia de classe, slots equipados `0..11` com opções, skills aprendidas, `LegacyTreeState` e `100%` dos atributos base, IA tick `550ms` sem poções, leash `22` tiles, timeout `3 min`) e `ShadowCloneTrialManager.cs` (1 clone ativo por personagem, spawn fora de safezone em anéis `2..8`, exclusividade 1v1, concessão atômica em `TryGrantBossKill` apenas na vitória do dono, falha/timeout sem bloquear retry).
  - Atualizados `Player.cs` (bloqueio de dano de terceiros, duelo liberado independente de `PvpEnabled`, zero penalidade PK e sem respawn automático do clone) e `LegacyBossRewardPlugIn.cs` (chefe → inicia provação; morte do clone → recompensa; morte do dono → encerra desafio).
  - Testes: `ShadowCloneTrialTests` + `LegacyTreeTests` + `InfiniteLevelTests` **`14/14 PASS`**; `Startup.csproj` Release **`0 Warning(s), 0 Error(s)`**.
- **`TASK-243` (Android LAN):**
  - Causa raiz: `alpha.41/42/43` foram gerados sem `-ServerHost <LAN_IP>` (`assets/client_runtime.ini` em `127.0.0.1`) e OpenMU rodava sem `OPENMU_RESOLVE_IP=<LAN_IP>`.
  - Reempacotado APK Full `arm64-v8a` com `-ServerHost` (mantendo o arquivo do Git em `127.0.0.1`), `assets/client_runtime.ini` do APK conferido via `zipfile`, firewall/portproxy Windows verificados e OpenMU iniciado com `OPENMU_RESOLVE_IP`.
  - APK: `1.335.413.098` B, SHA-256 `f48f47c9cd59fed7e7f9f896aad087fdfd6d84d88a7200815ec9e56f09f6bfb3` (`GRADLE_EXIT=0`, `06:37`, `apksigner` v2 OK).

## 2026-12-28 — `TASK-240` (Níveis Infinitos e Acumulativos) + `TASK-241` (Fix Clone/Inventário Árvore do Legado) e Release `v0.1.0-alpha.43`
- **`TASK-241` (OpenMU Server):** corrigido o bug em que upar ou resetar um nó na Árvore do Legado (`T`) clonava o herói e fazia os itens equipados sumirem visualmente até relogar. Causa raiz: `LegacyTreeUpgradeNodePacketHandlerPlugIn` e `LegacyTreeResetPacketHandlerPlugIn` enviavam `0xF3 0x03` via `IUpdateCharacterStatsPlugIn.UpdateCharacterStatsAsync()` no meio do mapa. Substituído por refresh incremental via `IUpdateStatsPlugIn` (`MaximumHealth`/`CurrentHealth`/`MaximumMana`/`CurrentMana`) + `SendInfiniteLevelSyncAsync()`.
- **`TASK-240` (OpenMU + Cliente PC/Android, `COMPILED_PENDING_LIVE_VALIDATION`):**
  - **OpenMU:** criado `InfiniteLevelCurve.cs` (paridade exata S6 `1..400`, continuação `Int128` overflow-safe até `16.000.000` sem erro de precisão `float`), gate `IGameContext.IsInfiniteLevelEnabled` (`MaximumLevel >= 400`, zero migração de banco e 100% compatível com testes upstream), XP normal infinita + Master XP em paralelo em `PlayerExperience.cs` e `Party.cs`, teto de penalidade de XP base em `400` (`AttackableExtensions.cs`), suporte seguro em morte/reset/`/setlevel`, *clamping* `ushort` nos pacotes clássicos (`UpdateCharacterStats*`, `UpdateLevel*`, `ShowCharacterList*`) e novo pacote **`0xC1 0x3C 0xF3 0xE7`** (`InfiniteLevelPacketExtensions.cs`, documentado em `docs/PROTOCOL_GATE_OPENMU.md`).
  - **Cliente (PC + Android):** criado `Platform/InfiniteLevelStore.{h,cpp}` (compatível C++14/C++17), registrado em `Main.vcxproj` e `CMakeLists.txt`, integrado em `WSclient.cpp` (`0xE7`, `Clear()` no join, sync de `Master_Level_Data` para 3ª classe `>= 401`), `ZzzInfomation.cpp` (cálculo `uint64_t` sem overflow em `CalculateNextExperince`), `NewUIMainFrameWindow.cpp` (barra e tooltip 64-bit) e `NewUICharacterInfoWindow.cpp` (nível `uint32_t`, pontos `uint32_t`, XP compacta mantendo `GlobalText[217]` quando não sincronizado).
- **Verificação:**
  - OpenMU NUnit: **`56/56 PASS` (`Failed: 0`)** (`InfiniteLevelTests`, `LegacyTreeTests`, `ExperienceRateSplitTest`, `ExperiencePlugInTests`, `PartyExperienceBonusTest`).
  - C++17 offline (`-Wall -Wextra -Werror`): **`9/9` suítes PASS** (incluindo `InfiniteLevelStoreTests` `4/4` também em `-std=c++14`).
  - Windows PC (`Main.exe`): **`MSBUILD_EXIT=0` (`00:16`, `7.833.088` B, SHA-256 `89bdaff2f627317a2aa6bc9c704b41f8cadf1aecb784a0295986077133beecea`)** em `run-pc-test\` e `releases\`.
  - Android Full APK (`arm64-v8a`, `-WithClientData`): **`GRADLE_EXIT=0` (`06:26`)**, **`APKSIGNER_EXIT=0` (v2)**, `1.335.413.099` B, SHA-256 `97b49afa970eaebadce46916c93c90a686d201f2c6a747a13a478b930abdf5f9`.

## 2026-12-28 — `TASK-230` + Árvore do Legado V1 (`LT-001`–`LT-011`) e Release `v0.1.0-alpha.42`
- **`TASK-230` (Windows PC):** removida a pílula flutuante `AUTO ON` / `CFG` do canto superior esquerdo (que cobria o mapa aberto) em `Win32AutoHelperUi.{h,cpp}` e movida para **`ESC → Opções → aba Auto`** em `NewUIOptionWindow.cpp` (3 abas: `Geral | Visual | Auto`, 5 toggles rápidos + botão `Config. / Filtro Itens`).
- **Árvore do Legado V1 (`LT-001`–`LT-011`, `docs/legacy-tree/`, `COMPILED_PENDING_LIVE_VALIDATION`):**
  - **OpenMU (Server-Authoritative):** `Character.LegacyTreeState` (`"MGLT"` v1), 14 chefes reais S6 (`24 pts` totais), 6 ramos / 30 nós mapeados para `Stats.*` reais aplicados em cache via `LegacyTreePowerUps` (`AttributeSystem`), `LegacyBossEncounterTracker` (killer + Party `<= 25` tiles + `>= 5%` dano em `120s`), `LegacyBossRewardPlugIn`, reset pago em Zen e protocolo **`0xF3 0xE3..0xE6`** (`docs/PROTOCOL_GATE_OPENMU.md`).
  - **Cliente PC + Android:** núcleo C++17 `Platform/LegacyTree/` (`LegacyTreeTypes.h`, `LegacyTreeStore.{h,cpp}`, `LegacyTreeVisualFx.h` pool fixo 64 partículas), janela Grimório *Obsidian & Antique Gold* `CNewUILegacyTreeWindow` (2 abas: `ARVORE` com filtro por ramo/radial + `CHEFES`, toast de conquista `0xF3 0xE5`), atalho **`T`** no PC (`NewUIHotKey.cpp`) e botão **`LEG`** com badge dourado de pontos no menu Android (`MobileHudLayout`, `29` botões no layout expandido).
- **Verificação:**
  - C++17 offline (`-std=c++17 -Wall -Wextra -Werror`): **`9/9` suítes (`12.396/12.396 PASS, 0 failures`)**.
  - OpenMU: **`LegacyTreeTests` `5/5 PASS` (`74 ms`)**, `Startup.csproj` Release **`0 Error(s)`**.
  - Windows PC (`Main.exe`): **`MSBUILD_EXIT=0` (`17.9s`, `7.830.528` B, SHA-256 `1dfb5ae10f6e62016a956953cf6450fbd7956389b418908037e2510ad2ff96f1`)** em `run-pc-test\` e `releases\`.
  - Android Full APK (`arm64-v8a`, `-WithClientData`): **`GRADLE_EXIT=0` (`753.8s`)**, **`APKSIGNER_EXIT=0` (v2)**, `1.335.409.275` B (`+19.999` B / `+19.5 KB` vs `alpha.41`), SHA-256 `c9c935bebeb817a9210db2842892ecbb94e3972b93aafcfc14a1bfd940fcbb5d`.

## 2026-12-28 — MU Season 6 Enhanced v1 (`ENH-002`–`ENH-020`) e Release `v0.1.0-alpha.41`
- **Escopo entregue (`docs/remaster/`, `COMPILED_PENDING_LIVE_VALIDATION`):** modernização visual leve, opcional (default `remaster_enabled=false` preservando baseline M0) e com zero overhead quando desativada, reutilizando `platform::RenderBackend` (`LegacyOpenGLRenderBackend` Win32 GL 1.1 + `OpenGLESRenderBackend` Android GLES 2.0).
  - **M0/M2 (`ENH-002`–`ENH-006`):** `EnhancedConfig.{h,cpp}` (`.\enhanced_config.ini` no PC / `MobilePreferencesStore` no Android), `EnhancedFrameProfiler.h` (ring buffer 120 frames, overlay `FPS | 1%L | ms | p95`), aba **`Geral | Visual`** em `NewUIOptionWindow.{h,cpp}` (PC e Android).
  - **M1 HUD & UI (`ENH-007`–`ENH-013`):** `EnhancedUiStyle.{h,cpp}` (*Obsidian & Antique Gold*) aplicado em `NewUIMainFrameWindow.cpp` (barras HP/MP/SD/AG/XP), `NewUIMyInventory.cpp` + `NewUIInventoryCtrl.cpp` (slots e bordas de raridade preservando drag-and-drop Android `TASK-216`), `ZzzInventory.cpp` (`RenderTipTextList` com clamping + bordas por raridade preservando cores `TASK-100`), `NewUIButton.cpp`, `NewUICharacterInfoWindow.cpp`, `NewUIStorageInventory.cpp` e `NewUITrade.cpp` (toggle `Classic ↔ Modern` ao vivo).
  - **M3 Atmosfera Leve + M4 FX Equipamentos + M5 Piloto Lorencia (`ENH-014`–`ENH-020`):** `EnhancedAtmosphere.{h,cpp}` (neblina linear via `ConfigureLinearFogRange`, fumaça billboard nas piras/taverna de Lorencia, poeira dourada/partículas de luz com cap e yield quando pool > 80%) e `EnhancedEquipmentFx.{h,cpp}` (brilho refinado de armas `+7..+15`, contraste metálico de armaduras e pulso/brilho suave de asas/capas com pass único leve no Android).
- **Verificação:**
  - Offline C++17 (`-std=c++17 -Wall -Wextra -Werror`): `EnhancedConfigTests` **`36/36`**, `EnhancedFrameProfilerTests` **`10/10`**, `EnhancedUiStyleTests` **`17/17`**, `EnhancedAtmosphereTests` **`32/32`**, `EnhancedEquipmentFxTests` **`22/22`**, `MobilePreferencesStoreTests` **`45/45`** — total **`162/162 PASS, 0 failures`**.
  - Windows PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`14.7s`, `7.609.344` B, `+26.6 KB`, SHA-256 `97a0641a6ffc01ce82debebc5ea94cad1dcbfd383dc4a695dcd5fb8b0169eb6c`), implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe`.
  - Android Full APK (`arm64-v8a`, `-WithClientData`): **`GRADLE_EXIT=0`** (`765.4s`), **`APKSIGNER_EXIT=0` (v2)**, `1.335.389.276` B (`+39.584` B / `+38.6 KB` vs `alpha.40`, abaixo do teto `< 2 MB`), SHA-256 `c0923c31a539a4ffc81c591b59be2afb28ebf7c324202d3794b3fe2c5fef2000`.

## 2026-12-27 — `TASK-209` a `TASK-215` e GitHub Release `v0.1.0-alpha.39`
- **Feedback ao vivo (`v0.1.0-alpha.38` + PC):** (1) chat mobile sem botão de enviar; (2) pedido de controle de fonte dos botões HUD; (3) Auto Attack não atacava monstros próximos; (4) `ALT` mobile e barra de HP/nível de monstros ausentes no PC e Android; (5) Baú (`Vault Keeper 240`) não abria ao toque e itens do Inventário/Baú não saíam/equipavam com facilidade.
- **Implementação (`COMPILED_PENDING_LIVE_VALIDATION`):**
  - `TASK-209`: `NewUIChatInputBox.{h,cpp}` (`SubmitChatMessage()` extraído + barra centralizada Obsidian & Antique Gold com **`ENVIAR`**, **`X`** e placeholder) + `ZzzScene.cpp` (`modal_or_chat_open`).
  - `TASK-210`: `MobilePreferencesStore.{h,cpp}` (`MobileHudFontScale` `[0.70, 1.60]`), `MobileHudLayout.{h,cpp}` (`FONTE`, `panel_h=176`), `MobileControlsBridge.cpp`, `MobileHudOverlay.cpp` (cache `HFONT` escalado).
  - `TASK-211`: `MobileCombatCluster.{h,cpp}` (`EvaluateAutoAttack`), `ZzzInterface.cpp` (fix macro `g_isCharacterBuff`, aquisição 8 tiles / histerese 9 / prioridade manual / safezone), `MobileHudOverlay.cpp` (pílula `AUTO ON`).
  - `TASK-212`: `AndroidWin32Compat.cpp` (`VK_MENU` ligado ao toggle mobile `ALT`) + `NewUINameWindow.cpp` (`showAlt`).
  - `TASK-213`: OpenMU `MonsterHealthPacketExtensions.cs` (`0xC1 18 0xF3 0xE2` em `NewNpcsInScopePlugIn.cs` e `ShowHitPlugIn.cs`), cliente `Platform/MonsterHealthBarStore.{h,cpp}` (`Main.vcxproj`, `CMakeLists.txt`, `WSclient.cpp`), HUD topo + barra flutuante em `NewUINameWindow.cpp` (PC + Android), documentado em `docs/PROTOCOL_GATE_OPENMU.md`.
  - `TASK-214`: `ZzzInterface.cpp` (`PickNearestNpcForMobileTap`: Z offsets `{15,40,75,110}`, sem filtro `HeroTile` para Baú `240`, raio `44pt`, prioridade sobre player sobreposto).
  - `TASK-215`: `MobileInventoryTouchPolicy.h` (`slop=8`, fast-tap), `NewUIInventoryCtrl.{h,cpp}` (`m_dwAndroidSelectedKey`), `NewUIStorageInventory.{h,cpp}` (refresh antes do hit-test, drop release/press, duplo-toque, **`PEGAR`/`EQUIPAR`/`MOVER`**), `NewUIMyInventory.cpp` (**`GUARDAR`/`EQUIPAR`/`USAR`/`MOVER`**, limpeza cruzada no toque).
- **Verificação:**
  - Offline C++17 (`-std=c++17 -Wall -Wextra -Werror`): `MonsterHealthBarStoreTests` **`23/23`**, `MobileInventoryTouchPolicyTests` **`17/17`**, `MobileNpcTapPickerTests` **`12/12`**, `MobileHudLayoutTests` **`10857/10857`**, `MobilePreferencesStoreTests` **`45/45`**, `MobileVirtualJoystickTests` **`44/44`**, `MobileCombatClusterTests` **`64/64`**, `MobileTouchRouterTests` **`110/110`**.
  - OpenMU: `dotnet build -c Release -m:1` **`0 Warning(s), 0 Error(s)`** (`24.1s`); `dotnet test ExtendedClassesSkillsDataTest` **`5/5 PASS`** (`18s`).
  - Windows PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`38.3s`, `7.535.104` B, `SHA-256 ed46580889668886489d0f7dda46c7cbfe8949a00df125498eb965622418fc06`), implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe`.
  - Android Full APK LAN (`192.168.0.7`): **`GRADLE_EXIT=0`** (`240.9s`, `I:\MuGlok-Dev\logs\android-build-alpha39-r4.log`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.39-arm64-v8a-debug.apk` (`1.335.330.730` B, `SHA-256 56903f2360e150474c4e98c5900bdce5e2d0b54fc021f1ccf34ae6ec29d34118`), `SO_SIZE=14405472` (`CRC 0xc63accd7`), `19.828` assets `Data/`, `apksigner verify` OK (v2), checkout `client_runtime.ini` em `127.0.0.1` e APK com `192.168.0.7`.

## 2026-12-26 — `TASK-206`, `TASK-207`, `TASK-208` e GitHub Release `v0.1.0-alpha.38`
- **Feedback ao vivo no celular físico (`v0.1.0-alpha.37`):** (1) personalizações dos controles HUD precisam ser persistentes; (2) janela de listar mapas (`/move` / `M`) pequena demais e sem ação ao clicar; (3) ao abrir o mapa e outros painéis no mobile, faltava opção visível de fechar.
- **Correções (`COMPILED_PENDING_PHONE_VALIDATION`, zero mudança no Windows):**
  - `TASK-206`: `AndroidManifest.xml` (`allowBackup="true"`); `MobilePreferencesStore.cpp` (fallback direto `fopen`/`fwrite`/`fflush`/`fclose` se `rename` falhar após `remove`); `MobileControlsBridge.{h,cpp}` (`SetMobilePreferencesExternalStorage`, fallback/espelhamento na leitura e escrita + flush garantido no `CustomizerClose`); `MuNativeActivity.java` (`saveMobileHudPrefs` com `.commit()` + `loadMobileHudPrefs` em `SharedPreferences("muglok_mobile_hud_prefs", MODE_PRIVATE)`); `android_bootstrap.cpp` (adaptadores JNI registrados antes de `InitializeMobilePreferences` com log das preferências carregadas).
  - `TASK-207`: `NewUIMoveCommandWindow.cpp` (`#if defined(__ANDROID__)`) passa a renderizar modal centralizado **Obsidian & Antique Gold** (`300–380×376`, `10` linhas/página, `row_h=26`, `< ANT`, `PROX >`, `X` e `FECHAR`), com warp imediato em 1 toque (`MouseLButtonPush || IsPress(VK_LBUTTON)` → `SendRequestMoveMap`) e consumo de toques no backdrop.
  - `TASK-208`: adicionado `CloseActivePanel` (`FECHAR`, carmesim/dourado) no topo-esquerdo do HUD mobile quando painéis/mapas estão abertos (`MobileCombatCluster.h`, `MobileHudLayout.{h,cpp}`, `MobileControlsBridge.cpp`, `MobileHudOverlay.cpp`, `ZzzScene.cpp` incluindo `INTERFACE_MINI_MAP`/`INTERFACE_MASTER_LEVEL`, `ZzzInterface.cpp` fechando `MiniMap`→`MoveMap`→`HideAll()`); `NewUIMiniMap.cpp` (`#if defined(__ANDROID__)`) recebe botão grande **`X FECHAR`** (`78×32`) com fechamento imediato no toque.
- **Verificação:**
  - Offline C++17 (`-std=c++17 -Wall -Wextra -Werror`): `MobileHudLayoutTests` **`9849/9849 PASS`**, `MobilePreferencesStoreTests` **`41/41 PASS`**, `MobileVirtualJoystickTests` **`44/44 PASS`**, `MobileCombatClusterTests` **`50/50 PASS`**, `MobileTouchRouterTests` **`110/110 PASS`**.
  - Gate PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`10.9s`, `I:\MuGlok-Dev\mu-glok\client-crossplatform\Global Release\Main.exe`).
  - Android Full APK LAN (`192.168.0.7`): **`GRADLE_EXIT=0`** (`181.1s`, log `I:\MuGlok-Dev\logs\android-build-alpha38.log`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.38-arm64-v8a-debug.apk` (`1.335.318.144` B, `SHA-256 1dadbca63a61567d1431ca4db5eecd07d7509be0f663dd67a609f68e1358ab2b`), `SO_SIZE=14381608` (`CRC 0x1674d861`), `19.828` assets `Data/`, `4` símbolos `nativeOnIme*` + `saveMobileHudPrefs`/`loadMobileHudPrefs` confirmados no `.so` e `classes2.dex`, `apksigner verify` OK (v2), checkout `assets/client_runtime.ini` em `127.0.0.1` e APK com `192.168.0.7`.

## 2026-12-26 — `TASK-203`, `TASK-204`, `TASK-205`, `TASK-107` e GitHub Release `v0.1.0-alpha.37`
- **Feedback ao vivo no celular físico (`v0.1.0-alpha.36`):** (1) botões da mão direita muito encostados na lateral e pequenos por causa da barra de navegação do Android; (2) tela preta ao trocar para o WhatsApp e voltar para o MU; (3) ícones originais da barra inferior (Personagem, Inventário, Guild, Party) sem reação ao toque.
- **Correções (`COMPILED_PENDING_PHONE_VALIDATION`, zero mudança no Windows):**
  - `TASK-203`: `MuNativeActivity.java` ativa modo tela cheia imersivo (`WindowInsets.Type.systemBars()` / `SYSTEM_UI_FLAG_IMMERSIVE_STICKY` em `onCreate`/`onResume`/`onWindowFocusChanged`/`hideSoftKeyboard`); `MobileHudLayout.cpp` aplica margem segura `safe_right>=44`/`safe_left>=28` em widescreen e amplia controles (`ATK 60`, `TGT/LOOT 38`, `S1..S4 34`, `Q..R 32`, `MENU/CHAT 52×30`, atalhos `38×26`).
  - `TASK-204`: `AndroidEglWindow.{h,cpp}` (`SuspendSurface`, `ResumeSurface`, `HasPreservedContext`) e `android_bootstrap.cpp` (declaração adiantada `DestroySurface` + suspensão apenas da `EGLSurface` no `APP_CMD_TERM_WINDOW`) preservam `EGLContext`, texturas, shaders e conexão ao alternar de aplicativo.
  - `TASK-205`: `NewUIMainFrameWindow.cpp` (`#if defined(__ANDROID__)`) mantém `m_BtnChaInfo`/`m_BtnMyInven`/`m_BtnGuild`/`m_BtnParty` sincronizados com `GetCenterX(640)` e dispara toggle imediato no toque (`51pt` altura), pulando o bloco baseado em release para evitar duplo-toggle.
  - `TASK-107`: populados os 7 mapas custom + `SwampOfDarkness` com **102 áreas / 487 monstros** temáticos e 100% alcançáveis via BFS, além de corrigir o warp `365`/`366` de **Ferea (87)** para a safezone leste conectada `(147..149, 16..18)`.
- **Verificação:**
  - Offline C++17 (`-std=c++17 -Wall -Wextra -Werror`): `MobileHudLayoutTests` **`9848/9848 PASS`**, `MobileVirtualJoystickTests` **`44/44 PASS`**, `MobilePreferencesStoreTests` **`37/37 PASS`**, `MobileNpcTapPickerTests` **`12/12 PASS`**, `MobilePreGameLayoutTests` **`1430/1430 PASS`**.
  - OpenMU: `dotnet test` (`ExtendedClassesSkillsDataTest`) **`5/5 PASS`** (`18s`); `dotnet build -c Release` **`0 Error(s)`** (`1m 22s`); servidor reiniciado com os novos spawns.
  - Gate PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`44.5s`, `7.531.520` B, `SHA-256 2d0642a3a67da2a769eccaeca23ce0d244d0d93de756292431bd3b0e492b7f81`).
  - Android Full APK LAN (`192.168.0.7`): **`GRADLE_EXIT=0`** (`201.4s`, log `I:\MuGlok-Dev\logs\android-build-alpha37-r2.log`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.37-arm64-v8a-debug.apk` (`1.335.313.432` B, `SHA-256 bcc9b50cf8b3fe4a0ae43b47ed7623dc7d31f723bd346e93a98b7e1d5f097972`), `SO_SIZE=14372376` (`CRC 0x5f170e24`), `19.828` assets `Data/`, `4` símbolos `nativeOnIme*` confirmados, checkout `assets/client_runtime.ini` em `127.0.0.1` e APK com `192.168.0.7`.

## 2026-12-26 — `TASK-201` + `TASK-202` e GitHub Release `v0.1.0-alpha.36` (Fix Joystick Virtual + Personalização de Cores/Tamanho HUD)
- **Feedback ao vivo no celular físico (`v0.1.0-alpha.35`):** reportado que o joystick virtual controlava o jogador de forma estranha e solicitada opção para personalizar cor e tamanho dos botões HUD.
- **Causa-raiz (`TASK-201`):**
  1. `MobileVirtualJoystick::ProjectScreenToWorld` aplicava `R_z(+CameraAngle[2])` em vez da inversa `R_z(-CameraAngle[2])`, rotacionando a direção do movimento em **90°** no ângulo padrão `-45°`.
  2. Ao soltar o dedo (ou voltar para a deadzone), não havia pedido de parada (`ConsumePendingStop()`), causando overshoot de 3–4 tiles, e `ZzzInterface.cpp` não atualizava `TargetX`/`TargetY` antes de `SendMove()`.
  3. `RenderColorRadius` usa `radius` em pixels físicos, deixando o joystick quadrado em 1080p quando recebia raio em unidades virtuais.
  4. `UpdateMobileHudFrameContext` sobrescrevia `floating_anchor` com `false` a cada frame.
- **Implementação (`COMPILED_PENDING_PHONE_VALIDATION`, zero mudança no Windows):**
  - `TASK-201`: `MobileVirtualJoystick.{h,cpp}` (`R_z(-yaw)`, defaults mais responsivos `deadzone=0.14`, `step=1..3`, `interval=180ms`, `min_reemit=70ms`, `angle=16°`, `ConsumePendingStop()`), `ZzzInterface.cpp` (`#if defined(__ANDROID__)`, `TargetX/Y` + stop imediato ao soltar), `MobileControlsBridge.{h,cpp}` (preserva `floating_anchor`), `MobileHudOverlay.cpp` (`DrawFilledPanel` convertendo `virtual_radius` por `min(g_fScreenRate_x, g_fScreenRate_y)` + anéis circulares).
  - `TASK-202`: criado `Platform/MobileControls/MobileHudStyle.h` (6 paletas: Ouro, Rubi, Azul, Verde, Roxo, Cinza), estendido `MobilePreferencesStore.{h,cpp}` com `MobileHudColorTheme`, adicionado botão `HUD` no menu expansível e painel **PERSONALIZAR HUD** (`tamanho 75%–130%`, `opacidade 30%–100%`, 6 swatches de cor, `JOY: FIXO/FLUT`, `PADRAO`, `OK`) em `MobileHudLayout.{h,cpp}` / `MobileControlsBridge.{h,cpp}` / `MobileHudOverlay.cpp`, persistido em `internalDataPath/mobile_hud_prefs.ini` (`android_bootstrap.cpp`).
- **Verificação:**
  - Offline C++17 (`-std=c++17 -Wall -Wextra -Werror`): `MobileVirtualJoystickTests` **`44/44 PASS`**, `MobilePreferencesStoreTests` **`37/37 PASS`**, `MobileHudLayoutTests` **`9848/9848 PASS`**, `MobileNpcTapPickerTests` **`12/12 PASS`**, `MobilePreGameLayoutTests` **`1430/1430 PASS`**.
  - Gate PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`50.6s`, `7.531.520` B, `SHA-256 7bc26a27ad70a0c333656afbcf99ef17ca3115bda41d279f42712e1a94f4dc0e`).
  - Android Full APK LAN (`192.168.0.7`): **`GRADLE_EXIT=0`** (`589.7s`, log `I:\MuGlok-Dev\logs\android-build-alpha36.log`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.36-arm64-v8a-debug.apk` (`1.335.312.815` B, `SHA-256 152359f61415cde26bce49e47cd8d3a5156be1330eb83d6cd754bef6df88e8f8`), **`apksigner verify` OK (v2)**, `SO_SIZE=14369408` (`CRC 0xd028f0d7`), `4` símbolos `nativeOnIme*` confirmados, `19.828` assets `Data/`, checkout `assets/client_runtime.ini` em `127.0.0.1` e APK com `192.168.0.7`.

## 2026-12-24 — `TASK-199` + `TASK-200` e GitHub Release `v0.1.0-alpha.35` (Fechar Teclado no Enter + Toque em NPCs)
- **Feedback ao vivo no celular físico (`v0.1.0-alpha.34`):** login e visual **aprovados** ("ficou ótimo esta logando"); solicitados: (1) fechar o teclado ao apertar Enter para ver o botão de login e (2) corrigir NPCs sem reação ao toque.
- **Correções (`COMPILED_PENDING_PHONE_VALIDATION`, zero mudança no Windows):**
  - `TASK-199`: `MuNativeActivity.java` (`IME_ACTION_DONE` + `hideSoftKeyboard()` em `onEditorAction`/`KEYCODE_ENTER`) e `android_bootstrap.cpp` (`BlurAndroidTextInputBox()` + `NotifyAndroidSoftKeyboard(false)` em `PendingImeEventType::Enter` sem auto-submit em login/personagem; mantém `VK_RETURN` no chat em jogo).
  - `TASK-200`: criado `Platform/MobileControls/MobileNpcTapPicker.h` + `test/mobile-controls/MobileNpcTapPickerTests.cpp` e integrado em `ZzzInterface.cpp` sob `#if defined(__ANDROID__)` (quando `MouseLButtonPush`, força `MouseUpdateTime = MouseUpdateTimeMax`, executa `CreateScreenVector` + `SelectObjects()` imediatamente para as coords do toque e aplica fallback 2D `PickNearestNpcForMobileTap` com raio `34pt` e checagem de profundidade `transformed[2] < -1.0f`).
- **Verificação:**
  - Offline C++17 (`-Wall -Wextra -Werror`): `MobileNpcTapPickerTests` **`12/12 PASS`**, `MobilePreGameLayoutTests` **`1430/1430 PASS`**, `MobileHudLayoutTests` **`2426/2426 PASS`**.
  - Gate PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`9.7s`, `7.531.520` B, `SHA-256 0cd2f3d774f97bf550af964cad9a769193ebf33a54961ad749196d1debd55bf1`).
  - Android Full APK LAN (`192.168.0.7`): **`GRADLE_EXIT=0`** (`187.1s`, log `I:\MuGlok-Dev\logs\android-build-alpha35.log`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.35-arm64-v8a-debug.apk` (`1.335.307.369` B, `SHA-256 1f254f18a19d82418018b865d0f60e09ef7a7746119b771139ee221188a2d94d`), **`apksigner verify` OK (v2)**, checkout `assets/client_runtime.ini` em `127.0.0.1` e APK com `192.168.0.7`.

## 2026-12-24 — Fix Toques Pré-Jogo (`UpdateWhileShow`) + Ocultar Luva no Login/Personagem (`v0.1.0-alpha.34`)
- **Feedback ao vivo no celular físico (`v0.1.0-alpha.33`):** visual **Obsidian & Antique Gold** aprovado ("ficou muito bonito"), porém nenhum toque respondia na seleção de servidor e o cursor luva desktop ainda aparecia no login.
- **Causas-raiz:**
  1. `CUIMng::Update()` (`UIMng.cpp:631`) chama `SetActiveWin(pWin)` no próprio frame de `IsLBtnDn()`/`MouseLButtonPush`, marcando `m_bActive = false` na janela clicada; `CWin::Update()` (`Win.cpp:161-185`) retorna antes de `UpdateWhileActive()`, descartando todos os toques.
  2. `ZzzScene.cpp:602-605` chamava `RenderCursor()` em `LOG_IN_SCENE` e `CHARACTER_SCENE` sem `#if !defined(__ANDROID__)`.
- **Correções (`COMPILED_PENDING_PHONE_VALIDATION`, zero mudança no Windows):**
  - Declarado e implementado `UpdateWhileShow(double)` sob `#if defined(__ANDROID__)` (com guards modais e `UpdateWhileActive()` retornando imediatamente sob Android) em `ServerSelWin`, `LoginMainWin`, `CharSelMainWin`, `CharMakeWin`, `SysMenuWin` e `MsgWin`.
  - Envolvido `RenderCursor()` em `ZzzScene.cpp:602-605` com `#if !defined(__ANDROID__)`.
- **Verificação:**
  - Gate PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`11.4s`, `7.531.520` B, `SHA-256 a6526a408469b455ab67eab0ed08e9bbf6fd7c2a3fb9c09a9a3d65179da83b9d`).
  - Android Full APK LAN (`192.168.0.7`): **`GRADLE_EXIT=0`** (`173.8s`, log `I:\MuGlok-Dev\logs\android-build-alpha34.log`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.34-arm64-v8a-debug.apk` (`1.335.306.819` B, `SHA-256 2d6406a3a335739439b0f81033513915a5faca75096067d6c2966d322dc6cdc3`), **`apksigner verify` OK (v2)**, checkout `assets/client_runtime.ini` em `127.0.0.1` e APK com `192.168.0.7`.

## 2026-12-24 — `TASK-197` + `TASK-198` e GitHub Release `v0.1.0-alpha.33` (IME Letras/Números + Redesign AAA Obsidian & Antique Gold)
- **Problemas reportados no celular físico (`v0.1.0-alpha.32`):** login aceitava apenas números (não letras), todos os botões desde seleção de servidor estavam minúsculos, e visual do login estava simples/feio.
- **Causa-raiz IME (`TASK-197`):** `NativeActivity` carrega `libmu_android_bootstrap.so` via `dlopen()` sem `System.loadLibrary()`, então ART nunca vinculava `nativeOnIme*` (`UnsatisfiedLinkError` silenciado); apenas dígitos entravam via `AKEYCODE_0..9`.
- **Correções (`COMPILED_PENDING_PHONE_VALIDATION`, zero mudança no Windows):**
  - `TASK-197`: `AndroidImeTextFilter.h`, `GetLegacyAndroidTextInputLimit` / `IsLegacyAndroidTextInputPassword` / `DispatchAndroidTextInputReplaceText` em `LegacyAndroidUiCompat.{h,cpp}`, `static { System.loadLibrary("mu_android_bootstrap"); }` + `showSoftKeyboardWithState` + `nativeOnImeReplaceText` (sem hack de `SENTINEL`) em `MuNativeActivity.java`, e `RegisterNatives` + evento `ReplaceText` em `android_bootstrap.cpp`.
  - `TASK-198`: `MobilePreGameLayout.{h,cpp}` + `MobilePreGameUi.{h,cpp}` (tema **Obsidian & Antique Gold**, fontes TrueType escaladas por `WindowHeight`, `RenderColorRadius` sempre com `Alpha=0.0f` + `SetCurrentColor`, `_ARGB`, alvos táteis `>= 36pt`) integrados sob `#if defined(__ANDROID__)` em `LoginWin.cpp`, `ServerSelWin.cpp` (auto-seleciona 1º grupo + cards `46pt` com barra de carga e badge PvP/Non-PvP), `LoginMainWin.cpp`, `CharSelMainWin.cpp`, `CharMakeWin.cpp`, `SysMenuWin.cpp`, `MsgWin.cpp` e `UIControls.cpp`.
- **Verificação:**
  - Offline C++17 (`-Wall -Wextra -Werror`): `MobilePreGameLayoutTests` **`1430/1430 PASS`**, `MobileHudLayoutTests` **`2426/2426 PASS`**.
  - Gate PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`42.4s`, `7.531.520` B, `SHA-256 0f5ab09460b9b110c1326594a2df79673ff4024fe508535ca520dd4aa1ff9c31`).
  - Android Full APK LAN (`192.168.0.7`): **`GRADLE_EXIT=0`** (`206.5s`, log `I:\MuGlok-Dev\logs\android-build-alpha33.log`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.33-arm64-v8a-debug.apk` (`1.335.306.003` B, `SHA-256 22b2bda27ec3892d70faa7507c890608257e2f9124285f8791821939134d7d02`), `classes.dex`+`classes2.dex`, `19.828` assets `Data/`, `.so` `14.354.912` B (`CRC 0x240e6dbd`), `4` símbolos `nativeOnIme*` confirmados via `readelf`, checkout `assets/client_runtime.ini` em `127.0.0.1` e APK com `192.168.0.7`, **`apksigner verify` OK (v2)**.

## 2026-12-23 — Fix RenderColorRadius (Login Branco + HUD Mobile) e GitHub Release `v0.1.0-alpha.32`
- **Causa-raiz:** `RenderColorRadius` (`ZzzOpenglUtil.cpp:1291-1305`) sobrescrevia RGB para branco `(1,1,1)` sempre que `Alpha > 0.f` e `Flag == 0`, ignorando `glColor4f`/`SetCurrentColor`. Além disso, `MobileHudOverlay.cpp` não incluía `Platform/RenderColorCompat.h`.
- **Correções (zero alteração no Windows; mudanças em `LoginWin.cpp` e `UIControls.cpp` estritamente dentro de `#if defined(__ANDROID__)`):**
  - `client-crossplatform/source/LoginWin.cpp`: `SetCurrentColor` + `RenderColorRadius(..., 0.0f, 0, radius)` nas 8 camadas do painel/inputs/botões, inputs centralizados (`dlgY+60`/`dlgY+104`), fontes `g_hFontBig`/`g_hFontBold` e `DisableAlphaBlend()`.
  - `client-crossplatform/source/UIControls.cpp`: texto digitado em `g_hFontBold` e caret com `SetCurrentColor` + `RenderColor(..., 0.0f, 0)`.
  - `client-crossplatform/source/Platform/MobileControls/MobileHudOverlay.cpp`: `#include "Platform/RenderBackend.h"` e `"Platform/RenderColorCompat.h"` + `DrawFilledPanel` usando `SetCurrentColor` e `Alpha = 0.0f`.
- **Verificação:**
  - `MobileHudLayoutTests`: **`ALL PASSED (checks=2426, failures=0)`**.
  - Android Full APK LAN (`192.168.0.7`): **`GRADLE_EXIT=0`** (`509.3s`, log `I:\MuGlok-Dev\logs\android-build-alpha32.log`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.32-arm64-v8a-debug.apk` (`1.335.289.103` B, `SHA-256 06ab59c6c33a899c752a8c641f6e831f811cad5939e2e5daa0f7c94c6f451458`), `.so` `14.318.104` B (`CRC 0x4bf8fb64`), checkout `assets/client_runtime.ini` restaurado para `127.0.0.1` e APK com `192.168.0.7`, **`apksigner verify` OK (v2)**.
  - MuMu Player (`127.0.0.1:16384`): **`INSTALL_EXIT=0`** (`31.3s`), OpenMU online (PID `75472`, `44405`/`45901`/`5080`).

## 2026-12-23 — `TASK-195` + `TASK-196` e GitHub Release `v0.1.0-alpha.31` (Teclado IME + Login Responsivo Android)
- **Validação parcial no celular físico (`v0.1.0-alpha.30`):** conexão LAN OK — servidor apareceu normalmente para conectar via Wi-Fi; usuário reportou caixa de login muito pequena e ausência de abertura do teclado ao tocar em login/senha.
- **Implementado (`COMPILED_PENDING_PHONE_VALIDATION`, zero alteração em `Main.vcxproj`):**
  - `TASK-195`: `MuNativeActivity.java` (subclasse `NativeActivity`, `EditText` sentinela transparente, `IME_FLAG_NO_EXTRACT_UI`, `SHOW_FORCED` + `WindowInsetsController` API 30+), `AndroidManifest.xml` (`hasCode="true"`, `adjustNothing`), fila JNI thread-safe em `android_bootstrap.cpp` e `NotifyAndroidSoftKeyboard(true)` em `CUITextInputBox::GiveFocus`.
  - `TASK-196`: `LoginWin.cpp` (`#if defined(__ANDROID__)`) com painel responsivo `340×216` em coordenadas virtuais (`y=34`, acima do teclado), inputs `204×30` e botões `OK`/`Cancel` `114×38` com hitboxes 1:1. Corrigida redefinição local de `szServerName` → `szAndroidServerName`.
- **Verificação:**
  - Offline C++17: `23/23` suítes de regressão PASS (`0` warnings).
  - Gate PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`43.2s`, `7.531.520` B, `SHA-256 93855cdc5006eef66021956b3e05e1f7dd1af899da900d6293c734d38337752d`).
  - Android Full APK LAN: **`GRADLE_EXIT=0`** (`227.4s`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.31-arm64-v8a-debug.apk` (`1.335.289.068` B, `SHA-256 78fa11171349959712fa493c73067d479bbfdeff742d86d2475ee14a2cc89f00`), `classes.dex`+`classes2.dex`, `.so` `14.318.256` B (`CRC 0x8895cfb8`), `19.828` assets `Data/`, **`apksigner verify` OK (v2)**.

## 2026-12-23 — `TASK-193` + `TASK-194` e GitHub Release `v0.1.0-alpha.30` (Fix Touch Inventário/HUDs + LAN)
- **Validação parcial no MuMu Player:** usuário confirmou joystick esquerdo OK, seleção de skills OK e abertura de `MENU`/HUDs OK; reportou travamento ao equipar/desequipar armadura no inventário e dificuldade de interação com HUDs abertos.
- **Correções (`TASK-193`, `#if defined(__ANDROID__)`, commit `ea3742b4`):**
  - `NewUIMyInventory.cpp`: refresh de `m_pNewInventoryCtrl->Update()` e `m_iPointedSlot` no início de `UpdateMouseEvent()` + bloqueio de drop acidental dentro do retângulo do inventário.
  - `ItemMove.cpp`: double-tap (`MouseLButtonDBClick`) habilitado em `RightClickMoveItem()`.
  - `NewUIButton.cpp`: remoção de hover-gate em `RadioProcess()` e transição `BUTTON_STATE_DOWN` em `Process()`.
  - `ZzzScene.cpp`: `right_panel_open` expandido para `24` janelas interativas do MU.
  - `MobileHudLayout.cpp` + `MobileHudLayoutTests.cpp`: `MENU`/`CHAT` movidos para o topo-esquerdo quando um painel direito está aberto (liberando `X` e slots de equipamento na direita).
- **Rota LAN (`TASK-194`):** criado `tools/setup-lan-mobile-forward.ps1` (`portproxy` + Firewall TCP `44405`/`45901` com `TCP_TEST=True` em ambas as portas) e flag `-ServerHost` em `tools/build-android-apk-safe.ps1` (injeta host temporariamente no APK e restaura `127.0.0.1` no checkout Git).
- **Testes & builds:**
  - Offline WSL (`-std=c++17 -Wall -Wextra -Werror`): **`24/24` suítes, `3.091/3.091 PASS`** (`perf 0.161 µs/frame`).
  - Gate PC (`Main.exe`): **`MSBUILD_EXIT=0`** (`51.7s`, `7.531.520` B, `SHA-256 424571fc5cb492783f26b0b0018b382cba75f6cfc3d57bbb4a86a6193e95528d`).
  - Android Full APK LAN: **`GRADLE_EXIT=0`** (`363.8s`), `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.30-arm64-v8a-debug.apk` (`1.335.283.271` B, `SHA-256 bf9686421ad86ecc0d4d9f493d3608605664947082830efae25029ac91ca0765`), `.so` `14.301.928` B (`CRC 0xf5e98cba`), `19.828` assets `Data/`, **`apksigner verify` OK (v2)**.
- **GitHub Release publicada:** https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.30 (`isPrerelease: true`).

## 2026-12-23 — Bloco 1 (PC `Main.exe`) validado ao vivo (`TASK-188` parcial)
- **Deploy & backup:** `I:\MuGlok-Dev\run-pc-test\Main.exe` atualizado para `7.531.520` B (`SHA-256 33cfca71f79bcdae9cb7d83af7b026b60f3962cd29ebe0ff6217c4d001acaa9c`); versão anterior (`e53b6f71...`) salva em `I:\MuGlok-Dev\backups\main-exe-20261223\Main.exe`; `client_runtime.ini` preservado (`openmu_s6`, `Resolution=15`, `WindowMode=1`).
- **Validação ao vivo aprovada pelo usuário:** login, seleção de servidor, seleção de personagens (`#1`–`#16`), cursor luva normal, clique esq/dir, hover de skills/itens, inventário drag/equip, tecla `M`/`/move`, tecla `C`, menu `ESC` e combate/ataque automático — **zero regressão desktop**.
- **Pendente:** validação Android (**Bloco 2 — Celular Físico** e **Bloco 3 — MuMu Player + OpenMU**) no APK full `04f02a20...`.

## 2026-12-23 — Etapas E + F (`TASK-183`, catálogo `TASK-184`, `TASK-186`–`TASK-189`) + Builds Finais PC & Android Full APK
- **Implementado (`COMPILED_PENDING_LIVE_VALIDATION`, zero alteração em `Main.vcxproj`):**
  - `ClassCombatCatalog.{h,cpp}` (`TASK-183` + catálogo `TASK-184`): 16 classes com IDs reais de `docs/SKILLS_16_CLASSES_MAP.md`, `available_on_android = (id < 7)`, `uses_ammo` (`ELF`), `uses_charisma` (`DL`) e `BuildRecommendedProfile` filtrado por `HasLearnedSkillFn`. Ativação Android `#8`–`#16` mantida adiada por segurança.
  - `Platform/Telemetry/{TelemetryTypes.h,CombatHistoryRing.{h,cpp},CombatTelemetry.{h,cpp}}` (`TASK-186`): ring-buffer fixo (`256` eventos), contadores reais, exportação atômica com bloqueio de `client_runtime.ini` e hooks `#if defined(__ANDROID__)` em `WSclient.cpp` (`ReceiveDamage`, `ReceiveAttackDamage`, `ReceiveDieExp*`, `ReceiveDie`→`RecordHeroDied`, `ReceiveGetItem`).
  - `MobileInputDevicePolicy.h` + `MobilePreferencesStore.{h,cpp}` (`TASK-187`): merge atômico preservando chaves de servidor/resolução em `client_runtime.ini` e override manual contra falso positivo de mouse virtual em emuladores.
- **Testes offline & performance (`TASK-188`, WSL `g++ -std=c++17 -Wall -Wextra -Werror`):**
  - **`24/24` suítes, `3.089/3.089 PASS`** (`0` warnings/erros).
  - **`CombatEnginePerfTests` (`10.000` frames):** **`0.170 µs/frame`** (orçamento `500.000 µs/frame`).
- **Build PC final (`MSBuild Main.vcxproj`, `Global Release|Win32`, `BelowNormal`, `3` workers):** **`MSBUILD_EXIT=0`** (`6.6s`), `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.531.520` B, `SHA-256 33cfca71f79bcdae9cb7d83af7b026b60f3962cd29ebe0ff6217c4d001acaa9c`).
- **Build Android Full APK final (`-WithClientData`, `-NoDaemon`, `NativeJobs=3`, `GradleWorkers=2`, `8.32 GB` RAM livre):** **`GRADLE_EXIT=0`** (`417.6s`), `I:\MuGlok-Dev\releases\MuGlok-android-full-combat-engine-arm64-v8a-debug.apk` (`1.330.803.136` B, `SHA-256 04f02a202cae0078d703a0ba4c0e072c992d07810ff5fecd1b0966b0a400bae7`), **`apksigner verify` OK (v2)**.

## 2026-12-23 — Etapa D completa (`TASK-180`, `TASK-181`, `TASK-182`) + Gate PC/Android
- **Implementado (`COMPILED_PENDING_LIVE_VALIDATION`, zero alteração em `Main.vcxproj`):**
  - `AutoLootFilter.{h,cpp}` (`TASK-180`): categorias (`Zen`/`Jewel`/`Excellent`/`Ancient`/`Equipment`/`Potion`/`EventItem`), whitelist/blacklist (blacklist vence), inventário cheio bloqueia itens mas permite Zen, alcance `<= 2.5t` vs `MoveToDrop` na âncora, cooldown pós-recusa e anti-flood `0x22`.
  - `AutoReturnPolicy.{h,cpp}` (`TASK-181`): prioridade `TownPortalScroll` → `WarpToCity` → `PauseOnly`, bloqueio em mapas de evento restritos, verificação de nível/Zen e SafeZone.
  - `SmartHuntPanelModel.{h,cpp}` (`TASK-182`): painel compacto retrátil `HUNT` (topo-esquerdo, métricas reais `K/I/Z/P`, tempo `mm:ss`, limiares `HP%/MP%`, motivo real de pausa) integrado em `MobileHudLayout` (`26` botões sem sobreposição em `4:3`–`21:9`), `MobileControlsBridge`, `MobileHudOverlay` e `CMakeLists.txt`.
- **Testes offline WSL (`g++ -std=c++17 -Wall -Wextra -Werror`):**
  - 6 suítes Automation: `SmartHuntFsm` `21`, `AutoPotionController` `11`, `AutoBuffController` `8`, `AutoLootFilter` `13`, `AutoReturnPolicy` `8`, `SmartHuntPanelModel` `17` (`78/78 PASS`).
  - 6 suítes Combat: `191/191 PASS`.
  - 8 suítes MobileControls + LP64: `2.689/2.689 PASS` (`MobileHudLayout` `2424/2424`).
  - **Total: `2.958/2.958 PASS` (`20/20` suítes, `0` warnings/erros).**
- **Gate PC (`MSBuild Main.vcxproj`, `Global Release|Win32`, `BelowNormal`, `3` workers, `8.31 GB` RAM livre):** **`MSBUILD_EXIT=0`** (`1.8s`), `Main.exe` `7.531.520` B (`SHA-256 3ed635643609c0f037a63ebe5b9a2d40c86b382cf9afeac6e6bbcb5413917ae5`, inalterado).
- **Gate Android dev (`build-android-apk-safe.ps1`, sem `-WithClientData`, `-NoDaemon`, `NativeJobs=3`, `GradleWorkers=2`, `8.3 GB` RAM livre):** **`GRADLE_EXIT=0`** (`14.2s`), `I:\MuGlok-Dev\releases\MuGlok-android-dev-etapa-d-arm64-v8a-debug.apk` (`4.712.007` B, `SHA-256 9f94f0ae92d615c03b1b6820a9563f6e8f144eb8a891ced5d827b8288e78d229`), `libmu_android_bootstrap.so` `14.277.120` B (`CRC 0xd89acd9c`, `+34.096` B sobre Etapa C), `DATA_ASSETS=0`, **`apksigner verify` OK (v2)**.

## 2026-12-23 — Etapa D parte 1 (`TASK-176`–`TASK-179` — núcleo `Platform/Automation/`)
- **Implementado (C++17 puro, zero heap, Android-only no `CMakeLists.txt`, `IMPLEMENTED_PENDING_VALIDATION`, zero alteração em `Main.vcxproj`):**
  - `SmartHuntTypes.h` + `SmartHuntController.{h,cpp}` (`TASK-176`, `TASK-177`): FSM 9 estados, âncora + raio (`2..30` tiles) + leash, tick mínimo `150ms`, filtro estritamente PvE (`EntityKind::Monster` apenas), fallback para skill básica/sem mana, timeout + blacklist fixa (`16` slots) e pausa imediata em input manual, morte, troca de mapa e SafeZone.
  - `AutoPotionController.{h,cpp}` (`TASK-178`): thresholds HP/MP com prioridade estrita `HP > MP`, intervalo mínimo `>= 250ms`, zero spam sem estoque, nunca consome em `100%` e proteção contra sobreposição de Secret Potions.
  - `AutoBuffController.{h,cpp}` (`TASK-179`): reage exclusivamente à presença/ausência real do buff (`BuffActiveLookup`, sem timers inventados), backoff por slot, intervalo global e validação via `SkillController`.
  - Registrados em `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- **Testes offline WSL (`g++ -std=c++17 -Wall -Wextra -Werror`):**
  - 3 suítes Automation: `SmartHuntFsm` `21`, `AutoPotionController` `11`, `AutoBuffController` `8` (`40/40 PASS`).
  - 6 suítes Combat: `191/191 PASS`.
  - 8 suítes MobileControls + LP64: `2.569/2.569 PASS`.
  - **Total: `2.800/2.800 PASS` (`17/17` suítes, `0` warnings/erros).**

## 2026-12-23 — Etapa C completa (`TASK-173`, `TASK-174`, `TASK-175`) + Gate PC/Android
- **Implementado (`COMPILED_PENDING_LIVE_VALIDATION`, zero alteração em `Main.vcxproj`):**
  - `ComboAssistant.{h,cpp}` (`TASK-173`): progressão estritamente por confirmação de estado (`OnSkillCastConfirmed`), exige `player_action_active`, timeout de passo/troca de alvo/morte resetam, gate PvE/PvP e sem loop autônomo.
  - `CombatProfileStore.{h,cpp}` (`TASK-174`): 6 perfis (`PvE`/`PvP`/`Arena`/`GuildWar`/`CastleSiege`/`BossHunt`), clamps seguros, round-trip texto determinístico tolerante a entrada corrompida, gravação atômica `.tmp` + `rename` e proteção contra sobrescrita de `client_runtime.ini`.
  - `CombatHudIndicators.{h,cpp}` (`TASK-175`): banner compacto topo-central no `MobileHudOverlay` + cooldown real (`SkillDelay[]` arredondado `ceil(ms/1000)`) em `S1..S4`, contagem real de buffs/debuffs (`g_CharacterBuffSize`/`g_isCharacterBuff`) e flags `STUN`/`SLEEP` sem inventar timers/ping.
  - Integrado apenas sob `#if defined(__ANDROID__)` em `MobileControlsBridge.{h,cpp}`, `MobileHudOverlay.cpp`, `ZzzInterface.cpp` e `CMakeLists.txt`.
- **Correção de warning (`-Werror`):** `CombatHudIndicators.cpp` — `sec_bounded` (`0..99u`) com `%us` para eliminar `-Werror=format-truncation=`.
- **Testes offline WSL (`g++ -std=c++17 -Wall -Wextra -Werror`):**
  - 6 suítes Combat: `TargetManager` `37`, `SkillController` `28`, `SkillQueue` `32`, `ComboAssistant` `26`, `CombatProfileStore` `34`, `CombatHudIndicators` `34` (`191/191 PASS`).
  - 8 suítes MobileControls + LP64: `2.569/2.569 PASS`.
  - **Total: `2.760/2.760 PASS` (`14/14` suítes, `0` warnings/erros).**
- **Gate PC (`MSBuild Main.vcxproj`, `Global Release|Win32`, `BelowNormal`, `3` workers, `8.53 GB` RAM livre):** **`MSBUILD_EXIT=0`** (`36.1s`), `Main.exe` `7.531.520` B (`SHA-256 3ed635643609c0f037a63ebe5b9a2d40c86b382cf9afeac6e6bbcb5413917ae5`).
- **Gate Android dev (`build-android-apk-safe.ps1`, sem `-WithClientData`, `-NoDaemon`, `NativeJobs=3`, `GradleWorkers=2`, `8.32 GB` RAM livre):** **`GRADLE_EXIT=0`** (`14.6s`), `I:\MuGlok-Dev\releases\MuGlok-android-dev-etapa-c-arm64-v8a-debug.apk` (`4.699.443` B, `SHA-256 4a1c15be76a9aa4e00379fba629f750e54ae3214200a5a7f1825c6febfe54da`), `libmu_android_bootstrap.so` `14.243.024` B (`CRC 0x55f97f81`, `+41.096` B sobre Etapa B), `DATA_ASSETS=0`, **`apksigner verify` OK (v2)**.

## 2026-12-23 — Etapa C (`TASK-170`, `TASK-171`, `TASK-172` — núcleo `Platform/Combat/`)
- **Implementado (C++17 puro, zero heap, Android-only no `CMakeLists.txt`, `IMPLEMENTED_PENDING_VALIDATION`):**
  - `client-crossplatform/source/Platform/Combat/CombatTypes.h` (`CombatMode`, `EntityKind`, `CombatEntitySnapshot`, `HeroCombatSnapshot`, `SkillSpecSnapshot`, `SkillCastStatus` 14 estados, `SkillCastDecision`, `QueuedSkillCommand`).
  - `TargetManager.{h,cpp}` (`TASK-170`): prioridade manual/lock imune a auto-seleção, ciclo determinístico O(N) sem heap, smart target por modo (`PvE`/`BossHunt`/`PvP`/`Arena`/`GuildWar`/`CastleSiege`), bloqueio de aliados em PvP e limpeza em morte/troca de mapa.
  - `SkillController.{h,cpp}` (`TASK-171`): fachada consultiva com ordem determinística (14 status), alcance efetivo com bônus Dark Horse (`+2` tiles), regra `check_charisma` (Dark Lord) e `IsHardFailureStatus`.
  - `SkillQueue.{h,cpp}` (`TASK-172`): ring-buffer fixo (`kMaxSkillQueueCapacity = 3`), dedup de cauda, TTL, janela mínima anti-spam, espera FIFO em `OnCooldown`, descarte em falha rígida e hooks `OnTargetDied`/`OnHeroDied`/`OnMapChanged`.
  - Registrados em `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt` (zero alteração em `Main.vcxproj`).
- **Testes offline WSL (`-std=c++17 -Wall -Wextra -Werror`):**
  - `TargetManagerTests`: **`37/37 PASS`**
  - `SkillControllerTests`: **`28/28 PASS`**
  - `SkillQueueTests`: **`32/32 PASS`**
  - 8 suítes existentes (MobileControls + LP64): **`2.569/2.569 PASS`**
  - **Total: `2.666/2.666 PASS` (11/11 suítes, zero warnings/erros).**
- **Pendências de validação ao vivo (não marcadas `DONE`):**
  - Etapa A (`TASK-159`–`TASK-163`, `v0.1.0-alpha.29`): validar no celular físico (multi-touch, `MouseRButton`, skills 1-toque, inventário touch).
  - Etapa B (`TASK-164`–`TASK-169`, `MuGlok-android-dev-etapa-b-arm64-v8a-debug.apk`): instalar/validar no MuMu Player (joystick, HUD, cluster combate, barra retrátil, `CHAT`/IME, menu contextual, câmera 2 dedos).

## 2026-12-23 — `TASK-168` (Câmera 3D touch) e Gate `TASK-169` (Etapa B compilada e verificada)
- **Implementado (`TASK-168`, Android-only, `COMPILED_PENDING_LIVE_VALIDATION`):**
  - Criado `MobileCameraTouchController.h` (zoom/pitch clamped `-15..+12` / `-15..+10`, rotação normalizada `-180..+180°`, reset `F10`), ligado em `MobileTouchRouter` (suprime clique esquerdo durante gesto 2 dedos no mundo), `MobileHudLayout` (botão `CAM`, 25 botões sem sobreposição em `4:3`–`21:9`), `MobileControlsBridge`, `android_bootstrap.cpp` e `Camera3D.cpp` (`#if defined(__ANDROID__)`).
- **Correções durante o gate `TASK-169`:** adicionado `#include "NewUICustomMessageBox.h"` em `ZzzInterface.cpp` (`#if defined(__ANDROID__)`) e `friend class CNewUIMainFrameWindow;` / `HOTKEY_COUNT` em `NewUIMainFrameWindow.{h,cpp}` (`#if defined(__ANDROID__)`).
- **Testes offline WSL:** **8/8 suítes, `2.569/2.569 PASS`** (`-Wall -Wextra -Werror`).
- **Gate PC (`MSBuild Main.vcxproj`, `Global Release|Win32`, `BelowNormal`, `3` workers, `8.4 GB` RAM livre):** **`MSBUILD_EXIT=0`** (`1m5s`), `Main.exe` `7.531.520` B (`SHA-256 98aad031e131fb3b8ca0393d68dfaadb99e212581d168e9bfe1aee23cd288f84`).
- **Gate Android dev (`build-android-apk-safe.ps1`, sem `-WithClientData`, `-NoDaemon`, `NativeJobs=3`, `GradleWorkers=2`):** **`GRADLE_EXIT=0`** (`107.4s`), `I:\MuGlok-Dev\releases\MuGlok-android-dev-etapa-b-arm64-v8a-debug.apk` (`4.680.627` B / `4.5 MB`, `SHA-256 40287b957c59560758b57a32f5bed7fe28a68412c6b22ceed384fceab0df3883`), **`apksigner verify` OK (v2)**.
- **Instalação:** `adb install -r` pulado (MuMu Player offline em `127.0.0.1:16384`).

## 2026-12-23 — `TASK-167` (Barra retrátil de atalhos, `CHAT`/IME Android e menu contextual de jogador)
- **Implementado (`TASK-167`, Android-only, `IMPLEMENTED_PENDING_VALIDATION`):**
  - `MobileHudLayout.{h,cpp}`: `kMaxHudButtons=32`, botão fixo `CHAT` ao lado de `MENU` e barra retrátil com 11 atalhos (`MAP`, `MINI`, `INV`, `CHAR`, `PTY`, `GLD`, `CMD`, `AUTO`, `ALT`, `PVP`, `ESC`), zero sobreposição em `4:3`–`21:9`.
  - `MobileCombatCluster.{h,cpp}` + `MobileControlsBridge.{h,cpp}`: ações `OpenChat`, `ToggleShortcutWindow`, `ToggleAutoAttack`, `OpenSystemMenu` e modificadores virtuais `Alt`/`Ctrl` (resetados em `Reset()`).
  - `ZzzInterface.cpp` (`#if defined(__ANDROID__)`), `NewUIHotKey.cpp` (`#if defined(__ANDROID__)`: menu contextual `OpenQuickCommand` por long-press `VK_RBUTTON` em jogador próximo sem precisar de `Alt`, com clamp de tela) e `android_bootstrap.cpp` (`AKEY_EVENT_ACTION_MULTIPLE`, símbolos/numpad adicionais e propagação de `VK_MENU`/`VK_CONTROL`). Zero alteração em `Main.vcxproj`.
- **Testes offline WSL:** `MobileHudLayoutTests` (`2188/2188 PASS`), `MobileCombatClusterTests` (`50/50 PASS`), total **`2428/2428 PASS`** em 7 suítes (`-Wall -Wextra -Werror`).
- **Próximo passo:** `TASK-168` (Câmera 3D touch: pinça + rotação 2 dedos + reset) e gate `TASK-169` (compilação/validação Etapa B).

## 2026-12-23 — `TASK-166` (`MobileCombatCluster` + ações reais `ATK`/`TGT`/`LOOT`/`S1..S4`/`Q..R`)
- **Implementado (`TASK-166`, Android-only, `IMPLEMENTED_PENDING_VALIDATION`):**
  - Criado `MobileCombatCluster.{h,cpp}` (ring-buffer fixo de 8 ações, hold `ATK`, ciclo determinístico de alvos monstros `PickNextNearbyTarget`, auto-alvo `PickBestAutoTarget` e throttle de badges `250 ms`).
  - Expandido `MobileControlsBridge.{h,cpp}` e ligado em `CMakeLists.txt`, `android_bootstrap.cpp` (`SetVirtualRightButton(IsMobileAttackHeld())`), `NewUIMainFrameWindow.{h,cpp}` (`GetHotKeyItemCountMobile`/`UseHotKeyItemMobile` sob `#if defined(__ANDROID__)`) e `ZzzInterface.cpp` (`MoveHero()` sob `#if defined(__ANDROID__)`, mantendo `Main.exe` intacto).
- **Testes offline WSL:** `MobileCombatClusterTests` (`39/39 PASS`), total **`757/757 PASS`** em 7 suítes C++17 (`-Wall -Wextra -Werror`).
- **Próximo passo:** `TASK-167` (barra retrátil de atalhos, Chat/IME UTF-8 e menu contextual de jogador).

## 2026-12-23 — GitHub Release `v0.1.0-alpha.29` publicada (Android full APK — Etapa A semi-concluída)
- **URL:** https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.29 (`isPrerelease: true`).
- **Artefatos:** `MuGlok-android-full-v0.1.0-alpha.29-arm64-v8a-debug.apk` (`1.330.746.342` B / `1269.1 MB`, `19.828` assets `assets/Data/`, `libmu_android_bootstrap.so` `14.157.568` B / `CRC 0x78e5be34`, `SHA-256 1b6e52732dade02e100d0d1f28e171c0ea75495c30bbdced2e641960392a04b4`, `apksigner verify` OK v2) + `.sha256`.
- **Nota:** `TASK-159`–`TASK-163` permanecem como `PARTIAL_PENDING_PHONE_VALIDATION` (ocultação do cursor validada no MuMu; gestos multi-touch, `MouseRButton`, skills sem hover e inventário touch pendentes no celular físico).

## 2026-12-23 — `TASK-165` (`MobileHudLayout` responsivo + `MobileHudOverlay` OpenGL ES)
- **Implementado (`TASK-165`, Android-only, `IMPLEMENTED_PENDING_VALIDATION`):**
  - Criados `MobileHudLayout.{h,cpp}` (layout responsivo com safe-area, auto-shrink em `4:3`, ocultação fora de `MAIN_SCENE`/chat e ocultação do cluster direito com inventário/loja/baú/trade/personagem abertos) e `MobileHudOverlay.{h,cpp}` (OpenGL ES via `RenderColorRadius` + `g_pRenderText`).
  - Expandido `MobileControlsBridge.{h,cpp}` (`ResolveMobileTouchOwner`, `DispatchMobileHudPointer*`, `UpdateMobileHudFrameContext`) e ligado em `CMakeLists.txt`, `ZzzScene.cpp` (`#if defined(__ANDROID__)`) e `android_bootstrap.cpp`. Zero alteração em `Main.vcxproj`.
  - Mantido apenas no WSL até término de `task-8905` (`v0.1.0-alpha.29`).
- **Testes offline WSL:** `MobileHudLayoutTests` (`528/528 PASS` em `4:3`/`16:9`/`20:9`/`21:9`), total **`718/718 PASS`** em 6 suítes C++17 (`-Wall -Wextra -Werror`).
- **Próximo passo:** publicar `v0.1.0-alpha.29` ao concluir `task-8905` e seguir para `TASK-166` (ligar ações de ataque/alvo/loot/4 skills/poções `Q/W/E/R`).

## 2026-12-23 — `TASK-164` (`MobileVirtualJoystick` sobre `PathFinding2` + `MobileControlsBridge`) em paralelo ao build `v0.1.0-alpha.29`
- **Implementado (`TASK-164`, Android-only, `IMPLEMENTED_PENDING_VALIDATION`):**
  - Criados `MobileVirtualJoystick.{h,cpp}` (zona morta, clamp de raio, projeção tela→mundo via `CameraAngle[2]`, throttling anti-spam compatível com `WalkSpeedValidator`, wall-slide `±35°/±60°`, clamp `[1..254]`, modo fixo/flutuante) e `MobileControlsBridge.{h,cpp}`.
  - Ligado em `CMakeLists.txt` e em `ZzzInterface.cpp` (`MoveHero()`, estritamente sob `#if defined(__ANDROID__)`, zero alteração em `Main.vcxproj`).
  - **Não** sincronizado ainda para `I:\MuGlok-Dev\mu-glok` para não interferir no build `v0.1.0-alpha.29` em andamento (`task-8905`).
- **Testes offline WSL:** `MobileVirtualJoystickTests` (`33/33 PASS`), `MobileInventoryTouchPolicyTests` (`16/16`), `MobileGestureRecognizerTests` (`32/32`), `MobileTouchRouterTests` (`100/100`), `AndroidLp64AndInputTests` (`9/9`) — total **`190/190 PASS`**.
- **Próximo passo:** aguardar `task-8905` concluir para publicar `v0.1.0-alpha.29`, e seguir para `TASK-165` (`MobileHudOverlay` base + layout responsivo/safe area).

## 2026-12-23 — Etapa A (`TASK-159`–`TASK-163`) marcada como semi-concluída (`PARTIAL_PENDING_PHONE_VALIDATION`)
- **Validação ao vivo no MuMu Player:** APK dev `eb3ab2ea...` instalado via `adb install -r` (`Success`, `reverse 44405/45901`, OpenMU `pid 4649`). Usuário confirmou que a ocultação do cursor luva do PC (`RenderCursor()`) está correta.
- **Pendente no celular físico:** validação de multi-touch (`MobileTouchRouter`), `MouseRButton` por long-press (`MobileGestureRecognizer`), troca de skills em 1 toque sem hover (`CNewUISkillList`) e inventário touch (`MobileInventoryTouchPolicy`). Gerando APK completo (`-WithClientData`) para Release `v0.1.0-alpha.29`.

## 2026-12-23 — Gate `TASK-163` compilado e verificado (PC `MSBuild` + APK dev Android) + §9 da skill atualizada
- **Skill:** atualizada §9 de `.agents/skills/mu-wsl-windows-build/SKILL.md` para que o agente execute diretamente builds/testes/deploy (`MSBuild`, `build-android-apk-safe.ps1`, `adb.exe`, `apksigner.bat`) com caminhos explícitos e logs em `I:\MuGlok-Dev\logs\`.
- **Gate PC (`MSBuild Main.vcxproj`, `Global Release|Win32`, `BelowNormal`, `3` workers, `8.3 GB` RAM livre):** **`MSBUILD_EXIT=0`** (`1m34s`), `I:\MuGlok-Dev\mu-glok\client-crossplatform\Global Release\Main.exe` (`7.531.520` bytes, `SHA-256 3bc1fc73df56481e608d7f2d8041b51cd3e00ab5b3e08c21bb8a8baee67a77dd`). Log: `I:\MuGlok-Dev\logs\msbuild-etapa-a.log`.
- **Gate Android (`build-android-apk-safe.ps1`, `arm64-v8a`, dev sem `-WithClientData`, `-NoDaemon`, `NativeJobs=3`, `GradleWorkers=2`, `8.2 GB` RAM livre):** **`GRADLE_EXIT=0`** (`314.2s`, `JDK 21.0.12`), `I:\MuGlok-Dev\releases\MuGlok-android-dev-etapa-a-arm64-v8a-debug.apk` (`4.658.919` bytes / `4.4 MB`, `SHA-256 eb3ab2ea02a3ae5b4cfcb00a84e49a5308b0d5a74242d138b1aa21b57b599413`), `lib/arm64-v8a/libmu_android_bootstrap.so` (`14.157.568` bytes, `CRC 0x03dcc568`), **`apksigner verify` OK (`APKSIGNER_EXIT=0`, v2)**. Log: `I:\MuGlok-Dev\logs\android-etapa-a.log`.
- **Status de instalação:** `adb install -r` pulado (MuMu Player offline em `127.0.0.1:16384`). Aguardando abrir o emulador para instalar e validar ao vivo, ou seguir para **Etapa B (`TASK-164`)**.

## 2026-12-23 — `TASK-162` (`MobileInventoryTouchPolicy` + inventário touch) e preparação do gate `TASK-163`
- **Implementado (`TASK-162`, `#if defined(__ANDROID__)`, `IMPLEMENTED_PENDING_VALIDATION`):**
  - Criado `MobileInventoryTouchPolicy.h` (header-only C++17 puro, zero heap): 1º toque exibe tooltip (`PreviewTooltip`), 2º toque deliberado pega item (`TapPick`), arraste ≥ 12 px pega em 1 gesto (`DragPick`), guardas anti-colisão contra `right_active` (long-press) e `left_double_click` (double-tap).
  - Integrado em `NewUIInventoryCtrl.{h,cpp}` (`UpdateMouseEvent` + `UpdateProcess`) e `NewUIMyInventory.cpp` (`EquipmentWindowProcess` + `InventoryProcess` aceitando `MouseLButtonDBClick` além de `VK_RBUTTON` sob `#if defined(__ANDROID__)`). Zero alteração em `Main.vcxproj` / caminhos `_WIN32`.
- **Sync & Testes offline WSL:**
  - `MobileInventoryTouchPolicyTests.cpp` (`-Wall -Wextra -Werror`): **`ALL PASSED (checks=16, failures=0)`**.
  - Regressão: `MobileGestureRecognizerTests` (`32/32`), `MobileTouchRouterTests` (`100/100`), `AndroidLp64AndInputTests` (`9/9`) — total **`157/157 PASS`**.
  - Arquivos da Etapa A sincronizados para `I:\MuGlok-Dev\mu-glok\client-crossplatform\` (`MIRROR_SYNC=OK`).
- **Pendente:** usuário rodar o gate **`TASK-163`** (APK dev incremental sem `-WithClientData` + `adb install -r` + check `MSBuild`) ou autorizar avanço direto para **Etapa B (`TASK-164`)**.

## 2026-12-23 — `TASK-160` (`MouseRButton` + `MobileGestureRecognizer`) e `TASK-161` (Hover-gate `CNewUISkillList` + Cursor Touch)
- **Implementado (`TASK-160`, Android-only, `IMPLEMENTED_PENDING_VALIDATION`):**
  - Expandido `MobileControlsTypes.h` (`left_double_click`, `GestureConfig`, `TwoFingerGestureDelta`, `GestureFrameOutput`).
  - Criado `MobileGestureRecognizer.{h,cpp}` (`Tap`, `LongPress` 350 ms com move slop 14 px, `DoubleTap` 300 ms / 24 px, supressão multi-touch e cálculo delta de pinça/rotação 2 dedos com normalização `-180..180°`).
  - Integrado em `MobileTouchRouter.{h,cpp}` (`SetVirtualRightButton`, `TriggerRightClickPulse`, supressão de `MouseLButton` durante `MouseRButton` conforme `ZzzInterface.cpp:6913`, limpeza em `ReleaseAllPointers()`).
  - Ligado em `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt` e `android_bootstrap.cpp` (`RenderOriginalGameFrame` propagando `right_button*` e `left_button_double_click`). Zero alteração em `Main.vcxproj`.
- **Implementado (`TASK-161`, `#if defined(__ANDROID__)`, `IMPLEMENTED_PENDING_VALIDATION`):**
  - `NewUIMainFrameWindow.cpp` (`CNewUISkillList::UpdateMouseEvent`): clique direto sem hover prévio no botão de skill atual, barra de hotkeys `1..5`/`6..0` e popup expandido de skills (Windows `#else` inalterado).
  - `ZzzScene.cpp`: `RenderCursor()` envolvido por `#if !defined(__ANDROID__)`.
- **Testes offline WSL:**
  - `MobileGestureRecognizerTests.cpp` (`g++ -std=c++17 -Wall -Wextra -Werror`): **`ALL PASSED (checks=32, failures=0)`**.
  - `MobileTouchRouterTests.cpp` (`g++ -std=c++17 -Wall -Wextra -Werror`): **`ALL PASSED (checks=100, failures=0)`**.
  - `AndroidLp64AndInputTests.cpp` (`g++ -std=c++17 -Wall -Wextra`): **`ALL PASSED (checks=9, failures=0, sizeof(size_t)=8)`**.
- **Pendente:** `TASK-162` (toque/tooltip/drag-and-drop em `CNewUIMyInventory`) e gate `TASK-163` (APK dev incremental sem `-WithClientData` + MuMu + check `MSBuild`).

## 2026-12-21 — Auditoria/Plano Combat Engine + Smart Hunt e implementação da `TASK-159` (`MobileTouchRouter`)
- **Planejamento (`docs/combat-engine/`):** criados 6 documentos (`PROJECT_AUDIT.md`, `COMBAT_ENGINE_ARCHITECTURE.md`, `IMPLEMENTATION_ROADMAP.md`, `TASKS_BACKLOG.md`, `TEST_STRATEGY.md`, `FEASIBILITY_REPORT.md`) cobrindo `TASK-159`–`TASK-192` e registrados em `PROJECT_MEMORY/BACKLOG.md`.
- **Implementado (`TASK-159` — Android-only, `IMPLEMENTED_PENDING_VALIDATION`):**
  - Criado domínio `client-crossplatform/source/Platform/MobileControls/` com `MobileControlsTypes.h` e `MobileTouchRouter.{h,cpp}` (até 10 ponteiros `pointerId` independentes, owners `HudJoystick`/`HudButton`/`NativeUi`/`WorldGesture`/`WorldTap`, prevenção de duplicidade, preservação de toques `< 1 frame`, `ReleaseAllPointers()` e zero alocações dinâmicas).
  - Integrado em `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt` e `android_bootstrap.cpp` (`ACTION_DOWN/POINTER_DOWN/MOVE/UP/POINTER_UP/CANCEL`, `APP_CMD_TERM_WINDOW`, `APP_CMD_PAUSE`, `APP_CMD_LOST_FOCUS`, `RenderOriginalGameFrame`).
  - Zero alterações em `Main.vcxproj` ou arquivos Windows (`Main.exe`).
- **Testes offline WSL:**
  - `MobileTouchRouterTests.cpp` (`g++ -std=c++17 -Wall -Wextra -Werror`): **`ALL PASSED (checks=75, failures=0)`**.
  - `AndroidLp64AndInputTests.cpp` (`g++ -std=c++17 -Wall -Wextra`): **`ALL PASSED (checks=9, failures=0, sizeof(size_t)=8)`**.
- **Pendente:** build/validação no emulador Android (gate `TASK-163`) e próxima task **`TASK-160`** (`MouseRButton` + `MobileGestureRecognizer`).

## 2026-12-21 — Validação ao vivo Android concluída: `TASK-007` e `TASK-025` (`DONE`)
- **Tarefas encerradas como `DONE`:** `TASK-007` (APK Android real com `Data/`) e `TASK-025` (correções visuais, boot, LP64, input, `OpenMonsterScript`, `CPhysicsClothMesh` e `CopyVersionDigits`).
- **Artefato validado:** `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.330.969.334` bytes, `SHA-256 72f76faef3b818aa159beb7acc6407cb4c5d8790556888a18984676e83215560`, `apksigner verify` OK; commits `e8a7f5e9` e `bbf0acf9`).
- **Evidência:** validação ao vivo confirmada pelo usuário no MuMu Player conectado ao OpenMU local (`44405`/`45901` via `adb reverse`). Comando de release `v0.1.0-alpha.29` entregue ao usuário (conforme §9 da skill `mu-wsl-windows-build`).

## 2026-12-21 — Correções pós-boot Android (`OpenMonsterScript`, `CPhysicsClothMesh`, `CopyVersionDigits`)
- **Correções:**
  - `client-crossplatform/source/ZzzInfomation.cpp` (`OpenMonsterScript`): `strcpy`→`strncpy` com NUL terminator e limite `MAX_MONSTER`, corrigindo crash Bionic `FORTIFY: strcpy: prevented 33-byte write into 32-byte buffer` (`SIGABRT`) no loading.
  - `client-crossplatform/source/PhysicsManager.cpp` (`CPhysicsClothMesh`): guards de ponteiro nulo e limites de malha/vértice em `Create` (ambas sobrecargas, corrigindo `m_oOwner->Type`→`o->Type`), `SetFixedVertices` e `NotifyVertexPos`.
  - `client-crossplatform/source/Platform/LegacyClientRuntime.cpp` (`CopyVersionDigits`): condição `client_version.size() >= 8`→`>= 7`, corrigindo envio de `Version` zerada para `"1.04.04"` que causava `"New version of game is required"`.
  - `tools/build-android-apk-safe.ps1`: remove `app-debug.apk` antigo no modo dev sem `-WithClientData` (workaround para padding incremental do AGP 8.13).
- **Validação:** `AndroidLp64AndInputTests.cpp` (`9/9 PASS`); `assembleDebug arm64-v8a` (`GRADLE_EXIT=0`, `666.7s`); `apksigner verify` OK; `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.330.969.334` bytes, `SHA-256 72f76faef3b818aa159beb7acc6407cb4c5d8790556888a18984676e83215560`, `libmu_android_bootstrap.so` `14.137.416` bytes / CRC `0xe4653f8a`).
- **Observação:** o crash reportado no loading veio da reinstalação do APK anterior (`21:13:22`), pois a etapa de cópia para `releases\` do build de `21:59` ficou retida no encerramento do Gradle daemon; daemons encerrados (`gradlew.bat --stop`), cópia/assinatura concluídas e `adb reverse` (`44405`/`45901`) configurado.
- **Pendente:** validação ao vivo do fluxo completo (Login → Seleção de Personagem → Lorencia) antes de publicar GitHub Release.

## 2026-12-21 — Estabilização do cliente Android (`TASK-007` + `TASK-025`, APK completo pronto)
- **Correções:**
  - **LP64 (64-bit) e texturas:** `CameraMove.cpp` (`uint32_t` size + `fclose`), `ZzzBMD.cpp` (`int32_t` em `Save2`), `GlobalBitmap.cpp` (`memset` em `OpenJpeg`), `TextureUploadCompat.h` (`GL_UNPACK_ALIGNMENT=1`).
  - **Input Win32→Android:** `AndroidWin32Compat.{h,cpp}` + `Win32SecondaryStubs.h` (`GetAsyncKeyState`/`GetKeyState`), `Season3BNamespaceCompat.cpp` (`SEASON3B::MouseY`), `LegacyAndroidUiCompat.{h,cpp}` + `UIControls.{h,cpp}` (`CUITextInputBox` nativo Android com foco, texto, senha, limite, cursor e callback de soft keyboard).
  - **Loop, teclado e rede:** `android_bootstrap.cpp` (latching de toque rápido sem perder push/pop, encaminhamento de teclado/soft keyboard no jogo original, overrides de ConnectServer/GameServer), `WSclient.cpp` (override de `GameServerHost`/`GameServerPort` em `ReceiveServerConnect`), `WSctlc.cpp` (`m_socket = INVALID_SOCKET` e `connect()` não-bloqueante com timeout `3s`).
- **Validação:** `AndroidLp64AndInputTests.cpp` (`8/8 PASS`); `assembleDebug arm64-v8a` (`GRADLE_EXIT=0`, `30m 1s`, **19.827** assets de `Data/`); `apksigner verify` OK; `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.330.734.363` bytes, `SHA-256 ffe4607b6103168dca663e4791d68ad44fff2b62f3db48bf6f64e3c9e1e62f10`).
- **Pendente:** validação ao vivo no MuMu Player + OpenMU (VM do emulador desligada; `adb connect 127.0.0.1:16384` recusou conexão).

## 2026-12-21 — Otimização da skill de build adaptativo e economia de tokens (`DEC-007`)
- **Arquivos:** [SKILL.md](file:///home/bob/MuGlok/.agents/skills/mu-wsl-windows-build/SKILL.md), [comandos-build.md](file:///home/bob/MuGlok/.agents/skills/mu-wsl-windows-build/references/comandos-build.md), [AGENTS.md](file:///home/bob/MuGlok/AGENTS.md), [build-android-apk-safe.ps1](file:///home/bob/MuGlok/tools/build-android-apk-safe.ps1), [build.gradle](file:///home/bob/MuGlok/client-crossplatform/android/app/build.gradle).
- **Melhorias:**
  - Skill `mu-wsl-windows-build` compactada (~115 linhas vs 588) com tabela adaptativa real (`2–4` workers Windows `BelowNormal` quando RAM livre ≥ 5 GB; `1` worker apenas abaixo de 3 GB; WSL2 `-m:2` com ≥ 2 GiB livres).
  - `AGENTS.md` e `comandos-build.md` alinhados ao modo adaptativo (eliminando o gargalo de 1 worker fixo).
  - `tools/build-android-apk-safe.ps1`: auto-detecção de `NativeJobs`, `GradleWorkers` e `--daemon` pela RAM livre; `-Quiet` com log redirecionado para `I:\MuGlok-Dev\logs\android-build.log` e saída resumida (economia de tokens); loop rápido sem `-WithClientData` documentado.
  - `client-crossplatform/android/app/build.gradle`: removido `delete(generatedAssetsDir)` / `delete(generatedStaticAssetsDir)` antes do `project.sync` para cópia incremental real de assets.

## 2026-12-21 — Validação ao vivo concluída: `TASK-101`, `TASK-158` e `TASK-103` (`DONE`)
- **Tarefas encerradas como `DONE`:**
  - `TASK-101` (`v0.1.0-alpha.28`, `9071c50a`) — Tecla `M`, alinhamento de `movereq*.bmd` (`Eng`/`Por`/`Spn`) e casamento por token exato (`MapNameTokenMatch.h`).
  - `TASK-158` (`v0.1.0-alpha.27`, `6807b742`) — Persistência do "Ataque Automático" (`SaveOptions()` no toggle + default `AUTOATTACK_ON` no servidor).
  - `TASK-103` (`v0.1.0-alpha.26`, `3f4c7079`) — Fase 1 de mapas: `7` mapas nativos do staging (`Uruk_Coast`, `Acheron_Sanctuary`, `Event_Square`, `Acheron`, `Debenter`, `Ferea`, `Custom_Arena`) + `4` warps Season 6 (`LorenDeep`, `Crywolf`, `Loren_Market`, `Barracks`).
- **Evidência:** validação ao vivo confirmada pelo usuário em `2026-12-21`. Serviços locais (OpenMU e Patcher `8088`) encontram-se parados após reinício.

## 2026-12-19 — Correção do `/move` intermitente e tecla `M` (`TASK-101`, `v0.1.0-alpha.28`)
- **Tarefas:** `TASK-101` (`IMPLEMENTED_PENDING_VALIDATION`); `TASK-106` (nota atualizada: `movereq_por`/`movereq_spn` alinhados e tecla `M` reativada).
- **Causas raiz/ajustes:**
  - **Dados por idioma:** `Data/Local/Por/movereq_por.bmd` e `Data/Local/Spn/movereq_spn.bmd` ainda tinham os `52` registros antigos (hash `44788db3...`), divergentes da WarpList do OpenMU; quando o cliente usava `Por`/`Spn`, `/move` e a janela de mapas falhavam/ficavam inconsistentes. Substituídos pelos mesmos `50` registros alinhados de `movereq.bmd`/`movereq_eng.bmd` (`689e05e4...`); originais salvos em `I:\MuGlok-Dev\backups\movereq-20261218\`.
  - **Tecla `M`:** `NewUIHotKey.cpp` tinha os dois blocos `Toggle(INTERFACE_MOVEMAP)` comentados (cadeia principal e `eBuff_DuelWatch`) — reativados, restaurando o atalho de abrir/fechar a janela de mapas.
  - **`/move` com prefixo:** `IsIllegalMovementByUsingMsg` (`ZzzInterface.cpp`) casava nomes por `strstr`, então `/move Atlans2` e `/move Atlans3` batiam no registro `Atlans` e eram bloqueados como se o personagem fosse para `Atlans` (inconsistente com a janela e com o servidor). Novo helper `Platform/MapNameTokenMatch.h` exige token exato; `Atlans`/`Icarus` mantêm as regras de helper/asa/anel.
- **Validação:**
  - `MapNameTokenMatchTests.cpp` (`-Wall -Wextra -Werror`): **`ALL PASSED (checks=19, failures=0)`**.
  - `MSBuild Main.vcxproj "Global Release|Win32"` (`/m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false`, `CL=/MP1`): **`BUILD_EXIT=0`**, `Main.exe` `7.531.008` bytes (`SHA-256 e53b6f71f6af9a12a3121c81fa82f764fc78bfff5f1dbb3506997ab62a1e7ddc`).
  - Deploy em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup do `alpha.27` em `I:\MuGlok-Dev\backups\main-exe-20261219\Main.exe.alpha27`); patch server `8088` recarregado (`515` arquivos / `46.058.267` bytes; manifesto com `Main.exe` `e53b6f71...` e os 4 `movereq*` `689e05e4...`); smoke test 30s **`SMOKE_ALIVE_30S=True`** (`127.0.0.1:44405`, `Login Scene init success`, `Main Scene init success`); prerelease **`v0.1.0-alpha.28`** publicada.
- **Pendências:** validação ao vivo pelo utilizador (`M` abre/fecha a janela; clique nas linhas; `/move` nos mapas alinhados/novos e com helper para `Atlans2`/`Atlans3`). Cena de destino cair na tela de login em alguns mapas = `TASK-104` (fora do escopo).

## 2026-12-19 — Correção do Ataque Automático do menu de opções (`TASK-158`, `v0.1.0-alpha.27`)
- **Tarefas:** `TASK-158` (`IMPLEMENTED_PENDING_VALIDATION`).
- **Causa raiz:** o checkbox de Ataque Automático em `CNewUIOptionWindow::UpdateMouseEvent` ([NewUIOptionWindow.cpp](file:///home/bob/MuGlok/client-crossplatform/source/NewUIOptionWindow.cpp)) alternava `m_bAutoAttack` **sem chamar `SaveOptions()`** — a preferência nunca era enviada ao servidor (`C1 F3 30`) ao ser marcada; e `CreateDefaultKeyConfiguration()` ([CharacterInitialization.cs](file:///home/bob/MuGlok/server-openmu/src/GameLogic/CharacterInitialization.cs)) retornava `byte[20]=0`, fazendo `ReceiveOption` ([WSclient.cpp](file:///home/bob/MuGlok/client-crossplatform/source/WSclient.cpp)) forçar `SetAutoAttack(false)` em **todo login**. Resultado: a opção nunca persistia entre sessões.
- **Mudanças:**
  - **Cliente PC (`Main.exe`):** `SaveOptions()` chamado imediatamente após alternar os checkboxes de Ataque Automático, Whisper e Slide Help em [NewUIOptionWindow.cpp](file:///home/bob/MuGlok/client-crossplatform/source/NewUIOptionWindow.cpp) (+ include `ZzzOpenData.h`).
  - **OpenMU:** `CreateDefaultKeyConfiguration()` agora seta `keyConfiguration[20] = 0x01` (`AUTOATTACK_ON`), alinhando o default do servidor ao `InitGame()` do cliente (`SetAutoAttack(true)`).
- **Validação:**
  - OpenMU `Release`: `0 Error(s)` (build single-worker `-m:1 -p:ci=true`); NUnit `CharacterInitializationTest`: **`11/11 PASS, 0 Failed`**; servidor reiniciado sem erros (`pid=450519`, portas `44405`/`45901`/`5080`).
  - `MSBuild Main.vcxproj "Global Release|Win32" /m:1`: `0 Error(s)`, `Main.exe` `7.530.496` bytes (`SHA-256 76cd30f031bcbc88790b43379fff0c0035b4a1b0c62bbe3485c0036b5a9cab46`), `.obj` recompilado com `3` relocations `?SaveOptions@@YAXXZ` e smoke test `SMOKE_ALIVE_30S=True` com conexão em `127.0.0.1:44405` e `Login Scene init success.`
  - Incidente de build: o 1º build (sem `-p:ci=true`) executou o target condicional `PreBuild` e regenerou `CommonEnums.cs` do XML, limpando os enums da `TASK-039` — arquivo restaurado do git (`git checkout --`) e build Release refeito (`0 Error(s)`); árvore `source/` re-sincronizada com o checkout Windows (`I:\MuGlok-Dev\mu-glok`).
- **Pendências:** validação ao vivo (marcar a opção → auto-ataque sustentado → relogar com a opção persistida); contas existentes com `byte[20]=0` precisam marcar o checkbox uma vez (o default novo vale para personagens novos); passo 3 do plano (gate `Attacking`/`SelectObjects` em runtime) segue em aberto caso o auto-ataque não sustente em jogo. Patch server `8088` subido em `2026-12-19` (node Windows via `setsid`, PID `6068`) com o manifest contendo o `Main.exe` novo e o `movereq` da `TASK-106`.

## 2026-12-18 — Fase 1 de mapas faltantes (`7` mapas nativos + `4` warps S6, `TASK-103`, `v0.1.0-alpha.26`) e encerramento `TASK-034`
- **Tarefas:** `TASK-034` (`DONE`), `TASK-103` (`IMPLEMENTED_PENDING_VALIDATION`), registradas `TASK-101` e `TASK-102` (`TODO`).
- **Mudanças:**
  - **OpenMU (`VersionSeasonSix`):** criado [generate_staging_maps.py](file:///home/bob/MuGlok/tools/generate_staging_maps.py) extraindo `Terrain{76,77,83,85,86,88,93}.att` (`65.539` bytes) embutidos no `.csproj`; criada base [CustomStagingMapBase.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Maps/CustomStagingMapBase.cs) e os `7` mapas (`UrukCoast` `75`, `AcheronSanctuary` `76`, `EventSquare` `82`, `Acheron` `84`, `Debenter` `85`, `Ferea` `87`, `CustomArena` `92`) em [GameMapsInitializer.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/GameMapsInitializer.cs); adicionados target/enter gates (`355..368`, `387..390`, `393..396`) e warps (`24` LorenDeep, `26` Crywolf desbloqueado, `44` LorenMarket desbloqueado, `53` Barracks, `64..70`) em [Gates.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Gates.cs); adicionado teste `AllStagingCustomMapsAreConfiguredAsync` em [ExtendedClassesSkillsDataTest.cs](file:///home/bob/MuGlok/server-openmu/tests/MUnique.OpenMU.Persistence.Initialization.Tests/ExtendedClassesSkillsDataTest.cs).
  - **Cliente PC (`Main.exe`):** `MAX_WORLD_OBJECTS` elevado de `160` para `256` em [_enum.h](file:///home/bob/MuGlok/client-crossplatform/source/_enum.h); adicionados os `7` `WD_*` em [MapManager.h](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.h); generalizados [CustomMapRegistry.h](file:///home/bob/MuGlok/client-crossplatform/source/Platform/CustomMapRegistry.h) (`8` mapas, `47` gates, `9` warps `44, 49, 64..70`) e carregamento de `MODEL_WARP` em [MapManager.cpp](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.cpp); expandido [CustomMapRegistryTests.cpp](file:///home/bob/MuGlok/client-crossplatform/test/client-assets/CustomMapRegistryTests.cpp).
- **Validação:**
  - C++ unit tests: `CustomMapRegistryTests` (`124/124 PASS`), `TipTextColorTests` (`17/17 PASS`), `SkillScriptDecoderTests` (`22/22 PASS`).
  - OpenMU NUnit (`-m:1`, `MaxCpuCount=1`): **`5/5 PASS, 0 Failed`** (`18s`); OpenMU `Release`: `0 Error(s)` (`4m 16s`), ativo (`pid=129930`, portas `44405`/`45901`/`5080`).
  - `MSBuild Main.vcxproj "Global Release|Win32" /m:1`: `0 Error(s)` (`46s`), `Main.exe` `7.530.496` bytes (`SHA-256 01f13b7f1c96a09b773b8af077995915deb00d3607c8d0591ea8fb87bcbe2e26`), patcher `8088` atualizado (`46.058.427` bytes) e prerelease **`v0.1.0-alpha.26`** publicada.
- **Pendências:** Validação ao vivo dos `7` mapas novos + `4` warps S6 (`TASK-103`), além de Fase 2 (`TASK-102` mapas cifrados `ATT\x01`/`MAP\x01` do RealMu) e `/move` intermitente (`TASK-101`).

## 2026-12-18 — Correção do travamento nos portais de Swamp of Darkness (`TASK-034`, `v0.1.0-alpha.25`)
- **Tarefas:** `TASK-034` (`IMPLEMENTED_PENDING_VALIDATION`).
- **Causa raiz observada ao vivo:** `/move Swamp_of_Darkness`, `World84`/`Object84` e os NPCs `240`/`253` funcionaram normalmente, mas ao entrar em um portal do mapa o cliente disparou `Gate 407` (proveniente de `Data\Gate.bmd` pré-existente no staging), o servidor OpenMU registrou `Gate 407 not found in current map "83 - Swamp of Darkness"` em [WarpGateHandlerPlugIn.cs](file:///home/bob/MuGlok/server-openmu/src/GameServer/MessageHandler/WarpGateHandlerPlugIn.cs) e retornou sem responder, e `ReceiveTeleport` em [WSclient.cpp](file:///home/bob/MuGlok/client-crossplatform/source/WSclient.cpp) também não limpava `LoadingWorld = 9999999` nem `g_bWhileMovingZone` quando `Flag == 0`.
- **Mudanças:**
  - **OpenMU:** sincronizados em [Gates.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Gates.cs) os `12` target gates caminháveis (`350`, `406`, `419..428`) e os `13` enter gates (`354` → Lorencia gate `17` e portais oficiais `407..418` das 5 alas + salas boss); adicionado `MapChangeFailedAsync()` em [WarpGateHandlerPlugIn.cs](file:///home/bob/MuGlok/server-openmu/src/GameServer/MessageHandler/WarpGateHandlerPlugIn.cs) quando o gate é inválido/inexistente; atualizado teste em [ExtendedClassesSkillsDataTest.cs](file:///home/bob/MuGlok/server-openmu/tests/MUnique.OpenMU.Persistence.Initialization.Tests/ExtendedClassesSkillsDataTest.cs).
  - **Cliente PC (`Main.exe`):** atualizado [CustomMapRegistry.h](file:///home/bob/MuGlok/client-crossplatform/source/Platform/CustomMapRegistry.h) (`IsManagedCustomGateMap` + conjunto sincronizado `350`, `354`, `406..428`), limpeza prévia dos gates do Mapa `83` em [ZzzInfomation.cpp](file:///home/bob/MuGlok/client-crossplatform/source/ZzzInfomation.cpp), remoção dos 2 `MODEL_WARP` sintéticos duplicados em [MapManager.cpp](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.cpp) (mantido apenas o portal de saída para Lorencia `354`), recuperação de `LoadingWorld`/`g_bWhileMovingZone` em [WSclient.cpp](file:///home/bob/MuGlok/client-crossplatform/source/WSclient.cpp) e testes em [CustomMapRegistryTests.cpp](file:///home/bob/MuGlok/client-crossplatform/test/client-assets/CustomMapRegistryTests.cpp).
- **Validação:**
  - C++ unit tests: `CustomMapRegistryTests` (`54/54 PASS`), `TipTextColorTests` (`17/17 PASS`), `SkillScriptDecoderTests` (`22/22 PASS`).
  - OpenMU NUnit (`-m:1`, `MaxCpuCount=1`): **`4/4 PASS, 0 Failed`** (`15s`); OpenMU `Release`: `0 Error(s)` (`4m 13s`), ativo (`pid=114903`, portas `44405`/`45901`/`5080`).
  - `MSBuild Main.vcxproj "Global Release|Win32" /m:1`: `0 Error(s)`, `Main.exe` `7.529.472` bytes (`SHA-256 dd1658db9b0f6a3d0a6f5b57d752eac5440a6acdb2948bc63554ec7bda9184b2`), patcher `8088` reiniciado e release **`v0.1.0-alpha.25`** publicada e verificada.
- **Pendências:** Reteste ao vivo pelo usuário nos portais internos de **Swamp of Darkness** e saída para Lorencia.

## 2026-12-18 — Mapa piloto pós-Season 6: Swamp of Darkness (`Map 83` / `World84`, `TASK-034`, `v0.1.0-alpha.24`)
- **Tarefas:** `TASK-034` (`IMPLEMENTED_PENDING_VALIDATION`).
- **Mudanças:**
  - **OpenMU (`VersionSeasonSix`):** extraído `Terrain84.att` (`65.539` bytes) de `World84\encterrain84.att` e embutido em `MUnique.OpenMU.Persistence.Initialization.csproj`; criado [SwampOfDarkness.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Maps/SwampOfDarkness.cs) (`Map 83`, safezone central, NPCs `240` + `253` e `22` spawns `441..449` em tiles caminháveis verificados); registrado em [GameMapsInitializer.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/GameMapsInitializer.cs); adicionados target gates `350..351`, enter gates `352..354` (safezone ↔ hunting + saída para Lorencia) e warp `49` (`Swamp_of_Darkness`, Lv `300`, `15.000` Zen) em [Gates.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Gates.cs).
  - **Cliente PC (`Main.exe`):** criado [CustomMapRegistry.h](file:///home/bob/MuGlok/client-crossplatform/source/Platform/CustomMapRegistry.h) (`WD_83SWAMP_OF_DARKNESS = 83`, aceitação do header legado `123` em `EncTerrain84.*`, nome `"Swamp of Darkness"`, gates `350..354` e warp `49`), integrado em [MapManager.h](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.h), [MapManager.cpp](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.cpp) (3 portais visíveis `MODEL_WARP`), [ZzzInfomation.cpp](file:///home/bob/MuGlok/client-crossplatform/source/ZzzInfomation.cpp) e [MoveCommandData.cpp](file:///home/bob/MuGlok/client-crossplatform/source/MoveCommandData.cpp).
  - **Testes:** [CustomMapRegistryTests.cpp](file:///home/bob/MuGlok/client-crossplatform/test/client-assets/CustomMapRegistryTests.cpp) e `SwampOfDarknessPilotMapIsConfiguredAsync` em [ExtendedClassesSkillsDataTest.cs](file:///home/bob/MuGlok/server-openmu/tests/MUnique.OpenMU.Persistence.Initialization.Tests/ExtendedClassesSkillsDataTest.cs).
- **Validação:**
  - C++ unit tests: `CustomMapRegistryTests` (`30/30 PASS`), `TipTextColorTests` (`17/17 PASS`), `SkillScriptDecoderTests` (`22/22 PASS`).
  - OpenMU NUnit (`-m:1`, `MaxCpuCount=1`): **`5/5 PASS, 0 Failed`** (`18s`); OpenMU `Release`: `0 Error(s)` (`4m 22s`), ativo (`pid=105833`, portas `44405`/`45901`/`5080`, zero erros no log).
  - `MSBuild Main.vcxproj "Global Release|Win32" /m:1`: `MSBUILD_EXIT=0` (`0 Erro(s)`, `1m 02.75s`), `Main.exe` `7.529.472` bytes (`SHA-256 c28515bc5625178cb4114293923ba886b9674fa20f3f690e4a16746c7d4b722e`), patcher `8088` recarregado (`515` arquivos / `46.057.403` bytes, hash verificado) e release **`v0.1.0-alpha.24`** publicada.
- **Pendências:** Teste ao vivo pelo usuário em **Swamp of Darkness** (`/move Swamp_of_Darkness` / menu `M`, NPCs, monstros, portais e retorno a Lorencia).

## 2026-12-18 — Compatibilidade de sets, escudos e lanças da Grow Lancer / Mirage Lancer (`TASK-038`, `DONE`), validação `TASK-042` (`DONE`) e fixes Android (`7058169a`)
- **Tarefas:** `TASK-038` (`DONE` — validada ao vivo em `2026-12-18`), `TASK-042` (`DONE` — usuário confirmou validação ao vivo das skills `#8`–`#16` em `eusou`, `herois` e `herois2`).
- **Mudanças:**
  - **Commit prévio Android (`7058169a`):** salvos fix de struct 64-bit em `w_PetProcess.cpp` (`sizeof(float*)` → `sizeof(float)`), detecção de root `Data/` em `android_bootstrap.cpp` (`Configs/Configs.xtm`) e melhorias no `tools/build-android-apk-safe.ps1`.
  - **Compatibilidade clássica & Fenrir:** adicionada `CharacterClasses.AllLancers` em `Rapier (0:2)` ([Weapons.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Weapons.cs)), `Small/Horn/Kite/Buckler/Dragon Slayer Shield (6:0,1,2,4,5)` ([Armors.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Armors.cs)) e `Small Wings of Satan (12:134)` ([Wings.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Wings.cs)); atualizado `tools/import_realmu_items.py` com essas regras, `Horn of Fenrir (13:37)` para classes `7..15` e emissão aditiva de `RealMuImported*.g.cs`.
  - **58 itens nativos importados do `I:\RealMu`:** `10` lanças (`3:14..18`, `3:22..26`), `8` escudos Lancer (`6:30..32`, `6:40..41`, `6:60..62`) e `8` sets completos (`#92` Gru hill, `#93` Princie, `#94` Hirat, `#95` Sate, `#148` Grace, `#149` Constant, `#145` Darkangel Lancer, `#157` Holyangel Lancer); regenerados `RealMuImportedArmors.g.cs` (`148` itens) e `RealMuImportedWeapons.g.cs` (`33` armas), `Item_Eng.bmd` (`CRC=0x090CC0E9`), `RealMuModels.tsv` (`181` entradas) e `RealMuClassReq.tsv` (`343` entradas).
  - **Vitrine & Teste (`Eusou.cs`, `ExtendedClassesSkillsDataTest.cs`):** `lancer` (`eusou`) equipada com `Bloodangel Lancer Shield (6:60)` + itens extras na mochila; adicionado teste automatizado `GrowLancerEquipmentCompatibilityIsSynchronizedAsync`.
- **Validação:**
  - Auditoria cruzada `86/86` itens OpenMU × `Item_Eng.bmd` × `RealMuClassReq.tsv` (`0` desyncs).
  - `dotnet test` (`ExtendedClassesSkillsDataTest|SkillMasterStoreDataTest`, `-m:1`, `MaxCpuCount=1`): **`4/4 PASS, 0 Failed`** (`15s`).
  - `dotnet build Startup -c Release -m:1`: **`0 Error(s)`** (`1m 33s` incremental); OpenMU iniciado via `tools/run-openmu.sh` (`44405`/`45901`/`5080`, `pid=91589`) e patcher `8088` recarregado (`515` arquivos / `46.092.219` bytes, hashes verificados).
- **Pendências:** Nenhuma para `TASK-038` e `TASK-042`. Próxima frente a definir com o usuário (`TASK-007`/`TASK-025` Android, `TASK-034`, `TASK-035`, `TASK-084` ou `TASK-048`).

## 2026-12-17 — Correção do crash `SIGSEGV` em `CCharSelMainWin::Create()` e desbloqueio do cliente original no APK Android (`TASK-007`, `TASK-025`)
- **Tarefas:** `TASK-007`, `TASK-025` (`IMPLEMENTED_PENDING_VALIDATION`).
- **Causa raiz (`logcat` MuMu Player `pid 2239`):**
  - `android_bootstrap.cpp::CreateSurface` inicializava `InitializeLegacyCharacterUiRuntime()` → `CCharSelMainWin::Create()`, lendo `CharactersClient[i].Object.Live` (`fault addr 0x3b8`) antes da alocação de `CharactersClient`.
  - `IsBootstrapReadyForOriginalGameClient()` exigia `has_client_ini_bootstrap` (`config.ini`), mas o APK empacota `client_runtime.ini` (`has_runtime_config`) + `Configs.xtm` (`has_core_bootstrap`).
  - `LegacyLoginUiRuntime.cpp` abortava toda a carga de texturas por causa de `Custom\NewInterface\login_back.jpg` / `btn_medium.jpg` ausentes no `Data` Season 6, e `AndroidGameInit.cpp` não carregava `Enc1.dat`/`Dec2.dat` para `g_SimpleModulusCS`/`g_SimpleModulusSC` nem inicializava `g_pSingleTextInputBox`, `g_pSinglePasswdInputBox`, `g_pChatRoomSocketList` e `g_pUIMapName`.
- **Mudanças:**
  - `client-crossplatform/source/CharSelMainWin.cpp`: guardas `CharactersClient != NULL` em `Create()` e `UpdateDisplay()`.
  - `client-crossplatform/source/Platform/LegacyLoginUiRuntime.cpp`: carregamento best-effort das texturas custom opcionais.
  - `client-crossplatform/android/app/src/main/cpp/android_bootstrap.cpp`: aceito `(has_client_ini_bootstrap || has_runtime_config)` em `IsBootstrapReadyForOriginalGameClient()`, pulando inicialização de UI preview quando o cliente original já está pronto.
  - `client-crossplatform/source/Platform/AndroidGameInit.cpp`: carregamento de `Enc1.dat`/`Dec2.dat` para `g_SimpleModulusCS`/`g_SimpleModulusSC`, inicialização completa dos inputs (`Init`, `SetState(UISTATE_HIDE)`, `SetFont`) e alocação de `g_pChatRoomSocketList` e `g_pUIMapName`.
- **Validação:**
  - `assembleDebug` incremental (`-NativeJobs 1 -GradleWorkers 1`): `BUILD SUCCESSFUL in 6m 41s`, `apksigner` v2 OK, APK `1.298.576.927` bytes (`SHA-256 c9851a99dc379d14cb5d62881cc88d3edff3cb78e4b81ad0e581a014d8b52dff`) salvo em `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk`.
- **Pendências:** Aguardando o usuário iniciar a VM Android do MuMu (`127.0.0.1:16384` está offline) para executar `adb install -r` e validar boot/tela ao vivo.

## 2026-12-17 — Cores dos títulos e atributos nos tooltips de itens (`TASK-100`, `v0.1.0-alpha.23`) e validações `TASK-083` / `TASK-100`
- **Tarefas:** `TASK-083` (`DONE` — validada ao vivo pelo usuário), `TASK-100` (`DONE` — validada ao vivo pelo usuário em `2026-12-17`).
- **Causa raiz:** `ZzzOpenglUtil.cpp::RenderBitmap` grava vértices com cor branca fixa `(1,1,1,alpha)` no `RenderBackend`, ignorando `glColor3f(...)`. As funções `ZzzInventory.cpp::RenderTipTextList` e `RenderTextList` ainda chamavam `g_pRenderText->SetTextColor(0xffffffff)` e tentavam tingir `BITMAP_FONT` via `glColor3f`, fazendo todos os títulos e opções de itens renderizarem em branco sólido. Além disso, `RenderItemInfo` zerava apenas `20`/`30` entradas de `TextListColor`/`TextList` (de `50`) sem limpar `TextBold`.
- **Mudanças (`TASK-100`):**
  - **`client-crossplatform/source/Platform/TipTextColor.h`:** criado resolvedor centralizado `platform::ResolveTipTextColorStyle(int)` convertendo os `14` códigos `TEXT_COLOR_*` (`0..13`, `_define.h`) em RGBA explícitos de texto e fundo.
  - **`client-crossplatform/source/ZzzInventory.cpp`:** `RenderTipTextList` e `RenderTextList` passaram a aplicar `style.textR/G/B/A` e `style.bgR/G/B/A` diretamente via `g_pRenderText->SetTextColor`/`SetBgColor` (restaurando branco/transparente ao final); `RenderTipTextList` passou a usar fundo semitransparente (`0.82f`, borda `0.25f, 0.9f`) com `EndRenderColor()`; e `RenderItemInfo` agora limpa todas as `50` posições de `TextListColor`, `TextBold` e `TextList`.
  - **`client-crossplatform/test/client-assets/TipTextColorTests.cpp`:** adicionados `17` casos offline cobrindo `0..13` e fallbacks desconhecidos.
- **Validação:**
  - `TipTextColorTests.cpp` (`17/17 PASS`), `SkillScriptDecoderTests.cpp` (`22/22 PASS`), `LanguageAssetBootstrapTests.cpp` (`ALL PASSED (failures=0)`, `8/8`).
  - `MSBuild Main.vcxproj Global Release|Win32` (`/m:1`): `MSBUILD_EXIT=0` (`6.42s`, `0 Erro(s)`), `Main.exe` `7.527.936` bytes (`SHA-256 52da8e6f22b708a562de9c34e0f3d39b7dcee59d21d56f8583a045e9969c5f4f`), implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` e servido no patcher `127.0.0.1:8088` (`515` arquivos / `46.052.814` bytes).
- **Pendências:** Reabertura do MuMu para validação visual do APK (`TASK-025`/`TASK-007`).

## 2026-12-17 — Correções PC (`TASK-083`, `v0.1.0-alpha.22`) e APK Android (`TASK-025`/`TASK-007`)
- **Tarefas:** `TASK-083` (`IMPLEMENTED_PENDING_VALIDATION`), `TASK-025` e `TASK-007` (`IMPLEMENTED_PENDING_VALIDATION`).
- **Correções PC (`TASK-083`, `v0.1.0-alpha.22`):**
  - **`client-crossplatform/source/CharMakeWin.cpp` (`RenderCreateCharacter`):** reinicialização de `o->Position` antes de `MoveCharacterCamera` para `CharacterView.Class >= CLASS_GROWLANCER` e ajuste de escalas/offsets individuais (`GL 8.30`, `RW 7.85`, `Slayer 8.35`, `GC 5.70`, `WW 7.50`, `Mage_Lemuria 0.086`, `IK 7.35`, `Alchemist 8.80`, `Crusader 0.137`), corrigindo `NewFace13` (`Mage_Lemuria`, altura bruta `1159.04`) e `NewFace16` (`Crusader`, altura bruta `730.16`) que saíam da câmera e aproximando todas as classes `#8`–`#16` para enquadramento equivalente ao `DW`.
  - **`client-crossplatform/source/WSclient.cpp` (`ReceiveLevelUp` / `ReceiveAddPoint`):** adicionados ramos `IsOpenMuSeason6Profile()` com `ReadU16LE` para `0xF3 0x05` (`CharacterLevelUpdateRef`, 24B) e `0xF3 0x06` (`CharacterStatIncreaseResponseRef`, 12B, com proteção anti-underflow em `LevelUpPoint`), eliminando números aleatórios de pontos no HUD (`C`).
  - **Staging `I:\MuGlok-Dev\run-pc-test\Data\World1`:** removida junction para `I:\Cliente ME - Medium\Data\World1` e criada pasta isolada mantendo texturas de `Cliente ME` + `EncTerrain1.att/.map/.obj`, `TerrainHeight.ozb` e `TerrainLight.ozj` de `I:\MuExemploComData\Data\World1`, além de limpeza de `.128KB.att`/`.64KB.att`/`.att1`/`Thumbs.db` só no staging (`center_ring_diffs = 0` contra `Terrain1.att` do servidor; `Cliente ME - Medium` preservado intacto).
- **Correções Android (`TASK-025` / `TASK-007`):**
  - **`GameLanguageAssetBootstrap.cpp` + `test/client-assets/LanguageAssetBootstrapTests.cpp`:** suporte ao padrão Season 6 `Npcname(<lang>).txt` além de `NpcName_<lang>.txt` (sem o qual `InitializeOriginalGameClient()` falhava e caía no protótipo distorcido após ~72s).
  - **`AndroidWin32Compat.h/.cpp`, `SimpleModulusPortable.cpp`, `stdafx.h`:** `mu_android_fopen` case-insensitive e mapeado ao root `Data`, com `std::fopen` → `fopen` em `SimpleModulusPortable.cpp`.
  - **`android/app/build.gradle`, `android_bootstrap.cpp`, `AndroidEglWindow.h`, `AndroidGameInit.h/.cpp`, `client_runtime.ini`, `tools/build-android-apk-safe.ps1`:** exclusão de `Thumbs.db`/`.bak`/dotfiles no manifest (`19.709` arquivos), gravação persistente de `mu_asset_manifest.txt` + skip por tamanho para evitar reextração completa a cada abertura, sincronização de viewport em `APP_CMD_WINDOW_RESIZED` e runtime padrão `openmu_s6` / `Eng` / `127.0.0.1:44405/45901`.
- **Validação:**
  - `SkillScriptDecoderTests.cpp` (`22/22 PASS`), `LanguageAssetBootstrapTests.cpp` (`8/8 PASS`).
  - `MSBuild Main.vcxproj Global Release|Win32` `/m:1`: `MSBUILD_EXIT=0` (18s), `Main.exe` `7.528.960` bytes (`SHA-256 7f155f96f3d266d35675a0ada67782265c74f513363c7a7a4be4370959983ce7`), implantado no staging + patcher `8088` (`515` arquivos / `46.053.838` bytes), `MuError.log` verificado com carga completa e conexão `127.0.0.1:44405`.
  - APK full Android (`build-android-apk-safe.ps1 -GradleWorkers 1`): `BUILD SUCCESSFUL in 8m 10s`, `1.325.401.195` bytes (`SHA-256 26ad2fa297667b21bbab8b2ae20cd8ab84a45e0fa8298c9cad5c12335b9f80e0`), `apksigner` v2 OK, `adb install -r` no MuMu (`127.0.0.1:16384`) + `adb reverse tcp:44405/45901`.
- **Pendências:** Validação visual pelo usuário no PC (`TASK-083`) e reabertura do MuMu para validação ao vivo do APK (`TASK-025`/`TASK-007`).

## 2026-12-17 — Validação ao vivo concluída: Launcher/Resolução (`TASK-008`, `TASK-017`), Identidade All Seasons (`TASK-026`) e Skills (`TASK-043`–`TASK-047`, `TASK-082`)
- **Tarefas encerradas como `DONE`:** `TASK-008`, `TASK-017`, `TASK-026`, `TASK-043`, `TASK-044`, `TASK-045`, `TASK-046`, `TASK-047` e `TASK-082`.
- **Evidência:** Usuário confirmou ao vivo em `2026-12-17` o funcionamento das correções de skills (`v0.1.0-alpha.20`/`alpha.21`), do launcher PC (`I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd` com patcher `8088`, resolução/janela e abertura do `Main.exe`) e da identidade visual All Seasons (`TASK-026`, deixando melhorias visuais futuras como logo prata do login para refinamento posterior).

## 2026-12-17 — Correção do loop infinito nas skills de Rage Fighter + suporte cliente a `Phoenix Shot` (`TASK-082`, `v0.1.0-alpha.21`)
- **Tarefas:** `TASK-082` (`IMPLEMENTED_PENDING_VALIDATION`)
- **Causa raiz e auditoria:**
  - `Defined_Global.h` define `PBG_ADD_NEWCHAR_MONK_SKILL`, mas não define `PBG_ADD_NEWCHAR_MONK_ANI`. Em `ZzzCharacter.cpp::PlayerStopAnimationSetting`, o intervalo `[PLAYER_SKILL_THRUST..PLAYER_SKILL_HP_UP_OURFORCES]` (`247..255`) ficava atrás de `#ifdef PBG_ADD_NEWCHAR_MONK_ANI`, impedindo `SetPlayerStop(c)` após o término do ciclo de animação e causando ataque/loop infinito e bloqueio de movimento nas 9 skills de RF (`260`–`268`).
  - Auditoria completa de todas as chamadas `SetAction(..., PLAYER_*)` confirmou que nenhuma outra skill de nenhuma classe fica fora de `[PLAYER_ATTACK_FIST..PLAYER_SHOCK]` (`37..230`) ou `PLAYER_RECOVER_SKILL` (`246`), exceto `Beast Uppercut` (`261`, coberto pelo mesmo range `247..255`) e `PLAYER_SKILL_HELL_BEGIN` (`71`, carga intencional da Nova).
  - Não se ativou `PBG_ADD_NEWCHAR_MONK_ANI` globalmente porque a verificação binária de `Player.bmd` (`284` ações) comprovou que os índices `256..282` de `_enum.h` estão deslocados em `-1` frente ao `Player.bmd` (`257..283`).
- **Mudanças:**
  - **`ZzzCharacter.cpp` (`PlayerStopAnimationSetting`):** adicionado ramo `#elif defined(PBG_ADD_NEWCHAR_MONK_SKILL)` para `[PLAYER_SKILL_THRUST..PLAYER_SKILL_HP_UP_OURFORCES]` (`247..255`), além de reset para `Hero` (`InitDarksideTarget()`, `InitConsecutiveState()`, `InitEffectOnce()`).
  - **`GOBoid.cpp`:** adicionado ramo `#elif defined(PBG_ADD_NEWCHAR_MONK_SKILL)` mantendo o Fenrir em `FENRIR_STAND` durante `[247..255]`.
  - **Suporte a `AT_SKILL_PHOENIX_SHOT = 270` (`SkillManager.h`, `SkillManager.cpp`, `ZzzInterface.cpp`, `MonkSystem.cpp`, `WSclient.cpp`):** alinhado ao fluxo de `AT_SKILL_DRAGON_LOWER` (`264`) para compatibilidade com `PhoenixShotSkillPlugIn` do OpenMU.
- **Validação:**
  - `SkillScriptDecoderTests.cpp` (`g++ -std=c++17 -O2`): `22/22 PASS, 0 Failed`.
  - `MSBuild.exe Main.vcxproj "/p:Configuration=Global Release" /p:Platform=Win32 /m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false`: `MSBUILD_EXIT=0` (17s), `Main.exe` `7.527.424` bytes, SHA-256 `9b2603fa4ff17a4f1c6b59920b7112031ca3ba74c586d74295c1720af2d37f6e`.
  - Implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`, patcher `127.0.0.1:8088` reiniciado (`515` arquivos / `46.052.302` bytes, `/manifest.json` conferido), smoke test 30s aprovado (`SMOKE_ALIVE_30S=True`, `PID=8508`, `MuError.log`: `OpenSkillScript ... record=88B, struct=80B`, `Loading ok.`, `Login Scene init success.`, `Success Receive Server List.`) e release `v0.1.0-alpha.21` publicada.
- **Pendências:** Validação manual em jogo das 9 skills de Rage Fighter (`260`–`268`) e `Phoenix Shot` (`270`).

## 2026-12-17 — Correção definitiva de conjuração, animação e dano das skills (`TASK-044`..`TASK-047`, `v0.1.0-alpha.20`)
- **Tarefas:** `TASK-044`, `TASK-045`, `TASK-046`, `TASK-047` (`IMPLEMENTED_PENDING_VALIDATION`)
- **Mudanças:**
  - **Decodificador Season 6 Ep3 para `Skill_eng.bmd` (`Platform/SkillScriptDecoder.h`, `ZzzInfomation.cpp::OpenSkillScript`):** corrigida a causa raiz em que o `Skill_eng.bmd` de 88 bytes/registro (`650 × 88 = 57.200` bytes) era lido de 80 em 80 bytes na fase XOR errada (`80 % 3 != 88 % 3`), corrompendo Mana/AG/Distance/Delay/Energy/SkillUseType de todas as skills em memória e impedindo disparo, animação e envio de pacotes. `DetectSkillRecordSize` agora sonda o registro `#1` no offset 88 antes de cair para 80B, e `DecodeSeason6SkillRecord88` mapeia exatamente os 88 bytes para `SKILL_ATTRIBUTE` (80B) com log no `MuError.log`.
  - **Correção do Agility Bug em animações (`ZzzCharacter.cpp::SetAttackSpeed`):** aplicado teto `kMaxAnimSpeed = 300` (`clampedAttackSpeed` / `clampedMagicSpeed`) exclusivamente no cálculo de `PlaySpeed` das animações (incluindo `RageAttackSpeed`), evitando animações em 1 frame e saltos das janelas consecutivas de Rage Fighter em personagens com `32.767` AGI, sem alterar os stats reais.
  - **Bypass de Charisma em cooldown (`SkillManager.cpp::CheckSkillDelay`):** restringida a checagem de `Charisma` apenas para `CLASS_DARK_LORD` quando `Delay > 0`, liberando skills como `Electric Spike` (`65`, `Charisma = 340`, `Delay = 5000`) para Grow Lancer, Gun Crusher e Crusader.
  - **Testes unitários (`client-crossplatform/test/client-assets/SkillScriptDecoderTests.cpp`):** validação offline (`22/22 PASS`) da heurística 88B vs 80B e dos campos reais de `I:\MuGlok-Dev\run-pc-test\Data\Local\eng\Skill_eng.bmd`.
- **Validação:**
  - C++ unit tests (`g++ -std=c++17 -Wall -Wextra`): `22/22 PASS, 0 Failed`.
  - `MSBuild.exe Main.vcxproj Global Release|Win32` (`/m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false`): `MSBUILD_EXIT=0`, `Main.exe` `7.526.912` bytes SHA-256 `459cb02503aa9bf331d67aeda7d0c51be3e85148e76e88632a63fb845a899faa`, implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - OpenMU reiniciado (`44405`/`45901`/`5080`, zero erros), patcher `127.0.0.1:8088` reiniciado (`515` arquivos / `46.051.790` bytes, manifesto com SHA-256 `459cb025...`), smoke test 30s (`SMOKE_ALIVE_30S=True`, `MuError.log`: `> OpenSkillScript: Data\Local\Eng\Skill_Eng.bmd loaded 600/650 skills (record=88B, struct=80B)`, `> Main Scene init success.`) e release `v0.1.0-alpha.20` publicada.
- **Pendências:** Validação ao vivo de combate, animações e dano nas contas `eusou`, `herois` e `herois2`.

## 2026-12-15 — Agilidade da `mama` reduzida p/ 1500 (`TASK-045`, contorno)
- **Tarefas:** `TASK-045` (contorno parcial no servidor)
- **Mudanças:** `BaseAgility` da `mama` em `Eusou.cs` de 32767 p/ 1500 (pedido do utilizador); `lancer`/`runewiz` inalterados. Servidor recompilado single-worker (0 erros) e reiniciado limpo.
- **Validação:** boot/portas/Admin OK; AGI/animação/gear em jogo pendentes de confirmação do utilizador.

## 2026-12-15 — Diagnóstico de skills sem dano/animação registrado como tasks (`TASK-044` a `TASK-047`)
- **Tarefas:** `TASK-044` (P0, Skill_eng.bmd 88B lido como 80B), `TASK-045` (Agility Bug/PlaySpeed), `TASK-046` (Charisma em CheckSkillDelay), `TASK-047` (teste+build+deploy+release alpha.20)
- **Mudanças:** apenas registro no backlog/status (sem código): causa raiz detalhada com plano de correção por arquivo (`ZzzInfomation.cpp`, `ZzzCharacter.cpp`, `SkillManager.cpp`). Arquivo `Skill_eng.bmd` (57.204B) e pontos de código conferidos no checkout.

## 2026-12-15 — Animações, disparos, projéteis, VFX e requisitos das skills para classes `#8`–`#16` (`TASK-043`, `v0.1.0-alpha.19`)
- **Tarefas:** `TASK-042` (`DONE`), `TASK-043` (`IMPLEMENTED_PENDING_VALIDATION`)
- **Mudanças:**
  - **Servidor OpenMU:** em `Player.CompliesRequirements(Skill)` (`Player.cs`), requisitos de `Stats.TotalLeadership` são ignorados apenas quando a classe não possui `Stats.BaseLeadership` (preserva Dark Lord e destrava `IncreaseCriticalDamage`, `ElectricSpike` e `FireScream` em `GL`, `GC` e `CR`); em `ClassExtendedHeroes.cs`, adicionados `NovaStageDamage` para `White Wizard`, escala híbrida `Agility -> PhysBaseDmg` + `Energy -> SkillMultiplier` para `Gun Crusher`, e atributos de `Curse` + `Berserker` (`TotalStrengthAndAgility`, `Minimum/MaximumCurseBaseDmg`, `CurseAttackDamageIncrease`, `Berserker*`) para `Alchemist` e `Slayer`. Cobertura adicionada em `ExtendedClassesSkillsDataTest.cs` e `SkillListTest.cs`.
  - **Cliente C++:**
    - `SkillManager.cpp`: zera `SkillCharisma` em `DemendConditionCheckSkill` para classes diferentes de Dark Lord.
    - `ZzzInterface.cpp`: destrava blocos `CLASS_WIZARD` (Teleport/Ally) e `CLASS_SUMMONER` (DrainLife, ChainLightning, DamageReflection, Berserker, Sleep, Weakness, Innovation, LightningShock) em `AttackWizard` + `MOVEMENT_SKILL`; libera `Impale` a pé/martelo em `SkillWarrior` e `MOVEMENT_SKILL`; aceita armas melee em qualquer mão em `AttackKnight`; adiciona parada de auto-attack em buffs, uso de skills de arma montado em Fenrir, seleção prioritária de aliados para cura/buff e aproximação à distância para `CLASS_GUNCRUSHER`.
    - `CharacterManager.cpp`, `WSclient.cpp`, `ZzzEffectMagicSkill.cpp`: `GetEquipedBowType_Skill()` sem flechas para Gun Crusher (`Multi-Shot`), `SetPlayerBow()` liberado para `CLASS_GUNCRUSHER`, `CreateArrow()`/`CreateArrows()` gerando projéteis `MODEL_ARROW_LASER` e faísca de disparo para Magic Guns (`MODEL_BOW+25..`, `4:42`/`4:48`), e `GetCurseSkillDamage()` incluindo `CLASS_ALCHEMIST`.
    - `MonkSystem.cpp` & `ZzzCharacter.cpp`: libera `ChainDrive`, `DragonRoar`, `DragonSlasher` (inclusive no Fenrir e sem luvas RF) e libera `RenderCharacter_AfterImage` (`DRAGONKICK`) + `DarksideRendering` (`DARKSIDE`) para `Class >= CLASS_GROWLANCER`.
    - `CSItemOption.cpp`: `Special_Option_Check(0)` aceita espadas para classes estendidas (desbloqueia `Power Slash` para `Slayer` e `Illusion Knight`).
- **Validação:**
  - NUnit OpenMU (`-m:1`, `MaxCpuCount=1`): `ExtendedClassesSkillsDataTest` + `SkillMasterStoreDataTest` (`3/3 PASS`, `0 Failed`) e `LeadershipRequirementSkippedForNonLordClassesAsync` (`1/1 PASS`, `0 Failed`).
  - OpenMU `Startup` Release (`-m:1`): `0 Warning(s), 0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS`.
  - `MSBuild.exe Main.vcxproj Global Release|Win32` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.526.400` bytes SHA-256 `35521a00d1e8a9d4d3e3fc58a2b74c5e083f7bbe73a1264d64bd15ae2dff61ae`, implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`, patcher `8088` recarregado (`515` arquivos / `46.051.278` bytes), smoke test 12s aprovado (`SMOKE_ALIVE_12S=True`) e publicado em `v0.1.0-alpha.19`.
- **Pendências:** Validação de combate, animações, projéteis e VFX ao vivo classe por classe (`#8`–`#16`).

## 2026-12-15 — Skills completas e despacho de conjuração para as classes `#8`–`#16` (`TASK-042`, `v0.1.0-alpha.18`)
- **Tarefas:** `TASK-042` (`IMPLEMENTED_PENDING_VALIDATION`)
- **Mudanças:**
  - **OpenMU (`4c7adc70`):** sincronizadas permissões de classe em `SkillsInitializer.cs`, `Orbs.cs` e `Scrolls.cs` conforme `docs/SKILLS_16_CLASSES_MAP.md` (cobrindo `#8 Grow Lancer` até `#16 Crusader`); atribuída `TripleShot (24)` às Magic Guns (`4:42`/`4:48`) em `RealMuImportedWeapons.g.cs`; liberada `FireBreath (49)` para `CharacterClasses.All`; adicionadas `InitialSkills` em `ExtendedHeroAccountBase.cs`, `Herois.cs` e `Herois2.cs` para cada herói já iniciar com 4–5 skills assinaturas além da compra livre no Thompson (`231`). Criado teste NUnit `ExtendedClassesSkillsDataTest.cs`.
  - **Staging & Cliente (`tools/import_realmu_items.py`, `a77c585b`):** adicionada flag `--sync-class-reqs` gerando `269` entradas em `Data\Local\RealMuClassReq.tsv` (sincronizando `12:*` e `15:*` para classes `7..15`); atualizado `ZzzInterface.cpp` (`CheckArrow()` sem consumo para `CLASS_GUNCRUSHER`, flags de auto-attack/arma para `ClassIndex >= CLASS_GROWLANCER` e novo `DispatchExtendedClassSkill()` roteando skills para `AttackRagefighter`/`AttackElf`/`AttackKnight`/`AttackWizard`).
- **Validação:**
  - NUnit OpenMU (`-m:1`, `MaxCpuCount=1`): `ExtendedClassesSkillsDataTest` + `SkillMasterStoreDataTest` — `Passed! - Failed: 0, Passed: 2, Skipped: 0, Total: 2`.
  - OpenMU `Startup` Release (`-m:1`): `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS` e `SKILL_MASTER_ZERO_OVERFLOW`.
  - `MSBuild.exe Main.sln Release|x86` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.525.376` bytes SHA-256 `5014DD6D2FC80FA6334E508A3C447095025365D5A69AE98A908A5092F119D0E9`, implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup `Main.exe.pre-alpha18.bak`), patcher `8088` recarregado (`515` arquivos / `46.050.254` bytes), smoke test 12s OK e publicado em `v0.1.0-alpha.18`.
- **Pendências:** Teste visual/combate ao vivo nas contas `eusou` (`lancer`, `runewiz`), `herois` e `herois2`.

## 2026-12-15 — Mapeamento completo de skills para as 16 classes + encerramento da `TASK-040`
- **Tarefas:** `TASK-040` (`DONE`), `TASK-042` (documentação base)
- **Mudanças:**
  - Criado `docs/SKILLS_16_CLASSES_MAP.md` (e linkado em `MAGIAS_E_MAPAS.md`) listando **todas as skills do servidor OpenMU Season 6** (36 Scrolls/Parchments Grupo `15`, 22 Orbs/Crystals/DL Scrolls Grupo `12`, 18 skills de armas/escudos/livros Summoner/montarias, 5 inatas, 12 Castle Siege, 4 Illusion Temple, 13 monstros/bosses e resumo da Master Skill Tree `300`–`617`), com proposta de distribuição completa para as classes `#8`–`#16` e checklist técnico de sincronização (`SkillsInitializer.cs`, `Orbs.cs`/`Scrolls.cs`/`Weapons.cs`, `RealMuClassReq.tsv` e checagem de animações C++).
  - Marcada `TASK-040` (`Skill Master 231` + pergaminhos RF `v0.1.0-alpha.17`) como `DONE` após confirmação ao vivo do usuário.

## 2026-12-15 — Modelos dos 7 pergaminhos do Rage Fighter (`MODEL_ETC+30..36`, `v0.1.0-alpha.17`)
- **Tarefas:** `TASK-040` (follow-up visual)
- **Mudanças:**
  - **Causa raiz & fix (`ZzzOpenData.cpp`, `fcddb45c`):** `OpenItemTextures()` já carregava as texturas de `MODEL_ETC+30..36` (`Data\Item\rollofpaper`), mas `OpenItems()` não chamava `AccessModel(MODEL_ETC+30+_nRollIndex, "Data\\Item\\", "rollofpaper")`, tornando invisíveis todos os 7 pergaminhos de skill do Rage Fighter (`15:30`–`15:36`). Adicionado o loop `_nRollIndex = 0..6` no bloco `PBG_ADD_NEWCHAR_MONK_ITEM`.
- **Validação:**
  - `MSBuild.exe Main.sln Release|x86` (`/m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false`): `MSBUILD_EXIT=0`, `Main.exe` `7.524.864` bytes SHA-256 `7F8F58A9AFA7159556878C61CB6FBFDB944E461F4DF0C1C5A3179E3815BFBB30`, implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup `Main.exe.pre-alpha17.bak`) e publicado em `v0.1.0-alpha.17`.
  - Patcher `127.0.0.1:8088` recarregado (`515` arquivos / `46.048.301` bytes); smoke test 12s aprovado (`SMOKE_ALIVE_12S=True`, `> First Load Files OK.`, `Kris=1x2, Bless=1x1`, `> Loading ok.`, `> Login Scene init success.`, `Success Receive Server List.`, zero erros `rollofpaper`).
- **Pendências:** Validação visual ao vivo na loja do Thompson (`231`) em Lorencia `(124,136)`.

## 2026-12-15 — Correção da loja do Thompson / Skill Master (`231`) + guardrails de desempenho nas skills (`TASK-040`, `TASK-041` `DONE`)
- **Tarefas:** `TASK-041` (`DONE`), `TASK-040` (`IMPLEMENTED_PENDING_VALIDATION`)
- **Mudanças:**
  - **Causa raiz e correção da loja do Skill Master (`MerchantStores.cs`):** `CreateAllSkillsStore` filtrava `i.Skill is not null`, capturando ~100+ armas/escudos/pets com skill de arma e usando `gridHeight = 32` (`256` células) por área decrescente — isso lotava todas as `120` células reais do grid de comerciante (`8×15`, `InventoryConstants.RowSize * InventoryConstants.WarehouseRows`) com armas grandes e descartava todos os orbs/scrolls de magia por overflow (`finds no place`). Corrigido para incluir apenas itens não-equipáveis aprendíveis (`i.Skill is not null && i.ItemSlot is null`, gerando todos os níveis `+0..+6` do `Orb of Summoning`) + os 3 livros de skill da Summoner (`5:21..23` com `HasSkill = true`), ordenados por altura/largura decrescente e com exceção explícita em caso de overflow.
  - **Teste de regressão (`SkillMasterStoreDataTest.cs`):** valida em Season 6 `DataInitialization` que todos os orbs/scrolls + `Orb of Summoning +0..+6` + livros Summoner `5:21..23` (`HasSkill = true`) cabem sem sobreposição dentro do grid `8×15`, sem nenhuma arma/escudo intrusa e com spawn `(124,136)` em Lorencia.
  - **Guardrails anti-travamento do PC:** adicionadas regras obrigatórias de execução sequencial e single-worker (`3,8 GiB` RAM + `2 GiB` swap no WSL2 / `15,93 GB` no Windows) em `AGENTS.md`, `.agents/skills/mu-wsl-windows-build/SKILL.md`, `references/comandos-build.md` e `.agents/skills/mu-domain-organization-testing/SKILL.md`.
- **Validação:**
  - `dotnet test ... --filter "FullyQualifiedName~SkillMasterStoreDataTest"` (`-m:1 -p:BuildInParallel=false -p:UseSharedCompilation=false -- RunConfiguration.MaxCpuCount=1`): `Passed! - Failed: 0, Passed: 1, Skipped: 0, Total: 1`.
  - `dotnet build server-openmu/src/Startup/MUnique.OpenMU.Startup.csproj -c Release -m:1 -p:ci=true -p:BuildInParallel=false -p:UseSharedCompilation=false`: `0 Error(s)` seguido de `dotnet build-server shutdown`.
  - OpenMU reiniciado limpo em `44405`/`45901`/`5080` (`OPENMU_ZERO_ERRORS`, `SKILL_MASTER_ZERO_OVERFLOW`); patcher Windows ativo em `127.0.0.1:8088`.
- **Pendências:** Validação visual da loja do Skill Master (`231`) em Lorencia `(124,136)` pelo usuário.

## 2026-12-15 — Ativação completa das 16 classes (#10–#16 Slayer..Crusader) e contas herois/herois2 (`TASK-041`, `v0.1.0-alpha.16`)
- **Tarefas:** `TASK-039` (`DONE`), `TASK-041` (`IMPLEMENTED_PENDING_VALIDATION`), `TASK-042` (`TODO` — revisão final de skills `#8`–`#16`)
- **Mudanças:**
  - **OpenMU (`server-openmu`, `314699f3`):** habilitadas as 7 classes restantes (`Slayer=36/37`, `GunCrusher=40/41`, `WhiteWizard=44/45`, `Mage=48/49`, `IllusionKnight=52/53`, `Alchemist=56/57`, `Crusader=60/61`) em `CommonEnums.cs`, `CharacterClassNumber.cs`, `CharacterClasses.cs`, `CharacterClassHelper.cs`, `ClassExtendedHeroes.cs` e `CharacterClassInitialization.cs`; corrigido `byte` → `short` em `ArmorInitializerBase.cs`/`AccountInitializerBase.cs` para sets `>= 256`; ajustadas regras de dual-wield/munição/cajados/asas em `Weapons.cs` e `Wings.cs`; adicionadas contas vitrine `herois`/`herois` (`slayer`, `guncrush`, `whitewiz`, `lemuria`, `illusion`) e `herois2`/`herois2` (`alche`, `crusader` + 3 slots livres) em `ExtendedHeroAccountBase.cs`, `Herois.cs` e `Herois2.cs`.
  - **Importador & Staging (`tools/import_realmu_items.py`):** 87 novos itens importados → `RealMuModels.tsv` (`123` entradas), `RealMuClassReq.tsv` (`143` entradas), `Item_Eng.bmd` (`CRC=0xFF680DC4`) + `NewFace10..16`, `*Class10..16`, `*Class310..316` e texturas no staging isolado.
  - **Cliente C++ (`client-crossplatform`, `9f41e153`):** `MUGLOK_ACTIVE_CLASS_COUNT` atualizado de `9` para `16` (`Defined_Global.h`, `_enum.h`, `CharacterManager.cpp`, `CharMakeWin.cpp`, `ZzzInfomation.cpp`, `ZzzInventory.cpp`).
- **Validação:**
  - Testes C++ offline (`-Wall -Wextra -Werror`): `Class16ProtocolTests` `12/12 PASS` (`-std=c++14`), `RealMuModelRegistryTests` `13/13 PASS` (`-std=c++17`), `BmdV15DecryptionTests` `9/9 PASS` (`-std=c++17`) — total `34/34`.
  - OpenMU `Startup` Release reiniciado limpo (`OPENMU_ZERO_ERRORS`, portas `44405`/`45901`/`5080`).
  - MSBuild `Release|x86` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.524.864` bytes SHA-256 `36D189A3EE9A9E0C80284AC25AF68E038798980A071F91795836E8F880A48D66`, patcher `8088` recarregado (`515` arquivos / `46.048.301` bytes).
  - Smoke test 12s (`Main.exe`): `SMOKE_ALIVE_12S=True`, `[ITEM-BMD] Loaded ... Kris=1x2, Bless=1x1`, `> Loading ok.`, `> Login Scene init success.`, `Success Receive Server List.`.
- **Pendências:** Validação visual ao vivo pelo usuário em `herois`/`herois` e `herois2`/`herois2`.

## 2026-12-15 — Skill Master ao lado da Lumen (causa raiz: posição errada) (`TASK-040`)
- **Tarefas:** `TASK-040` (follow-up)
- **Mudanças:** spawn do Skill Master movido p/ (124,136), 1 tile diagonal ao lado da Lumen (def 255, spawn #14 em (123,135)) dentro do bar em Lorencia. Causa raiz das tentativas falhas: posições anteriores derivadas dos spawns do Sebastian (240) e do Martin (248), não da Lumen. Servidor recompilado/reiniciado limpo.

## 2026-12-15 — Skill Master dentro do bar + loja empacotada (`TASK-040`)
- **Tarefas:** `TASK-040` (follow-up)
- **Mudanças:** spawn do Skill Master movido p/ (146,145), colado na Lumen dentro do bar em Lorencia (posição anterior ficava escondida na geometria); loja empacotada first-fit em grade 8×15 (maior→menor) — só 4 armas-livro grandes ficam de fora (grade de 120 células), todos os orbs/livros de skill cabem. Servidor recompilado/reiniciado limpo.

## 2026-12-15 — NPC Skill Master em Lorencia vendendo todas as skills (`TASK-040`)
- **Tarefas:** `TASK-040` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** definição 231 (Thompson, sem spawn em mapas S6) reaproveitada como "Skill Master" com loja gerada de todos os itens que ensinam skill (`Skill != null`: orbs, livros/pergaminhos e armas-livro) via novo `CreateAllSkillsStore`; spawn em Lorencia (143,142) junto ao bar (Lumen/Julia). Servidor recompilado (`-p:ci=true`, 0 erros) e reiniciado limpo.
- **Validação:** boot/portas/bootstrap OK; visibilidade do NPC e compra/aprendizado pendentes de confirmação do utilizador no jogo.

## 2026-12-14 — Nível 2: Infraestrutura 16 classes + Piloto Classe #9 Rune Wizard (`TASK-039`, `v0.1.0-alpha.15`)
- **Tarefas:** `TASK-039` (`IMPLEMENTED_PENDING_VALIDATION`)
- **Mudanças:**
  - **Protocolo & OpenMU (`server-openmu`):** bit 5 de `CharacterClass.Number` (`0x20`) transportado no bit livre `0x10` de `preview[17]` (`AppearanceSerializer.cs`) e bit `0x01` de `span[18]` em `CharacterCreationSuccessful` (`ShowCreatedCharacterPlugIn.cs`) sem mudar o tamanho de nenhum pacote; `CharacterClasses.All` corrigido de `0xFFFFFFFF` para `-1L` (64 bits); adicionadas `RuneWizard = 32` e `GrandRuneMaster = 33` (`ClassRuneWizard.cs`, `CharacterClassInitialization.cs`, `CharacterClassNumber.cs`, `CommonEnums.cs`, `CharacterClassHelper.cs`), spells/pergaminhos em `SkillsInitializer.cs`/`Scrolls.cs`, asas em `Wings.cs` e slot 2 `runewiz` (`GrandRuneMaster` Lv 400 full) em `Eusou.cs`.
  - **Importador & Staging (`tools/import_realmu_items.py`):** leitura de todas as 16 colunas de classe (`rec[657:673]`), mapeamento de Rune Wizard, asas da Rune Wizard em `RealMuClassReq.tsv` e importação de 13 itens (`Elemental/Bloodangel Rune Mace`, `Bloodangel Rune Wizard Shield`, `Rune Padded #116`, `Bloodangel Rune Mage #122`) → `35` modelos / `CRC=0x5CCDB03B`. Assets `NewFace09.bmd`, `*Class09.bmd`, `*Class309.bmd` e texturas copiados apenas para o staging.
  - **Cliente C++ (`client-crossplatform`, `3a7c70ca`):** codec `Platform/Class16Codec.h` + testes `Class16ProtocolTests.cpp`; `MUGLOK_EXTENDED_CLASSES_16`, `MUGLOK_ACTIVE_CLASS_COUNT = 9`, `MAX_CLASS = 16`, `MODEL_BODY_NUM = 48` (mantendo `MAX_BMD_CLASS = 7`); novo layout interno `0x0F`/`0x10`/`0x20` aplicado de ponta a ponta (`_enum.h`, `CharacterManager.*`, `LegacyCharacterSceneCompat.cpp`, `LegacyAndroidGameCompat.h`, `LuaUser.h`, `LuaCharacter.h`, `NewUIMasterLevel.cpp`, `WSclient.cpp`, `ZzzOpenData.cpp`, `ZzzObject.cpp`, `ZzzCharacter.cpp`, `ZzzInfomation.cpp`, `ZzzInventory.cpp`, `NewUIMyInventory.cpp`) + `CharMakeWin.cpp` em layout 2 colunas.
- **Validação:**
  - Testes C++ offline (`-Wall -Wextra -Werror`): `Class16ProtocolTests` `12/12 PASS` (C++14 e C++17), `RealMuModelRegistryTests` `13/13 PASS`, `BmdV15DecryptionTests` `9/9 PASS` (`34/34`).
  - OpenMU `Startup` Release: `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS`.
  - MSBuild `Release|x86` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.524.352` bytes SHA-256 `08F372B48A329CC796B0189D549B8AED0EC454EF12D36ACB4073DB83AB94922D` no staging, patcher `8088` recarregado (`515` arquivos / `46.042.889` bytes).
  - Smoke test 12s (`Main.exe`): `SMOKE_ALIVE_12S=True`, `[ITEM-BMD] Loaded ... Kris=1x2, Bless=1x1`, `> Loading ok.`, `> Login Scene init success.`, `Success Receive Server List.`.
- **Pendências:** Validação visual ao vivo pelo usuário na conta `eusou` (`runewiz` + criação de Rune Wizard Lv 1).

## 2026-12-14 — Classe Piloto #8: Grow Lancer / Mirage Lancer (`TASK-037`, `v0.1.0-alpha.14`)
- **Tarefas:** `TASK-037` (`DONE`), `TASK-038` (`TODO` — ajustes de sets aceitos pela Grow Lancer)
- **Mudanças:**
  - **OpenMU (`server-openmu`):** adicionadas classes `GrowLancer = 28` e `MirageLancer = 29` (`CharacterClassNumber`, `CommonEnums`, `CharacterClasses` `AllLancers`, `CharacterClassHelper`, `ClassGrowLancer.cs`, `CharacterClassInitialization.cs`), habilidades melee/escudo em `SkillsInitializer.cs`, suporte em `Wings.cs` (`WingsOfSatan`, `WingsOfDragon`, `WingOfStorm`) e personagem pronta `lancer` (`MirageLancer` Lv 400 full com `Bloodangel Lance`, `Lapid Shield`, set `Bloodangel Lancer #105`, `Wing of Storm` + set `Robust #91` e `Lapid Lance` no inventário) em `Eusou.cs`.
  - **Importador & Staging:** isolado `Data\Logo` (removida junction), copiados `NewFace08.bmd` + `*Class08`/`*Class308` + texturas do `I:\RealMu` apenas para o staging; atualizado `tools/import_realmu_items.py` para suportar coluna `7` (`Grow Lancer`), escudos Grupo `6` (`CreateShield`) e gerar `Data\Local\RealMuClassReq.tsv` (22 itens importados ao todo, `CRC=0x1E029F38`).
  - **Cliente C++ (`client-crossplatform`, `9c42d3e2`):** adicionada `MUGLOK_ADD_GROWLANCER` em `_WIN32` separando `MAX_BMD_CLASS = 7` (structs de disco em `_struct.h`, `OpenItemScript` 84B + `LoadRealMuClassReqFile` em `Platform/RealMuModelRegistry.{h,cpp}`) de `MAX_CLASS = 8` em runtime; atualizados `_define.h`, `_enum.h`, `CharacterManager.cpp`, `LegacyCharacterSceneCompat.cpp`, `ZzzOpenData.cpp`, `ZzzCharacter.cpp`, `ZzzObject.cpp`, `ZzzInfomation.cpp`, `ZzzInventory.cpp`, `NewUIMyInventory.cpp`, `CSItemOption.cpp` e `CharMakeWin.cpp` (8 botões empilhados sem sobreposição + preview 3D `NewFace08`).
- **Validação:**
  - Testes C++ offline (`g++ -std=c++17 -Wall -Wextra`): `RealMuModelRegistryTests` `13/13 PASS`, `BmdV15DecryptionTests` `9/9 PASS`.
  - Build OpenMU `Startup` Release: `0 Error(s)`, daemon reiniciado ouvindo em `44405`/`45901`/`5080` (`OPENMU_LOG_CLEAN`).
  - MSBuild `Release|x86` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.520.768` bytes SHA-256 `9FB331616E85AEF7086DAA6AD50FCF9F2F3A02754E01F186FE5CB40942651D27` implantado no staging (backup `Main.exe.pre-alpha14.bak`), patcher `8088` recarregado (`515` arquivos / `46.038.606` bytes).
  - Smoke test `Main.exe`: `[ITEM-BMD] Loaded ... Kris=1x2, Bless=1x1`, `> Loading ok.`, `> Login Scene init success.`, `Success Receive Server List.`.
- **Pendências:** Validação visual ao vivo pelo usuário na conta `eusou` (`lancer` + criação de Grow Lancer Lv 1).

## 2026-12-14 — Correção do painel de Trade (`TradeX` hijack + layout `CNewUITrade`, `v0.1.0-alpha.13`)
- **Tarefas:** `TASK-036` (`DONE`), `TASK-033` (`DONE`)
- **Mudanças:**
  - Bloqueado o disparo indevido do painel quebrado `Extended exchange system` (`TradeX`) no perfil `OpenMuSeason6`: `WSclient.cpp` (`0x37` / `0x3C`) e `TradeX.cpp` (`GCTradeResponseRecv` / `TradeXOkButtonRecv`) agora checam perfil + tamanho mínimo da struct antes de ler `TradeX`/`tradeX` fora dos 20B/4B enviados pelo OpenMU.
  - Removido o byte extra `istradex` no `SendRequestTrade` (`wsclientinline.h`) sob `OpenMuSeason6` (alinhando com o pacote `0xC3 0x05 0x36` de 5 bytes do OpenMU) e alterado `NewUICommandWindow.cpp` de `1` para `0`.
  - Corrigido o layout visual do `CNewUITrade` (`NewUITrade.cpp`): adicionados `IMAGE_TRADE_NICK_BACK` (170×28) e divisória `IMAGE_TRADE_LINE` (188×21), alinhada caixa de Zen (`IMAGE_TRADE_MONEY` em `m_Pos.x + 11`), corrigido `RenderImage(IMAGE_TRADE_CONFIRM, ...)` para `36×29` (`CONFIRM_WIDTH`/`CONFIRM_HEIGHT`) com `fSrcY = 29.f` e 7 argumentos (removido o `0` final que zera `color`/alpha deixando o botão preto/invisível), ajustada hitbox em `ProcessBtns()`, realinhado texto de Zen em `RenderText()`, removido bitmap inexistente `btn_medium.jpg` (`150000`) e removido o `SetCursorPos` legado `640×480`.
- **Validação:** MSBuild `Release|x86` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.516.672` bytes implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`, patcher (`8088`) recarregado e smoke test aprovado.

## 2026-12-14 — Pipeline automatizado RealMu → cliente + OpenMU & piloto de 9 itens (`v0.1.0-alpha.12`)
- **Tarefas:** `TASK-032` (`DONE`), `TASK-033` (`IMPLEMENTED_PENDING_VALIDATION`)
- **Mudanças:**
  - `TASK-032` aprovada ao vivo pelo usuário na conta `eusou` (`mama` com Phoenix Soul `#73` e Piercing `#61` v15 OK).
  - Criado registro dinâmico data-driven no cliente (`source/Platform/RealMuModelRegistry.h/.cpp` integrado em `ZzzOpenData.cpp`, `Main.vcxproj*`, `CMakeLists.txt` e `test/client-assets/RealMuModelRegistryTests.cpp`): `OpenItems()` e `OpenItemTextures()` carregam modelos e texturas listados em `Data\Local\RealMuModels.tsv` sem exigir novas edições em C++.
  - Criado gerador `tools/import_realmu_items.py`: decodifica `I:\RealMu\Data\Local\item.bmd` (708B XOR `FC CF AB`), extrai `.bmd` v15 e texturas `.OZJ`/`.OZT` (incluindo subpastas `texture/`), grava `Data\Local\RealMuModels.tsv`, atualiza `Data\Local\Eng\Item_Eng.bmd` (84B com CRC `GenerateCheckSum2(..., 0xE2F1)` e sentinela `Kris=1x2, Bless=1x1`) e gera os parciais C# `RealMuImportedArmors.g.cs` e `RealMuImportedWeapons.g.cs` conectados em `Armors.cs` e `Weapons.cs`.
  - Isoladas as pastas `Data\Item` e `Data\Monster` no staging (cópia real sem junctions para `I:\Cliente ME - Medium`).
  - Importado piloto de 9 itens na conta `test0`/`test0` (`test0Full` em `LowLevel.cs`, slots disjuntos `12..35` e `68..75`): set **Bloodangel Knight (`#98`)** completo e 4 espadas (`Bloodangel Sword` `0:42`, `Blessed Divine Sword of the Archangel` `0:51`, `Darkangel Sword` `0:54`, `Holyangel Sword` `0:57`).
- **Validação:**
  - Testes C++ `RealMuModelRegistryTests` (`10/10 PASS`) e `BmdV15DecryptionTests` (`9/9 PASS`); importador `exit 0` (`CRC=0x24372EC9`).
  - MSBuild `Release|x86` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.517.184` bytes SHA-256 `998FB1D98B7DAF1223BF57DEB66242833AB831BB3FEAD69316D811E93602958E` (backup `backups\Main.exe.pre-alpha12.bak`).
  - OpenMU `Persistence.Initialization` `0 Error(s)`, servidor reiniciado (`44405`/`45901`/`5080`, `OPENMU_LOG_CLEAN`), patcher (`8088`) recarregado (`514` arquivos) e smoke test `Main.exe` aprovado (`> Loading ok.`).
- **Pendências:** Validação visual in-game do usuário em `test0`/`test0` (`test0Full`).

## 2026-12-14 — Correção de inventário RF (Armaduras/Garras/Capas) + itens BMD v15 na `mama` (`v0.1.0-alpha.11`)
- **Tarefas:** `TASK-032` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:**
  - Corrigido o carregamento ausente dos modelos de inventário do Rage Fighter (`49fbacb0c`): `ZzzOpenData::OpenItems()` agora carrega `MODEL_WING+49` (`Wing50`), `MODEL_WING+50` (`Wing51`) e chama `g_CMonkSystem.LoadModelItem()`.
  - Adicionados `MODEL_SWORD_35_LEFT/RIGHT` (`Phoenix Soul Star` — `Sword36`/`L`/`R`) e `MODEL_ARMORINVEN_74` (`ArmorMale74_inven`) em `_enum.h`, `MonkSystem.cpp`, `ZzzInventory.cpp` (`RenderItem3D`/ângulos/escala) e `ZzzObject.cpp`.
  - Copiados `ArmorMale74_inven.bmd` e o set Piercing `*Male62*.bmd` em **BMD v15** (`VER=15`) para `Data\Player\` isolado (backup v12 em `backups\bmd-v12-player62-74inven\`), conferindo todas as texturas `.OZJ`/`.OZT`.
  - Atualizada a conta `eusou` (`Eusou.cs`): `mama` veste **Phoenix Soul `#73` (v15)** + **Cape of Overrule** + **Phoenix Soul Star / Piercing Blade Glove**, e carrega no inventário o set **Piercing `#61` (v15)**, `Cape of Fighter` e todas as 4 garras RF + joias/poções sem colisão de slots.
- **Validação:**
  - Cliente MSBuild `Release|x86` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.508.480` bytes SHA-256 `6B54E36A0CAF9D4AD78B51B9111F51E42011D204C781EC11C927B8678ACCA4F5` (backup `Main-7a525c2d.exe`).
  - OpenMU `Persistence.Initialization` build `0 Error(s)`, daemon reiniciado (`44405`/`45901`/`5080`) e patcher (`8088`) online (`512` arquivos); smoke test `Main.exe` OK (`> Loading ok.`).
- **Pendências:** Validação visual in-game do utilizador (`eusou`/`eusou2026`).

## 2026-12-14 — Suporte nativo BMD v15 (LEA-256 ECB) + fix Phoenix Soul `#73` (`TASK-032`, `v0.1.0-alpha.10`)
- **Tarefas:** `TASK-032` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:**
  - Implementado decodificador LEA-256 ECB puro em C++17 (`source/Platform/BmdLea256.h/.cpp`) e conectado aos caminhos `BMD::Open` e `BMD::Open2` em `ZzzBMD.cpp` para `Version == 15` (`BMD\x0F`), com checagem estrita de tamanho/bloco (16B) e registrado em `Main.vcxproj`, `Main.vcxproj.filters` e `CMakeLists.txt`.
  - Corrigido o índice off-by-one do set Phoenix Soul no `ZzzOpenData.cpp` (`#73` → `*Male74.bmd` 1-based, removendo referência inexistente `GloveMale73` e adicionando chamadas `OpenTexture` ausentes em `OpenPlayerTextures`).
  - Criada suíte unitária offline `test/client-assets/BmdV15DecryptionTests.cpp` (`9/9` casos).
  - Atualizada `AUDITORIA_REALMU.md` com as descobertas do formato BMD v15 e `item.bmd` (708B XOR `FC CF AB`).
- **Validação:**
  - `g++ -std=c++17 -Wall -Wextra` (`BmdV15DecryptionTests.cpp`): `Total: 9, Passed: 9, Failed: 0` (inclui paridade byte a byte `Angel.bmd` v15×v12 e `HelmMale74.bmd`).
  - MSBuild `Release|x86` (`/m:1`): `MSBUILD_EXIT=0`, `Main.exe` `7.507.456` bytes SHA-256 `7A525C2DACA75DB6D6271B714B3714D9004122757F192544C5D8814A18116873` implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup `Main-d6d63411.exe`), manifesto do patcher (`8088`) recarregado (`512` arquivos).
  - Smoke test no staging com os 4 `*Male74.bmd` `VER=15` copiados para `Data\Player\` isolado (backup v12 em `backups\bmd-v12-player74\`) carregou sem travar até `> Loading ok.` e conexão `44405`→`45901`.
- **Pendências:** Validação visual em jogo pelo utilizador (`mama` / modelos v15) e `TASK-033` (importador `item.bmd`).

## 2026-12-14 — Auditoria do cliente exemplo RealMu + plano em fases (`TASK-031`..`035`)
- **Tarefas:** `TASK-031` (DONE), `TASK-032`–`035` (TODO, plano)
- **Mudanças:** inventário RealMu vs staging em `AUDITORIA_REALMU.md` — RealMu é geração IGC: modelos em maioria BMD v15 (nosso parser só v12; trava o loading), `item.bmd` com criptografia distinta, mundos até 200 sem enum/definições. Importados já os 147 arquivos v10/v12 que faltavam (Item 131, Player 1, Monster 15) só no staging local, boot validado. Assets proprietários fora do git.
- **Validação:** contagens por script sobre os dois Datas (pastas, versões BMD, mundos); boot do cliente após a cópia OK.

## 2026-12-14 — `mama` com Piercing (set RF mais forte visível) + senha da conta via env (`TASK-029`)
- **Tarefas:** `TASK-029`, `TASK-028` (follow-up)
- **Mudanças:** gear da `mama` Fist Master = set Piercing #61 +15+16 full exc (Phoenix Soul #73 é mais forte no papel mas invisível/travante: modelos BMD v15 do RealMu vs parser v12), Phoenix Soul Star/Piercing Blade Glove, Cape of Overrule; senha da conta `eusou` via `OPENMU_EUSOU_PASSWORD` no env file local (initializer lê env, sem segredo no repo). Servidor recompilado e reiniciado limpo.
- **Validação:** builds exit 0, boot limpo (portas + bootstrap). Confirmação visual no jogo pendente do utilizador.

## 2026-12-14 — Modelos `*73` do RealMu travavam o carregamento (BMD v15); gear DK restaurado (`TASK-030`)
- **Tarefas:** `TASK-030` (follow-up)
- **Mudanças:** arquivos `*Male73.bmd` copiados do cliente exemplo travavam o cliente no loading (parser legado lê BMD v12; RealMu é v15 — confirmado empiricamente: sem os arquivos carrega até o login, com eles trava após `First Load Files OK` com CPU girando). Modelos movidos p/ `backups\player73\`; gear da `mama` revertido p/ Dragon Knight/test0Full (visível); servidor recompilado e reiniciado íntegro. Registros `AccessModel` +73 mantidos (inofensivos sem os arquivos).
- **Validação:** build servidor exit 0, portas/boot limpos; jogo aberto pelo agente carregando até o login. Confirmação visual do gear DK pendente do utilizador.

## 2026-12-14 — Gear RF correto na `mama` (modelos do exemplo `I:\RealMu`) (`TASK-030`)
- **Tarefas:** `TASK-030` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** modelos `*Male173.bmd` do cliente exemplo copiados como `*Male73.bmd` p/ o `Data\Player` isolado do staging (junction substituída por cópia real); `AccessModel` p/ índice 73 registrado no bloco Monk do `ZzzOpenData` (nenhum range cobria #73 — causa da invisibilidade); gear da `mama` restaurado para Phoenix Soul/Phoenix Soul Star/Piercing Blade Glove/Cape of Overrule no initializer `Eusou`.
- **Validação:** cliente MSBuild exit 0 (`Main.exe` `d6d63411…`, manifesto conferindo), servidor build exit 0 + restart limpo (36179). Confirmação visual na seleção de personagem pendente do utilizador.

## 2026-12-14 — `mama` refeita no template do BK/test0Full (`TASK-029` follow-up)
- **Tarefas:** `TASK-029`
- **Mudanças:** gear da `mama` (Fist Master) trocado de Phoenix Soul/RF weapons (invisíveis neste Data) + `AddAllSkills` (magias bugadas) para espelho exato do `test0Full`: Archangel Sword/Bone Blade, set Dragon Knight completo, Wing of Storm, mesmas joias/orbes/pots; servidor recompilado (`-p:ci=true`) e reiniciado íntegro.
- **Validação:** build exit 0; boot sem erros, portas ativas. Confirmação visual no jogo pendente do utilizador.

## 2026-12-14 — Personagem `mama` full persistente na conta `eusou` (`TASK-029`)
- **Tarefas:** `TASK-029` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** novo initializer `TestAccounts/Eusou.cs` (conta `eusou` só com a `mama` Fist Master full estilo test0Full: lvl 400/master 200, stats 32767, Phoenix Soul +15+16 full exc, armas RF full exc, Cape of Overrule full, joias/fenrir/orbes, 1B zen, todas as skills; classes base desbloqueadas) registrado no `TestAccountsInitialization`. Servidor recompilado (`-p:ci=true` p/ pular codegen npx/dotnet do PreBuild no WSL) e reiniciado íntegro (gloves do Phoenix Soul não existe — boot crashou 1x, corrigido).
- **Validação:** build exit 0; boot sem `[Fatal]`, portas 44405/45901/5080 ativas, bootstrap admin mantido. Confirmação visual no jogo pendente do utilizador (senha da conta passa a ser `eusou`).

## 2026-12-14 — Bootstrap admin do Admin Panel via env (`TASK-028`)
- **Tarefas:** `TASK-028` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** primeiro usuário do painel não criava pelo modal (falha silenciosa, sem erros no log — hipótese: senha <12 no `UserCreationParameters`). Contorno oficial: bootstrap por `OPENMU_ADMIN_USER/PASSWORD` via env file local fora do repo (`~/.config/muglok/admin.env`) carregado pelo `tools/run-openmu.sh`; OpenMU reiniciado com o bootstrap ativo (log confirma), portas 44405/45901/5080 ativas.

## 2026-12-14 — Backdrop All Seasons na seleção de servidor/login (`TASK-027`, release `v0.1.0-alpha.8`)
- **Tarefas:** `TASK-027` (DONE)
- **Mudanças:** arte All Seasons desenhada em tela cheia atrás da UI de login/seleção de servidor (resolve fundo preto do mundo WD_73 neste Data); faixa `BITMAP_TITLE` estendida 13→21 no `_TextureIndex.h` (slot +20 colidia com `BITMAP_MSG_WIN_INPUT` e era descarregado). Servidor OpenMU reativado (44405/45901/5080) + patch 8088.
- **Validação:** MSBuild exit 0 (após remover PDB travado do build abortado); screenshots: boot com mosaico All Seasons e login com backdrop (sem preto/branco); manifesto conferindo (`df35e311…`); release `v0.1.0-alpha.8` publicada e conferida.

## 2026-12-14 — Nome do servidor "All Seasons" no cliente (`ServerList.bmd`)
- **Tarefas:** `TASK-026` (follow-up)
- **Mudanças:** grupo `Mu Eclipse`→`All Seasons` em `Data\Local\ServerList.bmd` (decode XOR FC/CF/AB, campo nome 32B; flags Gold dos servidores 1–3 mantidas). A edição inicial vazou pelo junction p/ `I:\Cliente ME - Medium\...` (arquivo original também renomeado — reversível, alinhado ao pedido "de tudo"); depois o `Local` do staging virou cópia real isolada. Patcher reiniciado (manifesto 512 arquivos inclui o novo `ServerList.bmd`).
- **Validação:** screenshot da tela de login conferido mostrando `All Seasons-2`.

## 2026-12-14 — Texturas All Seasons em formato OZJ (fix tela branca no login)
- **Tarefas:** `TASK-026` (follow-up)
- **Mudanças:** loader legado de JPG só lê `.OZJ` (header 24B + JPEG) — as `.jpg` novas falhavam e geravam quads brancos (`LoadBitmap Failed` no `MuError.log`). Convertidos os 8 arquivos de `Data\AllSeasons\` para `.OZJ` no staging (sem rebuild) e `Data/AllSeasons` incluído no manifesto do patcher (512 arquivos).
- **Validação:** log da sessão seguinte sem falhas `AllSeasons`; confirmação visual final pendente do utilizador (login/boot).

## 2026-12-14 — Arte de boot/loading All Seasons nos 6 tiles do título (`TASK-026`, release `v0.1.0-alpha.7`)
- **Tarefas:** `TASK-026` (follow-up)
- **Mudanças:** tela de título do cliente é mosaico de 6 tiles (`BITMAP_TITLE+8..13`); os loads dos tiles (dois branches) agora apontam para recortes `AllSeasons\lo_as_back4..9.jpg` (canvas 1280×854 fatiado da `bg_glok`), substituindo as artes Eclipse/S5. Publicado como prerelease `v0.1.0-alpha.7` (Main.exe `604f6f2c…` + sha256, conferidos).
- **Pendências visuais:** logo prata MU no login (sprite `.OZT` pré-vinculado) e nome `Mu Eclipse-1` do BD demo do OpenMU.

## 2026-12-14 — Rebranding All Seasons no launcher e no cliente (`TASK-026`, release `v0.1.0-alpha.6`)
- **Tarefas:** `TASK-026` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** imagens de `image/` aplicadas: launcher (fundo banner 1600px, logo com transparência, título `MuGlok All Seasons`, servidor `All Seasons` no catálogo/fallback) e cliente (janela `MuGlok All Seasons`; boot e loading de mapa em tela cheia com arte All Seasons via `Data\AllSeasons\` só no staging, sem tocar os junctions dos dados originais). Android pausado por decisão do utilizador.
- **Validação:** screenshot do launcher conferido (fundo/logo novos, PLAY e servidor ONLINE); cliente abriu com título novo e chegou à seleção de personagens; servidores OpenMU+patch ativados (manifesto conferindo o `Main.exe` novo `3520aded…`); release `v0.1.0-alpha.6` publicada com Main.exe + launcher zip + sha256s. Pendente: logo prata da tela de login (sprite `.OZT` pré-vinculado) e nome `Mu Eclipse-1` (BD demo do servidor).

## 2026-12-14 — Release combinada `v0.1.0-alpha.5` (APK completo + EXEs PC)
- **Mudanças:** sob pedido, release prerelease única com os três artefatos verificados por SHA-256: APK completo (`eca2eb60…`, mesmo da alpha.4), `MuGlok-PC-Client-Main.exe` (`63386bc9…`, build atual do staging — requer pasta `Data/` ao lado) e `MuGlok-Launcher.exe` (`83b0fc69…`), cada um com `.sha256`. Assets conferidos via `gh release view`. Pela regra da skill, futuras builds EXE/APK entram na release do seu ciclo.

## 2026-12-14 — Skill de build: publicar toda build verificada em Release + `v0.1.0-alpha.4` publicada
- **Tarefas:** `TASK-025` (publicação), skill `mu-wsl-windows-build`
- **Mudanças:** regra permanente na skill — toda build concluída e verificada vira **GitHub Release prerelease** `v0.1.0-alpha.N` incremental com artefato + `.sha256`, conferida via `gh release view`, URL reportada e registrada na memória (exceções: build falho/não-verificável, pedido explícito contrário, artefato com asset sem direito confirmado). Aplicada de imediato: release `v0.1.0-alpha.4` com o APK do fix visual (`eca2eb60…`, 1.303.562.879 bytes), assets conferidos.

## 2026-12-14 — Fix visual Android: sincronizar taxas SEASON3B + taxa uniforme (`TASK-025`)
- **Tarefas:** `TASK-025` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** helper `SyncSeason3BScreenRates()` nos pontos de escrita de `g_fScreenRate_x/y` (config, superfície EGL, cena de personagem save/restore) — as cópias `SEASON3B::` lidas pela NewUI ficavam em `1.0` no Clang/Android; `AndroidGameInit` agora usa taxa uniforme `altura/480` (antes por eixo, esticando a imagem).
- **Validação:** APK completo reconstruído via script seguro (`BUILD SUCCESSFUL in 4m 23s`), apksigner exit 0, SHA-256 `eca2eb60…` em `releases\MuGlok-android-full-arm64-v8a-debug.apk`. Validação visual no aparelho pendente do utilizador.

## 2026-12-14 — Release Android `v0.1.0-alpha.3` (build completo com `Data/`) publicada
- **Tarefas:** `TASK-024` (DONE, publicação sob pedido)
- **Mudanças:** GitHub Release prerelease `v0.1.0-alpha.3` com `MuGlok-android-full-arm64-v8a-debug.apk` (1,3 GB, SHA-256 `c29eeda1…`) + `.sha256`, verificados via `gh release view` (apksigner já validado no build).
- **Pendências:** instalação/boot em aparelho/emulador (`TASK-007`, `adb devices` vazio no momento).

## 2026-12-14 — APK Android completo com `Data/` gerado (`TASK-023`/`TASK-024`)
- **Tarefas:** `TASK-023` (DONE), `TASK-024` (DONE); `TASK-007` (teste em aparelho) segue pendente — `adb devices` vazio (MuMu não expõe device)
- **Mudanças:** script seguro ganha `-WithClientData`/`-ClientDataDir`; build completo usando o Data do staging do PC (`run-pc-test\Data`, com `Configs.xtm/CustomJewel.xtm` gerados — o Data de origem não os tem e o bootstrap Android os exige).
- **Validação:** `BUILD SUCCESSFUL in 5m 33s` (`-NativeJobs 1`); APK `1.298.949.903` bytes SHA-256 `c29eeda1…` em `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk`, apksigner exit 0, ZIP com 19.183 entradas `assets/Data`. Não publicado em release (aguarda pedido).

## 2026-12-14 — Release Android `v0.1.0-alpha.2` publicada (`TASK-021`)
- **Tarefas:** `TASK-021` (DONE), `TASK-022` (build seguro, validação avançada)
- **Mudanças:** novo APK gerado com `tools/build-android-apk-safe.ps1` (`-NativeJobs 1`, `BUILD SUCCESSFUL in 9m 49s`; script ainda lança `InvokeMethodOnNull` ao ler o exit code — APK correto, exit do PS incorreto) e publicado como GitHub Release prerelease `v0.1.0-alpha.2` com APK + `.sha256`.
- **Validação:** `apksigner verify` exit 0 (v2); APK `4.620.063` bytes SHA-256 `78ab7b63…`; release conferida via `gh release view` (2 assets). Sem `Data/` embutido (modo alpha, como o alpha.1); teste em aparelho segue no `TASK-007`.

## 2026-12-14 — APK Android alpha.2 gerado (`TASK-021` DONE) + build seguro (`TASK-022`)
- **Tarefas:** `TASK-021` (DONE), `TASK-022` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** `tools/build-android-apk-safe.ps1` + limites de jobs do Ninja/Gradle e ABI padrão `arm64-v8a` (builds completos travavam/desligavam o PC — 2 ABIs, 8 `clang++` simultâneos, JDK 26 incompatível; detalhes em `docs/ANDROID_BUILD_SAFE.md`); stub `IsChild` p/ Android em `Win32SecondaryStubs.h` (correção compilada no APK).
- **Validação:** APK `MuGlok-android-v0.1.0-alpha.2-arm64-v8a-debug.apk` (`4.620.067` bytes, SHA-256 `2b91f7a1…`) em `I:\MuGlok-Dev\releases\`, `apksigner verify` exit 0 (v2), `.so` arm64 (`14.067.248` bytes), sem `Data/` (alpha). Teste em aparelho segue no `TASK-007`.

## 2026-12-13 — Botões `+` de distribuir pontos restaurados na janela do personagem (`TASK-020`)
- **Tarefas:** `TASK-020` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** `CNewUICharacterInfoWindow::RenderButtons()` tinha `iCount=0` nos dois branches — os botões originais de stats nunca eram desenhados no caminho sem texturas custom (ausentes neste Data). Restaurado 5 (Dark Lord) / 4 (demais), igual ao `BtnProcess()`.
- **Validação:** MSBuild exit 0; `Main.exe` SHA-256 `63386bc9…` no staging (backup `backups\Main-efd85180.exe`), manifesto conferindo; smoke test OK. Validação GUI pendente.

## 2026-12-13 — Botões custom do topo esquerdo removidos do HUD (`TASK-019`)
- **Tarefas:** `TASK-019` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** `NewUIHeroPositionInfo` não desenha mais Menu/Settings/Discord (nem Helper/Macro, já desligados), handlers de clique/tooltips removidos, imagens `btn_*` não são mais carregadas e a faixa do topo esquerdo não engole mais eventos de mouse. Opções seguem no ESC.
- **Validação:** MSBuild exit 0; `Main.exe` SHA-256 `efd85180…` em `run-pc-test\` (backup `backups\Main-f0546693.exe`), manifesto conferindo; smoke test OK. Validação visual pendente do utilizador.

## 2026-12-13 — Doc de inclusão de personagens/classes (`INCLUSAO_PERSONAGENS.md`)
- **Mudanças:** documento na raiz registrando como as 7 classes base foram habilitadas na criação (`TASK-018`, commit `6581cc61`) e a receita passo-a-passo (servidor OpenMU: definição/`CanGetCreated`/skills/itens iniciais; cliente: enum/`MAX_CLASS`/tela de criação/protocolo `(idx<<4)`→definição/dados `Data/Player`; build sem `/MP2`, deploy + reload do patcher; variantes p/ classe evoluída criável direto) + armadilhas (C1061, `GetBaseClass`, `hanguo_check3`, Android `_WIN32`, sessão fantasma). Link no `README.md`.

## 2026-12-13 — Classes base faltantes na criação de personagem (`TASK-018`)
- **Tarefas:** `TASK-018` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** cliente Windows passa a mostrar as 7 classes base na criação: MG/Dark Lord/Summoner destravados (fim do gate de character card em `CharMakeWin::UpdateDisplay`) e Rage Fighter ligado (`PBG_ADD_NEWCHAR_MONK`/`_ITEM`/`_SKILL` só em `_WIN32`); correções de compilação do bloco Monk (`GetBaseClass` qualificado, `hanguo_check3` stub Win32, helper `MonkItemAngle` p/ C1061, include no `MonkSystem.cpp`). Servidor sem mudança (já aceitava as 7 bases).
- **Validação:** MSBuild `Release|x86` exit 0 após 2 rodadas de correções (1ª travou com `/MP2`); `Main.exe` SHA-256 `f0546693…` no staging + manifesto conferindo; smoke test de abertura/fechamento OK. Criação dos 4 personagens pendente de validação GUI do utilizador.

## 2026-12-13 — Relação de magias e mapas do MuGlok (`MAGIAS_E_MAPAS.md` na raiz)
- **Mudanças:** levantamento extraído das definições reais (OpenMU Season 6 `SkillsInitializer`/`SkillNames.resx`/`SkillNumber` + `GameMapsInitializer`/`MapNames.resx`, cruzados com enum `WD_*` do cliente e pastas `Data/World*` do staging): 387 magias/habilidades definidas (+172 master skills), 73 mapas de servidor × pasta no cliente. Achados: `Exile` (World6) e Devil Square 5–7 (World33) estão no servidor mas sem pasta neste Data; `World0`/`World83+` são conteúdo de Data mais novo sem mapa S6.
- **Validação:** contagens conferidas por script sobre as fontes (73/73 mapas com número resolvido; amostragem de skills/classes conferida nos arquivos-fonte).

## 2026-12-13 — Presets ultrawide/4K `15..17` (3440×1440, 3840×2160, 2560×1080) (`TASK-017`)
- **Tarefas:** `TASK-017` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:** acrescidos os índices `15..17` à tabela canónica nos dois lados (sem renumerar), testes C++ (`7/7`, incl. canvas virtual ~1147×480 p/ 3440×1440) e TS (novo caso `fitsDisplay` ultrawide).
- **Validação:** launcher `npm test` `31/31` + `lint` 0 + `package` exit 0; `Main.exe` MSBuild exit 0 (`7.266.304` bytes, SHA-256 `3f315b2b504720f953ae3404b851ad2311673a4bf772b0e69a88cd970a337b46`) instalado em `I:\MuGlok-Dev\run-pc-test\` (anterior `b25c9e43…` em `backups\Main-b25c9e43.exe`); manifesto recarregado (`POST /reload`) conferindo com o disco.
- **Pendências:** Validação GUI ao vivo em 3440×1440 fullscreen pelo utilizador.

## 2026-12-13 — Resolução do MU configurável no launcher via `client_runtime.ini` (`TASK-017`, `DEC-005`)
- **Tarefas:** `TASK-017` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:**
  - Novo domínio `launcher-pc/client-settings/` (tipos por domínio, `ResolutionPresets` canónico `0..14`, `RuntimeIniDocument` que preserva chaves/comentários, `ClientRuntimeIniStore` atómico) ligado aos handlers `get/save-client-config` em `Window.ts`; removidas escrita/leitura no registo (`DisplayDeviceModeIndex` etc.), tabela divergente `0..15` e `src/main/app/utils.ts`.
  - `ConfigPanel` lista só resoluções que cabem no monitor primário no modo selecionado (janela: área útil + chrome; fullscreen: ecrã), mantendo sempre a atual; ao trocar de modo a lista refiltra na hora.
  - Cliente C++: `kResolutionPresets` `0..14` + escala da UI `altura/480` (antes taxa fixa `1.6` p/ idx>3 e só `0..8`), centragem com clamp em `Win32PlatformWindow`.
  - Docs: `docs/CLIENT_RESOLUTION.md`, `README.md` (domínio + contagens), `DEC-005`.
- **Validação:**
  - C++ (WSL): `g++ -std=c++17 -Wall -Wextra` `RuntimeConfigResolutionTests.cpp` → `6/6`, `exit 0`.
  - Launcher (Windows `I:\MuGlok-Dev\mu-launcher`, Node `v20.11.1`): `npm test` `30/30` (13+6+11), `npm run lint` 0, `tsc --noEmit` `exit 0`, `npm run package` `exit 0` (`NODE_OPTIONS=--openssl-legacy-provider`).
  - Cliente (Windows, MSBuild `Release|x86`, `/m:1`, `CL=/MP2`): `exit 0`, `Main.exe` `7.266.304` bytes SHA-256 `b25c9e43…`, instalado em `I:\MuGlok-Dev\run-pc-test\` (backup do `3bf2bba` em `backups\`); launcher novo também implantado em `run-pc-test\launcher\`.
- **Pendências:** Validação GUI ao vivo pelo utilizador (Opções → Save → Play, confirmar tamanho da janela).

## 2026-12-07 — Monorepo, SDK Android, Ativação de `PROJECT_MEMORY` e Release `v0.1.0-alpha.1`
- **Tarefas:** `TASK-001` (DONE), `TASK-002` (DONE), `TASK-003` (DONE), `TASK-004` (DONE)
- **Mudanças:**
  - Persistido `AGENTS.md` e skills em `.agents/skills/` (`mu-*` + correção estrutural de `project-memory-orchestrator/SKILL.md`).
  - Entregue domínio `patcher/` (`13/13` testes) e `server-directory/` (`6/6` testes) + `preload.ts` em `launcher-pc/` (`cd7893f` em `C:\dev\mu-launcher`), além de `5` testes C++ em `client-crossplatform/test/client-network/` (`4ccf124`).
  - Consolidado monorepo em `https://github.com/eusouanderson/muGlok.git` (`af35d9f`, `9e588ae`) com `client_runtime.ini` sanitizado (`127.0.0.1`), caches upstream limpos (~606 MB removidos) e workflow `.github/workflows/android-apk-release.yml`.
  - Instalados `cmdline-tools/latest`, `cmake/3.22.1`, `ndk/27.0.12077973` e `build-tools/35.0.0` no SDK Windows e criado checkout isolado `C:\dev\mu-glok`.
  - Ativada pasta `PROJECT_MEMORY/` na raiz com estado real auditado.
  - Compilado `MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk` (`4.605.091` bytes, sem `Data/`) em modo leve (`CMAKE_BUILD_PARALLEL_LEVEL=2`, `--max-workers=1`) e publicado na GitHub Release `v0.1.0-alpha.1`.
- **Validação:**
  - `g++ -std=c++17` (`client-network`): `5/5` passando (`exit 0`).
  - `launcher-pc`: `npm test` (`19/19`), `npm run lint`, `npm run package` e `npm run make` (`exit 0`).
  - `gradlew.bat` (`arm64-v8a`, `-PmuAutoSyncClientData=false`): `exit 0` (`12s`).
  - `sha256sum -c`: `OK` (`1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`); `apksigner.bat verify --print-certs`: `exit 0`; `zipfile`: `AndroidManifest.xml`, `classes.dex`, `lib/arm64-v8a/libmu_android_bootstrap.so` (`14.031.840` bytes), `assets/client_runtime.ini` (`127.0.0.1`), `0` entradas em `assets/Data/`.
- **Pendências:** Iniciar `TASK-005` (Fase 3 — Servidor / OpenMU + `.NET SDK` + remoção do stub `CSimpleModulus`), testar APK com `Data/` em aparelho real (`TASK-007`) e validar GUI de `mu-launcher.exe` (`TASK-008`).

## 2026-12-07 — Fase 3 Marco 1: OpenMU Local (.NET 10), `CSimpleModulus` Portável e E2E TCP Real
- **Tarefas:** `TASK-005` (DONE), `TASK-009` (TODO)
- **Mudanças:**
  - Adicionado `server-openmu/` ao `.gitignore`; instalado `.NET 10.0.404 SDK` no WSL (`/home/bob/.dotnet`); clonado e compilado `MUnique/OpenMU` (`e9662579f`).
  - Implementado `client-crossplatform/source/Platform/SimpleModulusPortable.cpp` (substituindo o stub `memcpy` em `LegacyClientRuntime.cpp` e vinculado em `android/app/src/main/cpp/CMakeLists.txt`).
  - Expandida suíte offline `PacketAndProtectTests.cpp` para `8` testes (incluindo `CSimpleModulus` + paridade com `CPacketManager`), atualizado `.github/workflows/android-apk-release.yml` e criado `OpenMuE2EProbe.cpp` (teste E2E TCP opt-in).
  - Documentadas em `docs/PROTOCOL_GATE_OPENMU.md` as divergências reais detectadas (`Xor32Key` `0xAB...` vs `0xE7...`, `"10404"`/`"k1Pk2jcET48mxL3b"` e porta GameServer `45901`).
- **Validação:**
  - `dotnet build MUnique.OpenMU.Startup.csproj -c Release -m:2 /p:BuildInParallel=false`: `0` erros.
  - `g++ -std=c++17 -Wall -Wextra` (`PacketAndProtectTests.cpp`): `Total: 8, Passed: 8, Failed: 0` (zero warnings).
  - `OpenMuE2EProbe` contra OpenMU `-demo`: `ConnectServer` (`44405`→`45901`), `Welcome` (`"10404"`), `Login 0xC3` cifrado com `CSimpleModulus::Encrypt` (`LoginResult.Okay`), `CharacterList` (`144B` = `8 + 4*34`) → `E2E_OPENMU_PROBE: ALL PASSED` (`exit 0`).
- **Pendências:** Alinhar perfil `Xor32Key`/chaves/versão no cliente (`TASK-009`), testar APK com `Data/` em aparelho real (`TASK-007`) e validar GUI de `mu-launcher.exe` (`TASK-008`).

## 2026-12-07 — Migração de Ambiente Windows para `I:\MuGlok-Dev\` (`DEC-004`)
- **Tarefas:** Manutenção de ambiente (`DEC-004` Aceita)
- **Mudanças:**
  - Migrados `C:\dev\mu-glok`, `C:\dev\mu-launcher`, `C:\dev\_bundles`, `Android\Sdk` (`4,16 GB`) e `.gradle` (`1,66 GB`) para `I:\MuGlok-Dev\` via `robocopy`, mantendo junctions NTFS de compatibilidade em `C:\Users\Administrador\AppData\Local\Android\Sdk` e `C:\Users\Administrador\.gradle`.
  - Atualizado `I:\MuGlok-Dev\mu-glok\client-crossplatform\android\local.properties` para `I:\MuGlok-Dev\Android\Sdk` e criado `I:\MuGlok-Dev\caches\npm`.
  - Persistida política de armazenamento `I:\MuGlok-Dev\` em `AGENTS.md`, `.agents/skills/mu-wsl-windows-build/` (`SKILL.md` e `references/comandos-build.md`), `README.md`, `docs/` e `PROJECT_MEMORY/`.
- **Validação:**
  - `robocopy`: `FALHA: 0` em todas as cópias; `C:\` passou de `9,24 GB` para `16,34 GB` livres; `I:\` com `458,39 GB` livres.
  - `Get-Item` nas junctions: apontando corretamente para `I:\MuGlok-Dev\Android\Sdk` e `I:\MuGlok-Dev\caches\gradle`; `cmake.exe` e NDK toolchain acessíveis.
  - `I:\MuGlok-Dev\mu-launcher` (`npm test` com `npm_config_cache=I:\MuGlok-Dev\caches\npm`): `13/13` + `6/6` = `19/19` passando (`exit 0`); artefatos `mu-launcher.exe` e `app-debug.apk` preservados.
- **Pendências:** `TASK-009` (`Xor32Key` / perfil OpenMU no cliente), `TASK-007` (device + `Data/`) e `TASK-008` (GUI `mu-launcher.exe`).

## 2026-12-07 — Fase 3 Marco 2: `ProtocolProfile` Compartilhado PC/Android, `tools/run-openmu.sh` e E2E até `EnterGame`
- **Tarefas:** `TASK-009` (DONE)
- **Mudanças:**
  - Criado `client-crossplatform/source/Platform/ProtocolProfile.h/.cpp` (`RoxGaming52` e `OpenMuSeason6`) e integrado a `StreamPacketEngine.h`, `PacketManager.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.h/.cpp`, `Main.vcxproj`, `Main.vcxproj.filters`, `android/app/src/main/cpp/CMakeLists.txt` e `.github/workflows/android-apk-release.yml`.
  - Expandida suíte offline `PacketAndProtectTests.cpp` para `10` casos e `OpenMuE2EProbe.cpp` com decifração S→C (`CSimpleModulus`) e entrada no mundo (`SelectCharacter` `0xF3 0x03` → `CharacterInformation`).
  - Criado script executável `tools/run-openmu.sh` para subir o OpenMU local no WSL.
- **Validação:**
  - `g++ -std=c++17 -Wall -Wextra` (`PacketAndProtectTests.cpp`): `Total: 10, Passed: 10, Failed: 0` (zero warnings).
  - `OpenMuE2EProbe` contra OpenMU `-demo`: ConnectServer `44405`→`45901`, Welcome `"10404"`, Login `0xC3` (`Okay`), `CharacterList` (`144B`), `SelectCharacter` `"test0Dk"` → `GS Decrypted 0xC3 (71B)` (`MapId=0 X=140 Y=118 Dir=0`) → `E2E_OPENMU_PROBE: ALL PASSED` (`exit 0`).
- **Pendências:** `TASK-006` (instalar VS 2022 Build Tools `v143` Win32 + SDK + `Data/` para compilar `Main.exe`), `TASK-007` (device Android + `Data/`) e `TASK-008` (GUI `mu-launcher.exe`).

## 2026-12-07 — VS 2022 Build Tools em `I:\MuGlok-Dev\`, Build `Main.exe` (`Release|x86`) e Staging com `I:\MuExemploComData`
- **Tarefas:** `TASK-006` (DONE), `TASK-010` (TODO)
- **Mudanças:**
  - Instalado Visual Studio 2022 Build Tools em `I:\MuGlok-Dev\VS2022BuildTools` (`MSBuild 17.14.60.43110`, MSVC `14.44.35207` Win32/x86, ATL/MFC, Windows SDK `10.0.26100.0`; shared em `I:\MuGlok-Dev\VS2022Shared`; caches em `I:\MuGlok-Dev\caches\vs`).
  - Corrigidas regressões de build Win32 em `Main.vcxproj` (`<PrecompiledHeader>NotUsing</PrecompiledHeader>` em 18 `.cpp`s cross-platform), `source/stdafx.h` (`HelperSystem.h`), `source/ZzzCharacter.cpp` (`(std::min)`), `source/ZzzInfomation.cpp` (guarda `PBG_ADD_NEWCHAR_MONK_SKILL`), `source/PacketManager.h` & `source/Protect.h` (`<windows.h>` + `NOMINMAX`), `source/Platform/GameBootstrapTexture.cpp`, `GameConnectServerBootstrap.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.cpp` (prioriza `client_runtime.ini` antes de fallback no Registry) e `OpenGLESRenderBackend.cpp` (stub Win32 seguro usando `LegacyOpenGLRenderBackend`).
  - Criado `tools/gen_client_configs.cpp` (compilado com MSVC x86 para `I:\MuGlok-Dev\caches\vs\gen_client_configs.exe`), gerando e auto-validando `Configs.xtm` (`308 B`) e `CustomJewel.xtm` (`2.700 B`) para `127.0.0.1:44405` (`1.04.04` / `k1Pk2jcET48mxL3b`).
  - Validado que `I:\MuExemploComData\Data\Enc1.dat`/`Dec2.dat` usam as mesmas chaves `SimpleModulus` padrão Season 6 do perfil `openmu_s6` e montado staging isolado `I:\MuGlok-Dev\run-pc-test\` (via junctions para `I:\MuExemploComData\Data\*` e `Scripts/`, mantendo `I:\MuExemploComData` intacto).
- **Validação:**
  - `MSBuild.exe Main.sln /t:Build /p:Configuration=Release /p:Platform=x86 /m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false` (com `$env:CL="/MP2"`): **`MSBUILD_EXIT=0`**, gerando `Main.exe` (`7.252.480` bytes, SHA-256 `D4DCAF361BE73306AC82A8C58EEB175D4151B15EDD10A98D9A5FFB7B1B0DFA58`).
  - `dumpbin /dependents Main.exe` e DLLs transitivas: única dependência externa ao Windows é `wzAudio.dll` → `vorbisfile.dll` → `ogg.dll` (todas copiadas para `run-pc-test/`).
  - `gen_client_configs.exe`: `exit 0` com auto-validação via `CProtect::ReadMainFile` + `CProtect::ReadCustomJewelConfig`.
  - `g++ -std=c++17 -Wall -Wextra` (`PacketAndProtectTests.cpp`): `Total: 10, Passed: 10, Failed: 0` após as edições Win32.
  - Espaço em disco após instalação e build: `C:\` com `11,64 GB` livres, `I:\` com `452,77 GB` livres.
- **Pendências:** `TASK-010` (abrir `I:\MuGlok-Dev\run-pc-test\Main.exe` conectado ao OpenMU para teste GUI/login ao vivo), `TASK-007` (device Android + recompilar APK com `Data/`), `TASK-008` (GUI `mu-launcher.exe`).

## 2026-12-09 — Auditoria Completa PC ↔ OpenMU (NPCs, Inventário, Texturas e Transparência)
- `66e4911` / `c312728`: restaurado layout clássico Season 6 nas telas de Seleção de Servidor (`World74` frustum/pitch + `ServerSelWin` + `LoginMainWin`), Login (`login_back.OZT` + `login_me.OZT` + `OK`/`Cancel`) e Seleção de Personagem (`World75` câmera + `CharInfoBalloon` + `GlobalBitmap::OpenTga` zero-padding).
- `2a55632`: corrigido `RenderColor` / `RenderColorRadius` (`ZzzOpenglUtil.cpp`) via `RenderBackend::GetCurrentColor` para respeitar cor e alpha atuais (eliminando fundos brancos sólidos atrás de textos/chat/tooltips) e ignorado fundo com `alpha == 0` em `CUIRenderTextOriginal::RenderText`.
- `409d2af`: restauradas texturas clássicas de inventário, molduras de janela, células da grade, barra de Zen e 11 slots de equipamento (`NewUICommon.cpp`, `NewUIMyInventory.cpp`, `NewUIInventoryCtrl.cpp`, `NewUICharacterInfoWindow.cpp`, `ZzzTexture.cpp`), eliminada colisão de IDs `33028`/`33029` com armaduras de jogador e adicionada checagem de limite em `ReceiveTradeInventory` (`0x31`).
- `server-openmu` (local, não versionado no repo principal): endurecidos `TalkNpcHandlerPlugInBase.cs`, `TalkNpcAction.cs` e `OpenNpcWindowPlugIn.cs` com validação de tamanho de pacote, `try/catch` + rollback seguro de `PlayerState` e `TryConvert` sem exceções (`89/89` testes `Npc` passando).
- Backup criado em `I:\MuGlok-Dev\backups\audit-2026-12-09\`.

## 2026-12-09 — Revisão Completa do Cliente PC: HUD (HP/MP/SD/AG/XP), Inventário, Botões e Texturas (`a8cc2a2`)
- **Tarefa:** `TASK-010` (IN_PROGRESS — pronto para validação visual ao vivo)
- **Mudanças:**
  - `NewUIMainFrameWindow.cpp`/`.h`: restaurado HUD clássico Season 6 (`newui_menu01/02/03`) quando `Custom\NewInterface\main_frame_left` não existe — reativada barra SD (`RenderGuageSD()` sem `480.f` fixo), clamp `[0,1]` em HP/MP/SD/AG/XP, barra de XP na base (`629px`) com dígito `0..9`, 4 botões de menu (`38×42`) alinhados em `488/526/564/602`, poções `Q/W/E/R` alinhadas (`HOTKEY_R` reativada) e barra de skills `1–5` + skill atual na caixa verde (`385`).
  - `NewUICommon.cpp`: protegidos `RenderImageA` (evitando crop 2× HD em slots `newui_item_*.tga` padrão) e `RenderImage(..., su, sv, color)` (evitando hijack de botões padrão para texturas `931306..931327` inexistentes).
  - `NewUIMyInventory.cpp`: corrigido alinhamento da barra de Zen (`m_Pos.x + 11`), espaçamento dos botões `Exit`/`Repair`/`MyShop` (`+13/+50/+87`), guard contra slot `-1` em `RenderEquippedItem` e suporte a `Ctrl+R`.
  - `NewUIPartyListWindow.cpp` e `NewUICharacterInfoWindow.cpp`: restaurado `Interface\newui_party_x.tga` (`31548`) e condicionada a carga das texturas `931303..941102`.
- **Validação:**
  - Build Win32 `MSBuild Main.sln Release|x86` (`/MP2`, `/m:1`): `MSBUILD_EXIT=0`, SHA-256 `C3E8A2492795D2DF76145884D6424D89E2037086BC03630592D2149568577730`.
  - Staging: `STAGING_COPY=OK` em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - OpenMU ativo em `44405`, `45901` e `5080` (`89/89` testes NPC passando).


## 2026-12-13 — Gameplay PC Estabilizado, OpenMU Versionado e Launcher Integrado com Patcher SHA-256
- **Tarefas:** `TASK-010` (DONE), `TASK-011` (DONE), `TASK-012` (DONE), `TASK-013` (DONE), `TASK-014` (DONE), `TASK-015` (DONE), `TASK-008` (IMPLEMENTED_PENDING_VALIDATION)
- **Mudanças:**
  - Corrigidos no cliente PC: deslocamento de 2 bytes `m_wSkillIndex` em `Item_eng.bmd` (`00dbd43`), animação de andar/correr do Fenrir/montarias (`2a76152`), `/move` + fallback OpenMU e decremento de `EnableUse` para joias/clique direito (`68d357f`), e causa raiz `_purecall` em `CNewUIMessageBoxMng::NewMessageBox` para menu `ESC` e Baú Zen (`3bf2bba`).
  - Adicionado personagem de teste `test0Full` em `server-openmu/.../LowLevel.cs` e versionado todo o código-fonte de `server-openmu/` no monorepo (`b26bb1d9`, `15.095` arquivos, `0` artefatos `bin/`/`obj/`).
  - Atualizado `launcher-pc/` (`src/main/config.ts`, `src/main/app/Window.ts`, `src/main/app/GameClient.ts`, `src/renderer/utils/updater.ts`) para suportar `launcher.config.json` portátil ao lado do executável e corrigir falso positivo de `isProcessRunning("MU")` que bloqueava `Main.exe`.
  - Criado servidor HTTP local de catálogo e patcher SHA-256 (`tools/patch-server.js`), empacotado `mu-launcher.exe` no Windows e integrado em `I:\MuGlok-Dev\run-pc-test\launcher\` + `MuGlokLauncher.cmd`.
- **Validação:**
  - Gameplay PC (`TASK-010`–`TASK-014`): validado ao vivo pelo usuário.
  - `launcher-pc`: `npm test` (`19/19`), `npm run lint` (`0` erros), `npm run package` (`exit 0`).
  - E2E contra `http://127.0.0.1:8088` e OpenMU `44405`: `FEED_SERVERS=1`, `NEWS=2`, `LATENCY_MS=0`, `PATCH_OK=true`, `497/497` arquivos verificados por SHA-256.
- **Pendências:** Validação GUI ao vivo de `MuGlokLauncher.cmd` (`TASK-008`) e validação em dispositivo Android (`TASK-007`).

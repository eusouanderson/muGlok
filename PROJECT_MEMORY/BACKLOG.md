# Backlog Persistente — MuGlok

> IDs estáveis (`TASK-XXX`). Não apagar tarefas concluídas ou canceladas silenciosamente.

## P0 — Crítico
Nenhuma pendência P0 aberta fora das tarefas P1 listadas abaixo (segredos e caches upstream já sanitizados em `af35d9f`).

- [x] `TASK-251` — Projeto MCP `tools/muglok-npc-mcp` para criar/mover/remover NPCs em coordenadas (live + PostgreSQL)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Criada API local loopback-only em `LocalNpcBuilderEndpoints.cs` (`http://127.0.0.1:5080/api/local/npcs/*`, bloqueada na porta pública `5081`) usando o pipeline nativo `EntityFrameworkContextBase` (salva no PostgreSQL e dispara hot-spawn imediato no OpenMU), mais servidor MCP stdio JSON-RPC 2.0 puro Python 3 em `tools/muglok-npc-mcp/` (`server.py`, `npc_service.py`, `cli.py`, `README.md`, `mcp_config.example.json`) com 6 tools e fallback offline para PostgreSQL.
  - **Critérios de aceite:** `test_npc_mcp` `6/6 OK`, `LocalNpcBuilderTests` `39/39 PASS` (com `PublicAccountRegistrationTests`), `PORT5081_NPCS_CODE=404` e `LIVE_MCP_E2E=PASS` (criou e removeu Hanzo #251 em Lorencia 130,128 ao vivo).

- [ ] `TASK-252` — Exibir mapa e coordenadas `(X, Y)` de forma discreta no HUD (PC & Android)
  - **Status:** IN PROGRESS (Awaiting Live Validation)
  - **Prioridade:** P1
  - **Descrição:** Adicionado `RenderDiscreetCoordsBadge()` em `NewUIMainFrameWindow.cpp` exibindo pill Obsidian & Gold discreta `Mapa (X, Y)` espelhada ao indicador de FPS nos 3 modos de HUD (Moderno, Clássico e Customizado).
  - **Critérios de aceite:** Em PC e Android, mapa e coordenadas atualizam em tempo real ao andar sem obstruir chat, inventário ou botões touch.

- [ ] `TASK-253` — Corrigir bug dos atalhos de poções `Q/W/E/R` exibindo só poção de vida
  - **Status:** IN PROGRESS (Awaiting Live Validation)
  - **Prioridade:** P0
  - **Descrição:** Causa raiz: `AccountInitializerBase.cs` criava `KeyConfiguration = new byte[30]` zerado; `WSclient.cpp` decodificava `0x00 + ITEM_POTION` como Apple (grupo de vida) sobrescrevendo Q, W e E (e `R` estava comentado em `WSclient.cpp`/`ZzzOpenData.cpp`). Criado `Platform/PotionHotkeyPolicy.h`, ativado `HOTKEY_R` com sentinela `0xFF`, e atualizado `AccountInitializerBase.cs` para inicializar slots vazios com `0xFF`.
  - **Critérios de aceite:** `PotionHotkeyPolicyTests` `7/7 PASS`; com poções no inventário, `Q=HP`, `W=MP`, `E=Antidote`, `R=SD` funcionam corretamente e salvam `0xFF`/customizações ao relogar.

- [ ] `TASK-254` — Criar `HudWidgetLayoutStore` (modelo de âncoras normalizadas + INI + testes C++17)
  - **Status:** BACKLOG
  - **Prioridade:** P2
  - **Descrição:** Base para HUD arrastável e ativar/desativar por widget conforme auditoria `docs/HUD_BUTTONS_AND_DRAGGABLE_AUDIT.md`.
- [ ] `TASK-255` — Modo "Editar Layout" arrastável + toggle ON/OFF por widget no Android
  - **Status:** BACKLOG
  - **Prioridade:** P2
  - **Descrição:** Integrar arraste com 1 dedo, snap 8px, barra inspetora e proteção anti-softlock em `MobileHudLayout`/`MobileTouchRouter`.
- [ ] `TASK-256` — Modo "Editar Layout" + arraste de badges e widgets leves no PC
  - **Status:** BACKLOG
  - **Prioridade:** P2
  - **Descrição:** Tornar `CoordsBadge`, `FpsBadge`, `BuffWindow`, `PartyList`, `ItemEnduranceInfo`, `MiniMap` e `Win32AutoHelperUi` arrastáveis e opcionais via `hud_layout.ini`.
- [ ] `TASK-257` — Camada `UiSkinRenderer` (Nine-Slice + atlas de ícones + design tokens unificados)
  - **Status:** BACKLOG
  - **Prioridade:** P2
  - **Descrição:** Unificar pintura de botões entre `EnhancedUiStyle` e `MobileHudOverlay` sem alterar hitboxes.
- [ ] `TASK-258` — Redesign visual dos botões Pré-Jogo, HUD Mobile e `MainFrame`
  - **Status:** BACKLOG
  - **Prioridade:** P2
  - **Descrição:** Substituir textos puros (`GLD`, `INV`, `ATK`) por ícones medievais + moldura Nine-Slice Obsidian & Antique Gold.
- [ ] `TASK-259` — Perfis de layout de HUD (`PvE/Farm`, `PvP`, `Compacto`) + reset seguro
  - **Status:** BACKLOG
  - **Prioridade:** P3
  - **Descrição:** Permitir alternar e restaurar perfis salvos no PC e no Android.

- [ ] `TASK-260` — NPCs de teste em Lorencia vendendo todos os 38 sets Ancient Full por 1 Zen
  - **Status:** IMPLEMENTED_PENDING_LIVE_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Criado plugin `AncientTestShopPricePlugIn` (`B7E1D944-5A23-4C81-9F60-2E31C8A41D90`) que define preço fixo de `1` Zen exclusivamente para mercadores com prefixo `"Ancient Full #"`. Criado `AncientTestShopBuilder` (empacotamento 2D `8×15` mantendo sets inteiros, nível máximo, Luck, Skill, Option `+16`, todas as 6 opções Excellent e Ancient Bonus máximo) e endpoints loopback-only `POST`/`DELETE /api/local/npcs/ancient-test-shops` (bloqueados com `404` em `5081`), expostos também no MCP `tools/muglok-npc-mcp` (8 tools). Implantados 6 NPCs em Lorencia (`141,135`..`151,135`, direção `South`) com 38 sets / 157 itens / 942 links Excellent.
  - **Critérios de aceite:** `AncientTestShopPricePlugInTests` `7/7 PASS`, `LocalNpcBuilderTests` + `PublicAccountRegistrationTests` `41/41 PASS`, Python MCP `6/6 OK`, `MUnique.OpenMU.Startup.csproj` Release `0 Warning(s), 0 Error(s)`, persistência verificada no PostgreSQL após restart do OpenMU (`157/157` itens carregados, zero `finds no place`, `5081=404`). Pendente validação de compra in-game pelo usuário.

- [x] `TASK-261` — Projeto MCP `tools/muglok-character-mcp` para editar personagens em uma conta
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Criada API loopback-only `LocalCharacterEditorEndpoints.cs` (`http://127.0.0.1:5080/api/local/characters/*`, bloqueada com `404` em `5081`, sem expor credenciais) usando reserva exclusiva `ILoginServer.TryReserveAccountAsync` (com `kickIfOnline` opcional) + servidor MCP stdio JSON-RPC 2.0 puro Python 3 em `tools/muglok-character-mcp/` (9 tools: `list_accounts`, `get_account_characters`, `get_character`, `list_character_classes`, `list_items`, `edit_character`, `add_item_to_character`, `remove_item_from_character`, `disconnect_account`) + fallback PostgreSQL somente-leitura + CLI e testes.
  - **Critérios de aceite:** `test_character_mcp` `5/5 OK`, `LocalCharacterEditorTests` + `LocalNpcBuilderTests` + `PublicAccountRegistrationTests` `52/52 PASS`, `MUnique.OpenMU.Startup.csproj` Release `0 Warning(s), 0 Error(s)`, `LIVE_CHAR_MCP_E2E=PASS` (leitura, edição idempotente `+1`/restore e round-trip add/remove item em `test0Dk`), `PUBLIC_5081_CHARS=404`.

- [ ] `TASK-249` — Botão `"Criar Conta"` na tela de login do cliente PC (`Main.exe`) e Android (`APK`)
  - **Status:** IN PROGRESS (Awaiting Live Validation)
  - **Prioridade:** P0
  - **Descrição:** Novo cliente multiplataforma `Platform/AccountRegistrationClient.{h,cpp}` (`WinHTTP` no Windows, ponte JNI `HttpURLConnection` em `MuNativeActivity.java` no Android, `usesCleartextTraffic=true`), leitura de `RegisterPort`/`RegisterUrl` em `GameClientRuntimeConfig.{h,cpp}`, painel compacto de cadastro (`Usuario`, `Senha`, `Confirmar`, status, `Criar`/`Voltar`) e preenchimento automático ao criar conta em `LoginWin.{h,cpp}` e `MobilePreGameLayout.{h,cpp}`.
  - **Critérios de aceite:** Jogador cria conta nova direto no login PC/Android, vê mensagem de sucesso, entra com 1 clique e consegue relogar após restart do servidor.

- [x] `TASK-248` — Endpoint público isolado `POST /api/public/register` na porta `5081` com rate-limit por IP
  - **Status:** DONE
  - **Prioridade:** P0
  - **Descrição:** `AccountWriteOperations.RegisterPublicAsync` + `PublicRegistrationEndpoints.cs` com middleware `UsePublicRegistrationPortIsolation` (bloqueia `/login`, `/accounts`, `/api/accounts` e qualquer rota não autorizada na porta `5081` com `404`), validação ASCII/BCrypt e rate-limit de `5 req/min` por IP.
  - **Critérios de aceite:** `PublicAccountRegistrationTests` `18/18 PASS`; E2E `curl` confirmou `404` em `/login`, `200` em `/api/public/register/health`, `201` no cadastro e `409` em duplicado.

- [x] `TASK-247` — Hardening de `SaveProgressAsync()` imediato (Baú, Joias e Árvore do Legado)
  - **Status:** DONE
  - **Prioridade:** P0
  - **Descrição:** `MoveItemAction.cs` (save imediato em entradas/saídas do Baú), `CloseNpcDialogAction.cs` (save imediato ao fechar Baú), `ItemModifyConsumeHandlerPlugIn.cs` (save imediato após upgrade com joia) e `ShadowCloneTrialManager.cs`/`LegacyTreeUpgradeNodePacketHandlerPlugIn.cs`/`LegacyTreeResetPacketHandlerPlugIn.cs` serializados via `player.SaveProgressAsync()`.
  - **Critérios de aceite:** `PersistenceHardeningTests` `4/4 PASS` (0 falhas).

- [x] `TASK-246` — Cluster PostgreSQL 17 local isolado (`5433`) e modo persistente padrão em `tools/run-openmu.sh`
  - **Status:** DONE
  - **Prioridade:** P0
  - **Descrição:** Criado `tools/pg-muglok.sh` (`~/.local/share/muglok-pgdata`, porta `5433`, credenciais locais fora do Git em `~/.config/muglok/pg.env` `chmod 600`, geração dinâmica de `ConnectionSettings.xml`) e atualizado `tools/run-openmu.sh` para subir em PostgreSQL persistente por padrão (mantendo `--demo` opcional).
  - **Critérios de aceite:** E2E real com criação de schema, cadastro de `smokepg1`, restart completo do OpenMU sem re-init e conta preservada em disco (`SMOKE_E2E=PASS`).

- [x] `TASK-245` — Migration EF Core e modelos compilados para `Character.LegacyTreeState`
  - **Status:** DONE
  - **Prioridade:** P0
  - **Descrição:** Criada `20261229150000_AddCharacterLegacyTreeState.{cs,Designer.cs}`, atualizado `EntityDataContextModelSnapshot.cs` e os 4 `CompiledModels/*/CharacterEntityType.cs` (`LegacyTreeState` `bytea` nullable).
  - **Critérios de aceite:** `CompiledModelTests` + `LegacyTree` + `ShadowClone` `49/49 PASS`; coluna `LegacyTreeState|bytea` confirmada via `psql` em `data."Character"`.

- [ ] `TASK-250` — *(Opcional)* Botão `"Criar Conta"` no `launcher-pc` (Electron)
  - **Status:** BACKLOG
  - **Prioridade:** P2
  - **Descrição:** Modal de cadastro no launcher reutilizando o mesmo endpoint `POST /api/public/register` na porta `5081`.

- [ ] `TASK-244` — Corrigir toque/hold-to-pick/arrasto entre Inventário, Equipamentos e Baú no Android
  - **Status:** IN PROGRESS (Awaiting Live Validation)
  - **Prioridade:** P0
  - **Descrição:** Corrigidas 6 causas raiz reais: (1) `CNewUIMyInventory` (`4.2f`) engolia toques fora do inventário quando `pPickedItem != NULL` em vez de repassar ao Baú (`2.2f`)/painéis secundários; (2) adicionado *hold-to-pick* `>= 250ms` parado em `MobileInventoryTouchPolicy.h` e `EquipmentWindowProcess()`; (3) ciclo completo `CreatePickedItem`→`RemoveItem`/`UnequipItem`→`HidePickedItem`→`SendRequest...` + reset completo de `VK_LBUTTON` em `GUARDAR`/`PEGAR`/`EQUIPAR`; (4) seleção e botões `DESEQUIP`/`GUARDAR`/`MOVER` para itens equipados + `CANCELAR` para item pego; (5) `ItemMove.cpp` não rouba mais `MouseLButtonDBClick` fora de Trade/Mix e ganhou timeout `1500ms`; (6) `CNewUIStorageInventory::SetPos` reposiciona grade/botões, `NewUISystem::Show(INTERFACE_STORAGE)` ressincroniza `GWidescreen` e `btnX >= 6`.
  - **Critérios de aceite:** No celular, segurar parado ou arrastar pega itens da bolsa/baú/equipamentos; arrastar da bolsa para o baú e vice-versa funciona sem engolir o clique; botões `DESEQUIP`/`GUARDAR`/`PEGAR`/`EQUIPAR`/`MOVER`/`CANCELAR` operam sem itens fantasma.

- [ ] `TASK-243` — Restaurar conectividade LAN do APK Android físico (`-ServerHost` + `OPENMU_RESOLVE_IP`)
  - **Status:** IN PROGRESS (Awaiting Live Validation)
  - **Prioridade:** P0
  - **Descrição:** Diagnosticado que `v0.1.0-alpha.41/42/43` foram empacotados sem `-ServerHost <LAN_IP>` (`assets/client_runtime.ini` com `127.0.0.1`) e o OpenMU iniciou sem `OPENMU_RESOLVE_IP=<LAN_IP>`. APK `v0.1.0-alpha.44` reempacotado com `-ServerHost` (fonte no Git preservada em `127.0.0.1`), `assets/client_runtime.ini` dentro do APK verificado via Python `zipfile`, firewall/portproxy Windows confirmados e OpenMU iniciado com `OPENMU_RESOLVE_IP`.
  - **Critérios de aceite:** Celular na mesma Wi-Fi local conecta ao ConnectServer (`44405`), seleciona servidor e entra no GameServer (`45901`).

- [ ] `TASK-242` — Duelo *Provação da Sombra* (Shadow Clone Trial) na Árvore do Legado
  - **Status:** IN PROGRESS (Awaiting Live Validation)
  - **Prioridade:** P1
  - **Descrição:** Ao derrotar qualquer um dos 14 chefes da Árvore do Legado pela primeira vez, em vez de conceder o ponto imediatamente, `ShadowCloneTrialManager` spawna `ShadowClonePlayer` (efêmero em memória, nome `S_<nome>` até 10 chars, aura PK vermelha, classe/equipamentos slots `0..11`/skills/`100%` dos atributos espelhados, sem poções, timeout `3 min`, leash `22` tiles). Somente o dono causa dano; zero penalidade PK; vencer o clone concede o(s) Ponto(s) atomicamente via `TryGrantBossKill` + `0xF3 0xE5`.
  - **Critérios de aceite:** Derrotar o chefe spawna o próprio clone; terceiros não causam dano; perder/timeout/deslogar limpa o clone sem bloquear o chefe; vencer o clone concede os pontos sem PK.

- [ ] `TASK-241` — Corrigir clone do herói e sumiço visual de equipamentos ao distribuir/resetar pontos da Árvore do Legado
  - **Status:** IN PROGRESS (Awaiting Live Validation)
  - **Prioridade:** P0
  - **Descrição:** `LegacyTreeUpgradeNodePacketHandlerPlugIn` e `LegacyTreeResetPacketHandlerPlugIn` chamavam `IUpdateCharacterStatsPlugIn.UpdateCharacterStatsAsync()`, disparando `0xF3 0x03` (`ReceiveJoinMapServer`) no meio do mapa — o cliente tratava como nova entrada em mapa, clonando o herói e zerando a exibição local do inventário até relogar. Substituído por `IUpdateStatsPlugIn` (`MaximumHealth`/`CurrentHealth`/`MaximumMana`/`CurrentMana`) + `SendInfiniteLevelSyncAsync()`.
  - **Critérios de aceite:** Ao upar nó ou resetar na janela `T`, nenhum clone aparece e os itens equipados permanecem visíveis sem precisar relogar.

- [ ] `TASK-240` — Níveis acumulativos e infinitos (`1 → 16.000.000`) no servidor OpenMU e cliente PC + Android
  - **Status:** IN PROGRESS (Awaiting Live Validation)
  - **Prioridade:** P1
  - **Descrição:** Removido o teto clássico nível `400` via `InfiniteLevelCurve.cs` (curva exata S6 em `1..400`, rampa `Int128` overflow-safe em `401..16.000.000`), gate `IsInfiniteLevelEnabled` (`MaximumLevel >= 400`), XP normal infinita + Master XP em paralelo para 3ª classe, clamping seguro `uint16` nos pacotes clássicos e extensão autoritativa `0xC1 0x3C 0xF3 0xE7` (`InfiniteLevelStore.{h,cpp}` + `WSclient.cpp` + `NewUIMainFrameWindow.cpp` + `NewUICharacterInfoWindow.cpp`).
  - **Critérios de aceite:** Personagens continuam ganhando XP, subindo `400 → 401 → 402 → ...`, acumulando pontos/atributos, mantendo Master Level ativo e exibindo nível/XP reais no HUD e na janela `C` (PC e Android).

## P1 — Alta
- [x] `TASK-004` — Compilar APK Android limpo no Windows e publicar GitHub Release `v0.1.0-alpha.1` (`arm64-v8a`)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Compilado `app-debug.apk` (`arm64-v8a`, sem `Data/`) em `C:\dev\mu-glok` com limite leve (`CMAKE_BUILD_PARALLEL_LEVEL=2`, `--max-workers=1`), validado (`apksigner verify`, `sha256sum`, inspeção ZIP) e publicado na GitHub Release `v0.1.0-alpha.1` (prerelease).
  - **Critérios de aceite:** Gradle `exit 0`; `apksigner verify` OK; `arm64-v8a` com `libmu_android_bootstrap.so` (`14.031.840` bytes); ausência de `Data/` e IPs antigos; tag `v0.1.0-alpha.1` e Release com `.apk` (`4.605.091` bytes) + `.sha256` verificados via `gh release view`.
  - **Nota de escopo:** Optou-se por `arm64-v8a` (Opção 1 aprovada pelo usuário) para evitar sobrecarga no host Windows (`EventLog 6008`); `armeabi-v7a` pode ser gerado futuramente em CI ou build leve dedicado.

- [x] `TASK-005` — Fase 3 (Marco 1): Adotar OpenMU (`.NET 10`), substituir stub `CSimpleModulus` no Android e validar E2E Login/CharList
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Instalado `.NET 10.0.404 SDK` no WSL (`/home/bob/.dotnet`), compilado `MUnique/OpenMU` (`e9662579f`), substituído o stub no-op de `CSimpleModulus` por `source/Platform/SimpleModulusPortable.cpp`, adicionados `3` novos testes unitários C++ (`8/8` passando) e executado `OpenMuE2EProbe` real sobre TCP contra OpenMU (`ConnectServer` `44405`→`45901`, `Login 0xC3` `Okay` e `CharacterList` `34B`/char).
  - **Critérios de aceite:** `.NET SDK` funcional; OpenMU compilado (`0` erros); `8/8` testes C++ passando com `-Wall -Wextra`; E2E `Login` + `CharacterList` aprovados sem stub.

- [x] `TASK-009` — Fase 3 (Marco 2): Alinhar perfil `Xor32Key`/`Version`/`Serial`/`SimpleModulus` compartilhado (PC + Android) e validar E2E até `EnterGame`
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Criado módulo compartilhado `source/Platform/ProtocolProfile.h/.cpp` (`roxgaming52` e `openmu_s6`), conectado em `StreamPacketEngine.h`, `PacketManager.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.*`, `Main.vcxproj`, `Main.vcxproj.filters` e `CMakeLists.txt`; adicionado script `tools/run-openmu.sh`; suíte offline expandida para `10/10` e `OpenMuE2EProbe` validou ciclo bidirecional até `SelectCharacter`/`CharacterInformation` (`0xC3 0xF3 0x03`, `MapId=0 X=140 Y=118 Dir=0`).
  - **Critérios de aceite:** Perfil OpenMU selecionável sem quebrar padrão upstream (`roxgaming52`); `10/10` testes C++ passando com `-Wall -Wextra`; E2E bidirecional até `EnterGame` verde contra OpenMU local.
  - **Nota de validação PC:** `Main.vcxproj` atualizado, mas compilação MSVC Windows segue bloqueada em `TASK-006` por falta de VS 2022 (`v143` Win32).

- [x] `TASK-010` — Fase 3 (Validação GUI PC): Executar `I:\MuGlok-Dev\run-pc-test\Main.exe` conectado ao OpenMU local e validar entrada em jogo, HUD, inventário e NPCs
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Validado ao vivo em `I:\MuGlok-Dev\run-pc-test\Main.exe` (`68d357f`) contra OpenMU local (`44405`/`45901`/`5080`) com `test0Full`: login, seleção de servidor/personagem, HUD clássico Season 6, textos sem fundo branco, itens 3D alinhados (`Item_eng.bmd` Season 6 `m_wSkillIndex` em `00dbd43`), pegar/mover/equipar itens, nomes de NPCs e abertura de Baú/lojas.
  - **Critérios de aceite:** Aprovado ao vivo pelo usuário em `2026-12-13`.

- [x] `TASK-011` — Corrigir animação de andar/correr do Fenrir e montarias (`GOBoid.cpp` / `ZzzOpenData.cpp`)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Corrigida chave `}` deslocada em `MoveBug()` (`GOBoid.cpp`) que deixava `PlayAnimation()` inacessível para Fenrir/Dark Horse/Uniria/Dinorant e corrigido `OpenTexture(MODEL_FENRIR_GOLD)` (`ZzzOpenData.cpp`) em `2a76152`.
  - **Critérios de aceite:** Validado ao vivo pelo usuário em `2026-12-13` (Fenrir andando/correndo corretamente).

- [x] `TASK-012` — Corrigir comando `/move` e teleporte de mapas (`NewUIChatInputBox.cpp` / `ZzzOpenData.cpp`)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Suporte a `/move <mapa>` e `/warp <mapa>` (case-insensitive, trim de espaços), fallback `movereq_eng.bmd` → `movereq.bmd` e fallback para `SendChat()` (OpenMU `MoveChatCommandPlugIn`) em `68d357f`.
  - **Critérios de aceite:** Validado ao vivo pelo usuário em `2026-12-13`.

- [x] `TASK-013` — Corrigir crash `_purecall` em caixas modais (`ESC` menu de sistema e depósito/saque de Zen no Baú)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Causa raiz encontrada via stack trace `[FATAL] _purecall` + `dumpbin /DISASM`: em `NewUIMessageBox.h:312`, `CNewUIMessageBoxMng::NewMessageBox(TContainer<T> container)` passava `container` por valor sem marcar `INSTANCE_REFERENCE` após transferir a posse para `m_pMsgBoxFactory`, então `~TContainer()` destruía `pMsgBox` imediatamente antes do retorno — deixando um ponteiro pendente em `m_vecMsgBoxes` que disparava `_purecall` em `CNewUIMessageBoxMng::Update()` ao clicar em Depositar/Sacar Zen ou apertar `ESC`. Corrigido com `container.SetInstState(INSTANCE_REFERENCE)` em `3bf2bba` + `allowKeyEvent` para `g_MessageBox` + proteção do pacote `0x81` de 12 bytes.
  - **Critérios de aceite:** Validado ao vivo pelo usuário em `2026-12-13` (menu `ESC` e depósito/saque de Zen no Baú funcionando sem crash).

- [x] `TASK-014` — Corrigir uso de joias em itens (upgrade) e clique direito em itens no inventário (`ZzzScene.cpp`)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Decrementado `EnableUse` a cada frame em `UpdateSceneState()` (`ZzzScene.cpp` em `68d357f`), eliminando o travamento permanente de `SendRequestUse` (`0x26`).
  - **Critérios de aceite:** Validado ao vivo pelo usuário em `2026-12-13`.

- [x] `TASK-015` — Versionar código-fonte e customizações do servidor `server-openmu/` no repositório principal
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Removido `server-openmu/` do `.gitignore` raiz (mantendo exclusões de `bin/`, `obj/`, `node_modules/`, `TestResults/`, `*.db` e `*.log`), removido `.git` aninhado e versionado o servidor OpenMU completo (`15.095` arquivos-fonte, `0` artefatos de build) incluindo todas as nossas correções (`TalkNpcAction.cs`, `TalkNpcHandlerPlugInBase.cs`, `OpenNpcWindowPlugIn.cs`, `LowLevel.cs` com `test0Full`) no monorepo `origin/main`.
  - **Critérios de aceite:** `server-openmu/src/` versionado e enviado para `origin/main` sem artefatos de build (`bin/`/`obj/`). Concluída em `2026-12-13`.

- [x] `TASK-016` — Corrigir decodificação de asas Season 6 no `ChangeCharacterExt` (`ZzzCharacter.cpp`)
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** OpenMU (`AppearanceSerializer.cs`) envia asas no formato Season 6 (`preview[5]` bits 2..3 = nível da asa `0..3`, `preview[9]` bits 0..2 = subtipo `1..7`, `preview[17]` bits 5..7 = small wings `1..6`), enquanto `ZzzCharacter.cpp` (`ChangeCharacterExt`) decodificava no formato legado 5.2 — fazendo personagens sem asa exibirem `Wings of Elf` (`MODEL_WING+0`) e `Wing of Storm` (`tier=3, sub=1`) exibir `Wings of Spirit` (`MODEL_WING+3`). Corrigido em `dda283080` sob `ProtocolProfileId::OpenMuSeason6` cobrindo todas as asas Lv1, Lv2, Lv3, Capas e Small Wings.
  - **Critérios de aceite:** Ao logar ou usar `/move`, o personagem exibe exatamente a asa equipada (ou nenhuma asa se o slot estiver vazio).

- [x] `TASK-007` — Fase 1: Validar APK em dispositivo/emulador Android real com assets `Data/` licenciados
  - **Status:** DONE (`2026-12-21`)
  - **Prioridade:** P1
  - **Descrição:** Empacotar APK com assets `Data/` (usando `I:\MuExemploComData\Data` como base licenciada) e testar boot, renderização OpenGL ES, UI inicial, teclado/IME e rede em aparelho/emulador Android real.
  - **Critérios de aceite:** App inicia em `NativeActivity` sem crash, carrega `client_runtime.ini` e exibe UI inicial sem artefatos críticos.
  - **Dependências:** `TASK-004` e dispositivo/emulador conectado via `adb`.
  - **Implementado (`2026-12-17`):** Diagnóstico no MuMu (`pid 2239`) identificou crash `SIGSEGV 0x3b8` em `CCharSelMainWin::Create()` (`CharactersClient == NULL`) + gate `IsBootstrapReadyForOriginalGameClient` bloqueado por falta de `config.ini`. Corrigido em `CharSelMainWin.cpp`, `LegacyLoginUiRuntime.cpp`, `android_bootstrap.cpp` e `AndroidGameInit.cpp`.
  - **Concluída (`2026-12-21`):** Validado ao vivo pelo usuário no MuMu Player conectado ao OpenMU local (`44405`/`45901` via `adb reverse`): boot, conexão, renderização e execução aprovados sem erros. Artefato final: `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.330.969.334` bytes, `SHA-256 72f76faef3b818aa159beb7acc6407cb4c5d8790556888a18984676e83215560`, `apksigner verify` OK, `libmu_android_bootstrap.so` `14.137.416` bytes / CRC `0xe4653f8a`, commit `bbf0acf9`).

- [x] `TASK-017` — Resolução do cliente configurável no launcher (`client_runtime.ini`)
  - **Status:** DONE (`2026-12-17`)
  - **Prioridade:** P1
  - **Descrição:** Escolher a resolução (e modo janela/fullscreen) no painel de opções do launcher deve adaptar a janela do `Main.exe` para esse tamanho na próxima abertura. O cliente C++ já lê `Resolution=`/`WindowMode=` de `client_runtime.ini` ao lado do `Main.exe` (`GameClientRuntimeConfig.cpp`, `ApplyResolutionMetrics`, presets `0..14`) e cria a janela com `window_width/window_height` (`Winmain.cpp`, `Win32PlatformWindow.cpp`); faltava ligar o launcher: o painel ainda gravava no registo (`DisplayDeviceModeIndex`, tabela divergente `0..15`) que este cliente não lê. Ligar o domínio `client-settings/` (`ResolutionPresets` canónico idêntico ao C++, `ClientRuntimeIniStore` atómico que preserva chaves de servidor/protocolo) aos handlers `get/save-client-config` em `Window.ts`, filtrar presets que não cabem no monitor atual (modo janela usa a área útil sem taskbar; fullscreen usa o ecrã) e remover a escrita no registo.
  - **Critérios de aceite:** (1) UI do launcher lista apenas resoluções que cabem no monitor para o modo selecionado (a atual nunca desaparece); (2) Save grava `Resolution=<idx>`/`WindowMode=<0|1>` em `client_runtime.ini` no diretório do cliente, preservando `ProtocolProfile`/`ConnectServerHost`/etc.; (3) testes `client-settings` + C++ `client-config` verdes; (4) validação GUI ao vivo no Windows (Play abre o MU no tamanho escolhido) antes de marcar `DONE`.
  - **Dependências:** `TASK-008`.
  - **Área/arquivos:** `launcher-pc/client-settings/`, `launcher-pc/src/main/app/Window.ts`, `launcher-pc/src/main/config.ts`, `launcher-pc/src/renderer/components/config-panel/`, `client-crossplatform/source/Platform/GameClientRuntimeConfig.cpp`, `client-crossplatform/test/client-config/`.
  - **Próxima ação:** Utilizador abrir `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd`, Opções → resolução/modo → **Save** → **Play** e confirmar o tamanho da janela do MU (e que `client_runtime.ini` ficou com `Resolution=`/`WindowMode=` escolhidos).
  - **Presets `15..17` (2026-12-13):** acrescidos `3440×1440`, `3840×2160`, `2560×1080` por pedido do utilizador (monitor 3440×1440). Testes C++ `7/7`, launcher `31/31` + `lint` 0 + `package` exit 0, `Main.exe` MSBuild exit 0 (SHA-256 `3f315b2b…`) instalado no staging (backup `backups\Main-b25c9e43.exe`), manifesto recarregado e conferindo. Falta validação GUI em 3440×1440 fullscreen.
  - **Bug descoberto na validação (2026-12-13):** o `tools/patch-server.js` montava o manifesto em memória na subida (14:25) com o `Main.exe` antigo e incluía `client_runtime.ini` nos arquivos de patch — ao dar Play, o patcher baixava o `Main.exe` novo, o SHA não batia com o manifesto velho, o patch falhava e o jogo nunca abria (e o INI seria revertido a cada Play). Corrigido: `client_runtime.ini` fora de `CORE_ROOT_FILES`, patch-server reiniciado (PID `9212`, manifesto `496` arquivos com SHA do `Main.exe` atual `b25c9e43…`, INI preservado com `Resolution=13`), e o novo `Main.exe` lançado direto ficou aberto (título `MuGlok Local`), depois fechado para o teste via launcher.
  - **Implementado (2026-12-13, aguardando validação GUI):** ligação completa launcher→INI (handlers em `Window.ts` via `ClientRuntimeIniStore`, UI filtrada por monitor/modo em `ConfigPanel`, removida escrita no registo e `utils.ts` de registry), tabela C++ `0..14` com taxa `altura/480`, testes C++ `6/6`, launcher `npm test` `30/30` (13 patcher + 6 server-directory + 11 client-settings) + `lint` 0 + `tsc --noEmit` 0, `npm run package` exit 0 (com `--openssl-legacy-provider`) e `Main.exe` recompilado via MSBuild (`exit 0`, `7.266.304` bytes, SHA-256 `b25c9e434926d367826576fd3d7c98691bf8430bcbf5ea7a98505966dd4c6f5d`) instalado em `I:\MuGlok-Dev\run-pc-test\` (anterior `3bf2bba` em `I:\MuGlok-Dev\backups\Main-3bf2bba.exe`). Ver `DEC-005` e `docs/CLIENT_RESOLUTION.md`.

- [x] `TASK-018` — Classes base faltantes na tela de criar personagem (MG, Dark Lord, Summoner e Rage Fighter)
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Na criação de personagem só apareciam as bases clássicas (Wizard/Knight/Elf). Faltavam 4 das 7 classes base: **Magic Gladiator, Dark Lord e Summoner** tinham botão mas desabilitado pelo gate de *character card* no cliente (`CharMakeWin::UpdateDisplay` desabilita via `g_CharCardEnable`, alimentado pelo pacote `0xDE 0x00` que o OpenMU só envia para contas com `UnlockedCharacterClasses` — contas normais/teste não têm), e **Rage Fighter** nem existia no build (`PBG_ADD_NEWCHAR_MONK` indefinido → `MAX_CLASS=6`, sem botão/enum). O servidor Season 6 já aceita criar as 7 bases (`CanGetCreated=true` em `CharacterClassInitialization.cs`; o byte `(classe<<4)` do cliente mapeia certo p/ os números de definição, RF=6→24). Escopo decidido pelo utilizador: **só as bases faltantes** — evoluções (SM/GM/BK/BM/ME/HE/DM/LE/BS/FM) continuam pelas quests.
  - **Critérios de aceite:** (1) tela de criação mostra as 7 bases habilitadas; (2) criar MG, DL, Summoner e Rage Fighter funciona end-to-end (personagem entra no mapa inicial); (3) build Windows `exit 0` e validação GUI pelo utilizador; (4) Android mantém 6 classes até portar/testar (`PBG_ADD_NEWCHAR_MONK` só em `_WIN32`).
  - **Dependências:** `TASK-017` (binário base).
  - **Área/arquivos:** `client-crossplatform/source/Defined_Global.h`, `CharMakeWin.cpp`.
  - **Plano:** habilitar `PBG_ADD_NEWCHAR_MONK` no Windows em `Defined_Global.h`; remover o bloqueio por character card em `UpdateDisplay()` (servidor já aceita as 7 bases); rebuild MSBuild + deploy no staging + `POST /reload` no patcher; validação GUI.
  - **Implementado (2026-12-13, aguardando validação GUI):** `PBG_ADD_NEWCHAR_MONK` + `_ITEM` + `_SKILL` ligados só em `_WIN32` (`Defined_Global.h`); gate de character card removido em `CharMakeWin::UpdateDisplay()` (MG/DL/Summoner sempre habilitados); correções para o bloco Monk compilar: `GetBaseClass`→`gCharacterManager.GetBaseClass` nos arquivos com blocos `#ifdef PBG_ADD_NEWCHAR_MONK*` (ZzzCharacter/ZzzObject/ZzzInfomation/MonkSystem/GMHellas/NewUI*/ZzzAI/ZzzInventory/CGFxMainUi/ZzzInterface), include de `CharacterManager.h` no `MonkSystem.cpp`, stub `hanguo_check3()` no Windows (`wsclientinline.h` + guarda em `Win32SecondaryStubs.h`), e compactação dos branches Monk em `ItemAngle` via helper `MonkItemAngle` (limite C1061 do MSVC). Build: travou 1x com `/MP2` (workers com CPU congelada; morto e recompilado sem MP) e depois **MSBUILD_EXIT=0**; `Main.exe` `7.507.456` bytes SHA-256 `f054669362c425baff1796e0678267e88dca6748fb2f41638390fe125b2ba119` no staging (backup `backups\Main-3f315b2b.exe`), manifesto recarregado conferindo; smoke test direto abriu na tela de login e fechou limpo. **Falta:** utilizador criar MG/DL/Summoner/Rage Fighter e entrar no jogo com cada um.

- [x] `TASK-019` — Remover botões custom do canto superior esquerdo do HUD (Menu/Settings/Discord)
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P2
  - **Descrição:** O HUD principal tinha botões customizados do RoxGaming no topo esquerdo (`NewUIHeroPositionInfo::Render`: Menu em x=0, Settings em x=24, Discord em x=48 abrindo `discord.com`; Helper/Macro atrás de `NEW_MUHELPER_ON` desligado). Remover render, handlers de clique/tooltips e o carregamento das imagens `btn_menu/btn_settings_v2/btn_discord/btn_playt/btn_pause`, sem engolir cliques na faixa. A classe continua registrada/atualizando posição (sem uso de render). Opções continuam acessíveis pelo ESC.
  - **Critérios de aceite:** build Windows exit 0; nenhum botão custom no topo esquerdo em validação GUI; clique no canto não fica preso em zona morta.
  - **Área/arquivos:** `client-crossplatform/source/NewUIHeroPositionInfo.cpp`.
  - **Implementado (2026-12-13, aguardando validação GUI):** removidos render/handlers/tooltips e loads das imagens dos botões em `NewUIHeroPositionInfo` (classe segue registrada e atualizando posição; `UpdateMouseEvent` não engole mais a faixa do topo esquerdo; include `iexplorer.h` removido). MSBuild exit 0; `Main.exe` SHA-256 `efd85180fbf5034ead5a9dc85dbab2ed3b6702a6aabc3960bd774c0b4c66d723` no staging (backup `backups\Main-f0546693.exe`), manifesto conferindo; smoke test de abertura OK.

- [ ] `TASK-020` — Botões `+` de distribuir pontos não aparecem na janela do personagem (tecla C)
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Ao apertar C, os botões de adicionar pontos (Strength/Agility/Vitality/Energy/+Command) não aparecem mesmo com pontos disponíveis. Causa: o caminho custom (`HasCustomCharInfoTextures`) exige `Data\Custom\NewInterface\stats_v2.jpg`, ausente neste Data; no caminho original, `CNewUICharacterInfoWindow::RenderButtons()` força `iCount=0` nos dois branches (Dark Lord e demais), enquanto `BtnProcess()` usa corretamente 4/5 — botões invisíveis mas clicáveis.
  - **Critérios de aceite:** com pontos disponíveis, os `+` aparecem nas 4 linhas (5 no Dark Lord) e o clique distribui o ponto; build exit 0 + validação GUI.
  - **Área/arquivos:** `client-crossplatform/source/NewUICharacterInfoWindow.cpp`.
  - **Implementado (2026-12-13, aguardando validação GUI):** `RenderButtons()` com `iCount=5` (Dark Lord) / `4` (demais), igual ao `BtnProcess()`. MSBuild exit 0; `Main.exe` SHA-256 `63386bc9482e3c5839e08f7f4ec0f2e8a8183333bc3eec6d22a1f7e6544f6081` no staging (backup `backups\Main-efd85180.exe`), manifesto conferindo; smoke test OK. **Falta:** utilizador confirmar os `+` com pontos disponíveis (personagem que acabou de subir de nível; nível 1 tem 0 pontos e os botões corretamente não aparecem).

- [x] `TASK-021` — Build Android: gerar novo APK com as mudanças atuais (resolução, classes base, HUD)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Recompilar o APK debug `arm64-v8a` no Windows (`I:\MuGlok-Dev\mu-glok`, modo leve `--max-workers=1`, `CMAKE_BUILD_PARALLEL_LEVEL=2`, `-PmuAutoSyncClientData=false` como no alpha `v0.1.0-alpha.1`) com as fontes atuais sincronizadas do monorepo (resolução 0..17, classes base MG/DL/Summoner habilitadas, botões `+` restaurados, HUD sem botões custom; Rage Fighter segue só Windows). Validar assinatura/conteúdo (`.so` arm64, sem `Data/`) e SHA-256.
  - **Critérios de aceite:** Gradle `exit 0`; `apksigner verify` OK; APK com `libmu_android_bootstrap.so` arm64; relatório com caminho/tamanho/hash. Instalação/teste em aparelho continua no `TASK-007` (sem device em `adb devices`); versão com `Data/` licenciados (1 GB) só sob pedido.
  - **Plano de validação:** mesmo do `TASK-004` (apksigner + inspeção ZIP + sha256).
  - **Concluída (2026-12-14):** APK gerado às 08:38 via build seguro da `TASK-022` (`tools/build-android-apk-safe.ps1`, jobs limitados — builds anteriores travavam/desligavam o PC): `MuGlok-android-v0.1.0-alpha.2-arm64-v8a-debug.apk` em `I:\MuGlok-Dev\releases\` (`4.620.067` bytes, SHA-256 `2b91f7a1946ae25a017874bf806caffdb06e028d080cacbc08d90944f8ebf842` + `.sha256`), `apksigner verify` exit 0 (v2), conteúdo conferido: `lib/arm64-v8a/libmu_android_bootstrap.so` (`14.067.248` bytes), `classes.dex`, sem `assets/Data/` (modo alpha). Build interrompido por restart do servidor em 13/12 foi retomado sem repetir o trabalho já compilado.
  - **Release publicada (2026-12-14):** novo APK gerado pelo script seguro (`BUILD SUCCESSFUL in 9m 49s`, `-NativeJobs 1`, incremento sobre o build anterior) e publicado como **GitHub Release prerelease `v0.1.0-alpha.2`** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.2) com APK (`4.620.063` bytes, SHA-256 `78ab7b637048e18cfe367232b51f424c436af16081d67c613288a6fb0c657845`) + `.sha256`, conferidos via `gh release view` (apksigner exit 0).

- [ ] `TASK-022` — Build do APK travando o PC no Windows: limitar carga, ABI padrão e JDK correto
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Causas: 2 ABIs (~838 compilações), Ninja sem limite (1 `clang++` por núcleo em 419 `.cpp`, alguns de 10–19 mil linhas), Gradle sem limite de workers, `java` do PATH = JDK 26 (`Unsupported class file major version 70`) e desligamentos súbitos (EventLog 6008 em 13/12 22:43/22:51/22:57). Correções: ABI padrão `arm64-v8a` (`-PmuAbis`), *job pools* do Ninja (compile=2/link=1, `-PmuNativeJobs`), `gradle.properties` (`workers.max=2`, `parallel=false`), CI com ABIs explícitas, e `tools/build-android-apk-safe.ps1` (checa RAM/disco, JDK 17–24 só no processo, `--no-daemon`, `BelowNormal`). Detalhes em `docs/ANDROID_BUILD_SAFE.md`.
  - **Validação feita:** `configureCMakeDebug[arm64-v8a]` via script = `BUILD SUCCESSFUL`, `GRADLE_EXIT=0`; `rules.ninja` com `depth = 2`/`1`; só `arm64-v8a` gerado; java em `BelowNormal`. **Build completo depois executado:** `assembleDebug` pelo script seguro gerou o APK da `TASK-021` às 08:38 de 14/12 (apksigner OK), sem novo travamento relatado — pendente só a confirmação do utilizador em uso normal.
  - **Risco residual:** se ainda desligar sem BSOD com 2 jobs, suspeitar de temperatura/fonte (hardware); usar `-NativeJobs 1`.
  - **Pendente menor:** o script lança `InvokeMethodOnNull` após `BUILD SUCCESSFUL` ao ler o exit code (`$proc.Handle`/arquivo de saída) — o APK sai certo mas o exit do PowerShell fica `1`; corrigir a leitura do exit file.
  - **Relacionada:** `TASK-021` (gerar o APK novo) deve usar este script.

- [x] `TASK-023` — Script seguro de build Android com opção de incluir `Data/` (`-WithClientData`)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** `tools/build-android-apk-safe.ps1` hoje fixa `-PmuAutoSyncClientData=false`. Adicionar `-WithClientData` (+ `-ClientDataDir` padrão `I:\MuExemploComData\Data`) que passa `-PmuAutoSyncClientData=true -PmuClientDataDir=<dir>` ao Gradle, mantendo limites de jobs/RAM do `TASK-022`. Espelhar em `I:\MuGlok-Dev\build-android-apk-safe.ps1`.
  - **Critérios de aceite:** build sem a opção continua alpha sem `Data/`; com a opção, `prepareMuClientDataAssets` copia o Data e o APK contém `assets/Data/**`.
  - **Concluída (2026-12-14):** `-WithClientData`/`-ClientDataDir` em `tools/build-android-apk-safe.ps1` (espelhado em `I:\MuGlok-Dev\` e no `mu-glok`), validado no build da `TASK-024`.

- [x] `TASK-024` — Build do APK completo com `Data/` (cliente jogável, `arm64-v8a`)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Gerar APK completo com o script seguro (`-WithClientData -NativeJobs 1`) a partir do espelho `I:\MuGlok-Dev\mu-glok` com fontes sincronizadas. APK esperado ~1 GB (Data 1.012 MB + `.so`).
  - **Critérios de aceite:** Gradle `BUILD SUCCESSFUL`; `apksigner verify` OK; ZIP com `assets/Data/**` + `lib/arm64-v8a/libmu_android_bootstrap.so`; artefato nomeado em `I:\MuGlok-Dev\releases\` com `.sha256`; publicação em release só sob pedido explícito.
  - **Dependências:** `TASK-023`.
  - **Plano de validação:** apksigner + inspeção ZIP (contagem/tamanho `assets/Data`) + sha256; instalação/boot/teste no emulador/aparelho é a `TASK-007`.
  - **Concluída (2026-12-14):** 1º build com `-ClientDataDir=I:\MuExemploComData\Data` gerou APK **sem** `Configs.xtm/CustomJewel.xtm` (gerados só no staging do PC; bootstrap Android exige `Data/Configs/Configs.xtm`) — refeito com `-ClientDataDir=I:\MuGlok-Dev\run-pc-test\Data` (staging com junctions p/ MuExemplo + `.xtm` gerados): `BUILD SUCCESSFUL in 5m 33s`, `MuGlok-android-full-arm64-v8a-debug.apk` em `I:\MuGlok-Dev\releases\` (`1.298.949.903` bytes, SHA-256 `c29eeda1912b3a6194cb9b8d090b14192b7713d5d051fc55c3b3f84c5cba833e` + `.sha256`), apksigner exit 0, ZIP: `19.183` entradas `assets/Data` (1,75 GB descompactado), `Configs.xtm`/`CustomJewel.xtm` presentes, `.so` arm64 presente. Publicação em release feita sob pedido em 2026-12-14: **GitHub Release prerelease `v0.1.0-alpha.3`** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.3) com APK (`1.298.949.903` bytes) + `.sha256`, conferidos via `gh release view`.

- [x] `TASK-025` — Visual e boot bugados no APK Android: taxas `SEASON3B::g_fScreenRate` + bootstrap de idioma (`Npcname(Eng).txt`), `fopen` case-insensitive e extração de manifest
  - **Status:** DONE (`2026-12-21`)
  - **Prioridade:** P0
  - **Descrição:** Além de `SEASON3B::g_fScreenRate` / taxa uniforme corrigidas no alpha.4, diagnóstico via `logcat` no MuMu (`127.0.0.1:16384`, PID `3059`) mostrou tela preta (~72s) + UI protótipo distorcida (`FALHA AO CONECTAR 127.0.0.1:44405` / `MU ECLIPSE`) causados por: (1) `GameLanguageAssetBootstrap.cpp` procurar só `NpcName_<lang>.txt` em vez de `Npcname(<lang>).txt` (Season 6), impedindo `InitializeOriginalGameClient()`; (2) `SimpleModulusPortable.cpp` chamar `std::fopen` contornando o wrapper Win32/Android, e ausência de resolução case-insensitive em `mu_android_fopen`; (3) `android/app/build.gradle` / `android_bootstrap.cpp` reextraírem 19.182 arquivos a cada inicialização por causa de `Thumbs.db`/`.bak`/dotfiles filtrados pelo `aapt2` e falta de gravação persistente do `mu_asset_manifest.txt`; (4) falta de sincronização de `APP_CMD_WINDOW_RESIZED` para `UpdateOriginalGameClientViewport` / `UpdateSurfaceSize()`.
  - **Critérios de aceite:** novo APK completo compila (script seguro), extração incremental rápida após 1ª execução, boot no aparelho/emulador exibindo cliente real sem tela preta prolongada nem distorção de UI/escala.
  - **Área/arquivos:** `source/CharSelMainWin.cpp`, `source/Platform/LegacyLoginUiRuntime.cpp`, `source/Platform/GameLanguageAssetBootstrap.cpp`, `test/client-assets/LanguageAssetBootstrapTests.cpp`, `source/Platform/AndroidWin32Compat.h/.cpp`, `source/Platform/SimpleModulusPortable.cpp`, `source/stdafx.h`, `source/Platform/AndroidEglWindow.h`, `source/Platform/AndroidGameInit.h/.cpp`, `source/ZzzInfomation.cpp`, `source/PhysicsManager.cpp`, `source/Platform/LegacyClientRuntime.cpp`, `source/CameraMove.cpp`, `source/ZzzBMD.cpp`, `source/GlobalBitmap.cpp`, `source/WSclient.cpp`, `source/WSctlc.cpp`, `android/app/build.gradle`, `android/app/src/main/cpp/android_bootstrap.cpp`, `android/app/src/main/assets/client_runtime.ini`, `tools/build-android-apk-safe.ps1`.
  - **Concluída (`2026-12-21`):** além das correções iniciais de bootstrap/assets/UI, foram corrigidos os bugs LP64 (`CameraMove.cpp`, `ZzzBMD.cpp`), input/teclado/`CUITextInputBox` (`AndroidWin32Compat`, `LegacyAndroidUiCompat`, `android_bootstrap.cpp`), overrides/socket não-bloqueante (`WSclient.cpp`, `WSctlc.cpp`), crash Bionic FORTIFY em `OpenMonsterScript` (`ZzzInfomation.cpp`: `strcpy`→`strncpy` + guard `MAX_MONSTER`), guards de ponteiro/limite em `CPhysicsClothMesh` (`PhysicsManager.cpp`) e `CopyVersionDigits` (`>= 7` para `"1.04.04"` em `LegacyClientRuntime.cpp`). `AndroidLp64AndInputTests.cpp` `9/9 PASS`; APK completo (`SHA-256 72f76faef3b818aa159beb7acc6407cb4c5d8790556888a18984676e83215560`, `apksigner verify` OK) **validado ao vivo pelo usuário** no MuMu Player (abriu, conectou ao OpenMU e rodou perfeitamente). Commits `e8a7f5e9` e `bbf0acf9`.

- [x] `TASK-026` — Rebranding visual All Seasons: imagens `image/` no launcher e no cliente (loading + título)
  - **Status:** DONE (`2026-12-17`, validado pelo usuário como funcional na entrega atual; melhorias visuais futuras como logo prata do login e nome do servidor ficam para refinamento posterior)
  - **Prioridade:** P2
  - **Descrição:** Aplicar as imagens da pasta raiz `image/` (`bg_glok.png` banner 1937×812 e `logo.png` emblema MU ALL SEASONS) no launcher (fundo `background.jpg` + logo `mu.png` em `App.tsx`, título da janela) e no cliente (imagem de loading via `LoadingScene` + título da janela `MuGlok All Seasons` em `Winmain::StartWindow`, substituindo o `WindowName` do MainInfo). Loading: nova imagem única `Data\AllSeasons\lo_allseasons.jpg` (subpasta nova só no staging `run-pc-test\Data`, sem escrever nos junctions p/ `MuExemploComData`). Android pausado por decisão do utilizador (builds EXE ganham a rebranding; APK só na próxima rodada Android).
  - **Critérios de aceite:** launcher empacotado com fundo/logo novos; cliente abre com título All Seasons e loading novo; servidores (OpenMU+patch) ativos ao final; screenshots do launcher e do cliente p/ conferência; release dos EXEs publicada pela regra da skill.
  - **Área/arquivos:** `image/`, `launcher-pc/src/renderer/assets/images/`, `launcher-pc/src/index.html`, `client-crossplatform/source/Winmain.cpp`, `ZzzScene.cpp`, `LoadingScene.cpp`, staging `run-pc-test\Data\AllSeasons\`.
  - **Implementado (2026-12-14, aguardando validação do utilizador):** launcher com fundo `bg_glok` (1600px) + logo emblemática com transparência por luminância + título `MuGlok All Seasons` + servidor renomeado `All Seasons` no catálogo/fallback (screenshot `screenshots\launcher-allseasons.png` conferido); cliente com título `MuGlok All Seasons` (override no `StartWindow`), boot (`BITMAP_TITLE+8`) e loading de mapa (`LoadingScene` tela cheia `BITMAP_TITLE+20`) usando `Data\AllSeasons\lo_allseasons.jpg` (subpasta nova só no staging, sem tocar junctions/originais) e logo de título `lo_logo_allseasons.jpg` nos slots +2/+3. Builds: launcher `package` exit 0, cliente MSBuild exit 0 (`Main.exe` SHA-256 `3520aded…`), manifesto recarregado. **Servidores ativados:** OpenMU (WSL, portas 44405/45901/5080) + patch 8088 (manifesto conferindo). Publicada release prerelease **`v0.1.0-alpha.6`** (Main.exe + Launcher-win64.zip + sha256s, assets conferidos). **Follow-up (2026-12-14):** utilizador reportou arte "MU Eclipse" ainda no boot — o fundo do título é mosaico de 6 tiles (`BITMAP_TITLE+8..13`), só o +8 tinha sido trocado. Corrigido: os 6 tiles carregam recortes `AllSeasons\lo_as_back4..9.jpg` (canvas 1280×854 fatiado) nos dois branches; rebuild MSBuild exit 0, `Main.exe` SHA-256 `604f6f2c…` no staging + manifesto conferindo; release **`v0.1.0-alpha.7`** publicada (assets conferidos). **Pendências visuais conhecidas:** logo prata MU na tela de login/seleção (sprite preso na criação — textura `.OZT` criptografada, override por código não pegou) e nome `Mu Eclipse-1` (vem do BD demo do OpenMU, não do código) — follow-up se o utilizador quiser 100%.
  - **Nomes do servidor (2026-12-14, DONE):** o nome do grupo vem de `Data\Local\ServerList.bmd` (XOR `FC CF AB`, struct grupo de 53B + descrição), não do BD — decodificado, renomeado `Mu Eclipse`→`All Seasons` no campo nome (32B), tela de login conferida por screenshot (`All Seasons-2`). A edição inicial passou pelo junction `Data\Local` e renomeou também o arquivo em `I:\Cliente ME - Medium\Data\Local\ServerList.bmd` (mesmo nome novo, reversível); em seguida o junction do staging foi substituído por cópia real isolada (35 MB) para edições futuras não vazarem. `Data/Local` já estava no manifesto do patcher (512 arquivos após restart), então clientes recebem o nome novo via patch.
  - **Follow-up loading branco (2026-12-14):** utilizador reportou tela de login branca e arte Eclipse no boot. Causa raiz das texturas novas: `CGlobalBitmap::OpenJpeg` **só abre `.OZJ`** (JPG com header de 24 bytes; nunca tenta o `.jpg` puro) — nossas `.jpg` em `AllSeasons\` falhavam (`LoadBitmap Failed` no `MuError.log`) e renderizavam quads brancos. Corrigido **sem rebuild**: criadas as `.OZJ` correspondentes (header 24B + JPEG) em `run-pc-test\Data\AllSeasons\` (log da sessão seguinte sem falhas AllSeasons) e `Data/AllSeasons` incluído nos subdirs gerenciados do `patch-server.js` (manifesto 512 arquivos). Validação visual final pendente do utilizador (ele fecha o jogo ao ver o branco, então a captura automatizada não passou da seleção de servidor).

- [x] `TASK-027` — Fundo preto na tela de seleção de servidor/login (desenhar arte All Seasons como backdrop 2D)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** A tela de seleção de servidor/login do cliente PC está com fundo preto (nenhum cenário aparece). A cena 3D do mundo WD_73 (`World74`) não renderiza visível neste Data (clear color preta em `MainScene`, câmera de tour sem geometria aparente), embora a seleção de personagem (WD_74) renderize. Correção: em `NewRenderLogInScene` (ZzzScene.cpp), após o `BeginBitmap()` do pass 2D, desenhar `BITMAP_TITLE+20` (arte All Seasons 800×600 já carregada) em tela cheia com crop cover p/ a proporção do canvas virtual, atrás da UI de login — independente da câmera 3D.
  - **Critérios de aceite:** build Windows exit 0; screenshot da seleção de servidor/login com arte All Seasons ao fundo (não preto nem branco); deploy no staging + manifesto conferindo; release dos EXEs pela regra da skill.
  - **Área/arquivos:** `client-crossplatform/source/ZzzScene.cpp` (`NewRenderLogInScene`).
  - **Concluída (2026-12-14):** backdrop desenhado após o `BeginBitmap()` da cena de login (crop cover da arte 800×600 sobre o canvas virtual) + faixa `BITMAP_TITLE` estendida de 13→21 slots no `_TextureIndex.h` (o slot +20 colidia com `BITMAP_MSG_WIN_INPUT`/delete_secret_number e a textura era descarregada — por isso o 1º build do backdrop não aparecia). Build: 2 tentativas abortadas por restart do servidor + erro C1033 de PDB travado (resolvido removendo `vc143.pdb` no espelho); final **MSBUILD_EXIT=0**, `Main.exe` SHA-256 `df35e311…` no staging, manifesto conferindo. Screenshots conferidos: boot com mosaico All Seasons e seleção/login com backdrop (sem preto/branco). OpenMU reativado (PID 2894, portas 44405/45901/5080 + admin 200) e patch 8088 ativos. Release prerelease **`v0.1.0-alpha.8`** publicada (Main.exe + sha256, assets conferidos).

- [ ] `TASK-028` — Primeiro usuário do Admin Panel não cria pelo modal: bootstrap admin via `OPENMU_ADMIN_USER/PASSWORD`
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Utilizador não consegue criar o primeiro usuário em http://127.0.0.1:5080 (setup mode sem admin; modal de criação em `/users` falha silenciosamente — sem erros no log do servidor; hipótese principal: senha < 12 chars, mínimo de `UserCreationParameters`, ou JS do modal). Contorno suportado pelo OpenMU: bootstrap admin por env vars `OPENMU_ADMIN_USER`/`OPENMU_ADMIN_PASSWORD` (`AdminPanelAuthExtensions.ApplyEnvironmentVariables`) ou seção `AdminPanel:Auth`. Implementação: env file fora do repo (`~/.config/muglok/admin.env`, sem segredo commitado) carregado por `tools/run-openmu.sh`; restart do OpenMU com o bootstrap; utilizador loga em `/login` e cria contas de jogo em `/accounts`.
  - **Critérios de aceite:** log de boot mostra bootstrap user configurado; login no painel com `admin` funciona (confirmado pelo utilizador); contas de jogo criadas pelo painel entram no cliente.
  - **Área/arquivos:** `tools/run-openmu.sh`, env local fora do repo.
  - **Implementado (2026-12-14, aguardando confirmação do utilizador):** env file `~/.config/muglok/admin.env` (600, fora do repo) com `OPENMU_ADMIN_USER=admin` + senha local; `tools/run-openmu.sh` carrega o arquivo se existir; OpenMU reiniciado (novo PID 12069) com log confirmando `A bootstrap admin panel user '"admin"' is configured` e portas 44405/45901/5080 ativas. Utilizador loga em http://127.0.0.1:5080/login com `admin` — modal de criação com senha <12 chars segue como hipótese da falha original (não investigada a fundo após o contorno).

- [ ] `TASK-029` — Personagem `mama` full (Fist Master) persistente na conta `eusou`
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Conta `eusou` (criada pelo Admin Panel em 2026-12-14, só em memória no demo) com personagem `mama` recém-criada (Rage Fighter). Pedido: deixá-la full total estilo `test0Full` — nível 400, Master 200, stats 32767, set Phoenix Soul +15+16 full exc, Phoenix Soul Star/Piercing Blade Glove, Cape of Overrule full opções, joias full exc, Gold Fenrir, 1B zen, todas as skills da classe — **persistente via initializer** (`TestAccounts/Eusou.cs`, pois o demo recria os dados a cada boot; a conta do initializer tem senha = nome da conta, `eusou`).
  - **Critérios de aceite:** build do servidor OK; restart do OpenMU sobe sem erro de initializer; login `eusou`/`eusou` mostra `mama` Fist Master 400 com gear completo no inventário.
  - **Área/arquivos:** `server-openmu/src/Persistence/Initialization/VersionSeasonSix/TestAccounts/Eusou.cs` (novo), `TestAccountsInitialization.cs`.
  - **Implementado (2026-12-14, aguardando confirmação no jogo):** initializer `Eusou` registrado no `TestAccountsInitialization` — conta `eusou` (senha = `eusou`, convenção dos initializers; substitui a senha criada pelo painel na sessão demo anterior) só com a `mama` Fist Master: nível 400, Master 200, stats base 32767, Phoenix Soul Star + Piercing Blade Glove +15+16+Full Exc, set Phoenix Soul (helm/armor/pants/boots — set não tem gloves) +15+16+Luck+Full Exc, Cape of Overrule full opções, joias full exc, Gold Fenrir, orbes/jewels/pots do template, 1B zen, todas as skills da classe (`AddAllSkills`), classes base desbloqueadas. Build com `-p:ci=true` (pula codegen/docs do PreBuild que exigem `npx`) exit 0; 1º boot crashou por gloves inexistente no set (corrigido); servidor reiniciado íntegro (bootstrap admin + portas OK). Servidor é demo em memória — o initializer recria a `mama` idêntica a cada boot.
  - **Correção (2026-12-14, pós-validação do utilizador):** 1ª versão ficou com itens invisíveis e magias bugadas — Phoenix Soul/armas RF não têm modelo neste Data e `AddAllSkills=true` divergia do template que funciona. Gear trocado para espelho exato do `test0Full` (Archangel Sword + Bone Blade, set Dragon Knight 29 completo, Wing of Storm) e `AddAllSkills` removido; rebuild + restart limpos (PID 24874). Aguardando reconfirmação visual no jogo.

- [ ] `TASK-030` — Gear RF correto na `mama`: modelos Phoenix Soul do cliente exemplo (`I:\RealMu`) + loads no cliente
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Utilizador colocou o cliente exemplo em `I:\RealMu` (modelos `Data\Item\*Male173.bmd`) e pediu os itens corretos do personagem copiados dele. O nosso cliente carrega armaduras de `Data\Player\<Peça>Male<NN>.bmd` e **não tem nenhum load registrado para o índice 73** (`ZzzOpenData` só vai até +61 nos ranges masculinos) — por isso Phoenix Soul (#73) ficava invisível mesmo com model/textura presentes. Passos: copiar `*Male173.bmd` do RealMu p/ `Player\*Male73.bmd` no staging (junction do `Player` substituída por cópia real — 42 MB — p/ não escrever no original), registrar `AccessModel` p/ +73 no bloco Monk, restaurar o gear RF no `Eusou.cs` (Phoenix Soul 73 s/ gloves, Phoenix Soul Star 35 + Piercing Blade Glove 34, Cape of Overrule 50 — `Wing50.bmd` já existe no staging), rebuild cliente+servidor, restart.
  - **Critérios de aceite:** build exit 0 nos dois; screenshot da seleção de personagem mostrando a `mama` com set Phoenix Soul visível; manifesto do patcher conferindo o novo `Main.exe`.
  - **Implementado (2026-12-14, aguardando confirmação visual do utilizador):** `Player` do staging isolado (cópia real, 960 arquivos — junction removido) + `*Male173.bmd` do RealMu copiados como `*Male73.bmd` (helm da variante `_gun`); `AccessModel` registrado p/ índice 73 em `ZzzOpenData` (bloco Monk); `Eusou.cs` com gear RF correto (Phoenix Soul Star 35 + Piercing Blade Glove 34, set 73 sem gloves, Cape of Overrule 50 — `Wing50.bmd` já existia; armas usam `SwordL/R33-35` já presentes). Builds: cliente MSBuild exit 0 (`Main.exe` SHA-256 `d6d63411…`, manifesto conferindo), servidor build exit 0 + restart limpo (PID 36179). Jogo deixado aberto na tela de login p/ o utilizador logar `eusou`/`eusou` e conferir a `mama` na seleção. Obs.: modelos em `Data/Player` não entram no manifesto do patcher (só Local+AllSeasons) — outros clientes só recebem via build completo do Data.
  - **Reversão por incompatibilidade (2026-12-14):** build `d6d63411` **travava no carregamento** (após `First Load Files OK`, CPU girando) com os `*Male73.bmd` do RealMu presentes; sem eles carrega até o login. Causa: modelos do RealMu são **BMD v15** (byte 3 = `0x0F`), nosso parser só lê v12 (`0x0C`). Arquivos movidos p/ `backups\player73\` (registros `AccessModel` mantidos — inofensivos sem os arquivos, prontos p/ modelos v12 futuros) e gear da `mama` **revertido p/ Dragon Knight/test0Full** (restaurado do commit `15577b8a`); servidor recompilado e reiniciado íntegro (PID 43178). Release alpha.9 (build com loads +73) segue válida; os modelos v15 **não** devem voltar ao staging.
  - **Gear final (2026-12-14, pedido do utilizador — set original mais forte da raça):** Phoenix Soul (#73) é o set RF mais forte no papel, mas invisível/travante neste cliente (modelos v15); o mais forte **visível** é o **Piercing (#61)** (def. 90/101, modelos `*Male61.bmd` v12 presentes + ranges de load já existentes em +59..61). `Eusou.cs` atualizado: Piercing helm/armor/pants/boots +15+16 full exc, Phoenix Soul Star (35) + Piercing Blade Glove (34), Cape of Overrule (50); servidor recompilado + reiniciado (PID 48844). Senha da conta via env `OPENMU_EUSOU_PASSWORD` (aplicada neste restart; painel-reset do utilizador seria sobrescrito — senha vigente = a do env file local).

- [x] `TASK-031` — Auditoria do cliente exemplo `I:\RealMu` vs MuGlok (inventário + compatibilidade + plano)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Inventário completo RealMu (IGC, mundos até 200, Item 3543 arq.) vs staging: modelos são em maioria **BMD v15** (parser atual só v12 — trava o loading, comprovado com `*Male73`), `item.bmd` com criptografia distinta, mundos novos sem enum/definições. Importados já os **147 arquivos v10/v12** que faltavam (Item 131, Player 1, Monster 15) com boot validado. Documento em `AUDITORIA_REALMU.md`.
  - **Critérios de aceite:** DONE — relatório com contagens por pasta/versão BMD, diffs de mundos/itens e plano em fases (tasks 032–035).

- [x] `TASK-032` — Suportar BMD v15 no cliente (parser nativo LEA-256 ECB)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Implementado suporte nativo a BMD `Version == 15` (`BMD\x0F`) com decodificação **LEA-256 ECB** (`source/Platform/BmdLea256.h/.cpp` integrado em `BMD::Open`/`BMD::Open2` do `ZzzBMD.cpp`, `Main.vcxproj`, `Main.vcxproj.filters` e `CMakeLists.txt`). Validado em todos os 3.555 modelos v15 do RealMu (paridade byte a byte em `Angel.bmd` v15×v12) + fix de índice 1-based do Phoenix Soul (`#73` → `*Male74.bmd` e `OpenTexture` em `ZzzOpenData.cpp`) + carregamento de inventário RF/Capas (`ZzzOpenData::OpenItems` chamando `g_CMonkSystem.LoadModelItem()`, `MODEL_WING+49/50`, `MODEL_SWORD+35` `Phoenix Soul Star` e `MODEL_ARMORINVEN_74` em `_enum.h`/`MonkSystem.cpp`/`ZzzInventory.cpp`/`ZzzObject.cpp`).
  - **Critérios de aceite:** Modelo v15 renderiza no cliente sem travar (personagem e inventário); regressão zero nos modelos v12 atuais.
  - **Validação (`2026-12-14`):** Validado ao vivo pelo usuário na conta `eusou` (`mama` com Phoenix Soul `#73` equipado + Piercing `#61` v15, Cape of Fighter e 4 garras RF visíveis no inventário; testes C++ `9/9 PASS`).

- [x] `TASK-033` — Itens além do Season 6 (pipeline automatizado RealMu → cliente + OpenMU)
  - **Status:** DONE
  - **Prioridade:** P2
  - **Descrição:** Implementado pipeline data-driven de importação de itens pós-Season 6 do `I:\RealMu`: módulo C++ `Platform/RealMuModelRegistry.{h,cpp}` integrado em `ZzzOpenData.cpp` (lê `Data\Local\RealMuModels.tsv` dinamicamente via `AccessModel`/`OpenTexture`, sem precisar editar C++ para próximos itens) e gerador `tools/import_realmu_items.py` que decodifica `I:\RealMu\Data\Local\item.bmd` (708B XOR `FC CF AB`), extrai `.bmd` v15 + todas as texturas `.OZJ`/`.OZT` referenciadas (incluindo subpastas `texture/`), grava `RealMuModels.tsv`, atualiza `Data\Local\Eng\Item_Eng.bmd` (84B com CRC `GenerateCheckSum2(..., 0xE2F1)` e sentinela `Kris=1x2, Bless=1x1`) e gera os parciais C# `RealMuImportedArmors.g.cs` + `RealMuImportedWeapons.g.cs` integrados em `Armors.cs` e `Weapons.cs`. Piloto de **9 itens** importado e estocado na conta `test0`/`test0` (`test0Full` em `LowLevel.cs`, slots disjuntos `12..35` e `68..75`): **Bloodangel Knight** (`7:98`, `8:98`, `9:98`, `10:98`, `11:98`) + **Bloodangel Sword** (`0:42`), **Blessed Divine Sword of the Archangel** (`0:51`), **Darkangel Sword** (`0:54`) e **Holyangel Sword** (`0:57`).
  - **Critérios de aceite:** item dropável/equipável/usável ponta-a-ponta (ícone, tooltip, inventário, aparência equipada, combate no servidor) sem erro de loader ou colisão de slots.
  - **Validação (`2026-12-14`):** Validado ao vivo pelo usuário na conta `test0` (`test0Full`, `v0.1.0-alpha.12`/`alpha.13`; testes C++ `10/10 PASS`, importador `exit 0`).

- [x] `TASK-034` — Mapas além do Season 6 (piloto: Swamp of Darkness `Map 83` / `World84`)
  - **Status:** DONE (`2026-12-18`, validado ao vivo em `v0.1.0-alpha.25`)
  - **Prioridade:** P2
  - **Descrição:** Implementado de ponta a ponta o mapa piloto pós-Season 6 **Swamp of Darkness (`Map 83` / `Data\World84` + `Object84`, `139/139` `.bmd` v12 sem texturas faltando)**:
    - **OpenMU (`VersionSeasonSix` + `GameServer`):** extraído e embutido [Terrain84.att](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/Resources/Terrain84.att) (`65.539` bytes) no `.csproj`; criado [SwampOfDarkness.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Maps/SwampOfDarkness.cs) registrado em [GameMapsInitializer.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/GameMapsInitializer.cs) com safezone central (`720` tiles), NPCs (`240` Safety Guardian/Vault + `253` Potion Girl Amy) e `22` áreas de spawn (`441..449`) em coordenadas caminháveis verificadas (`val == 0`); em [Gates.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Gates.cs), sincronizados os `12` target gates caminháveis (`350`, `406`, `419..428`), `13` enter gates oficiais das 5 alas + boss (`407..418`) + saída para Lorencia (`354` → gate `17`) e warp `49` (`Swamp_of_Darkness`, Lv `300`, `15.000` Zen); em [WarpGateHandlerPlugIn.cs](file:///home/bob/MuGlok/server-openmu/src/GameServer/MessageHandler/WarpGateHandlerPlugIn.cs), adicionado envio de `MapChangeFailedAsync()` quando um gate não existe no mapa (evitando silêncio do servidor).
    - **Cliente PC (`Main.exe`, `v0.1.0-alpha.25`):** criado [CustomMapRegistry.h](file:///home/bob/MuGlok/client-crossplatform/source/Platform/CustomMapRegistry.h) (`WD_83SWAMP_OF_DARKNESS = 83`, aceitação do header legado `123` nos arquivos `EncTerrain84.*`, nome `"Swamp of Darkness"`, limpeza `IsManagedCustomGateMap` em `OpenGateScript` para zerar gates antigos do `Data\Gate.bmd` no Mapa `83`, conjunto sincronizado `350, 354, 406..428` e warp `49`), integrado em [MapManager.h](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.h), [MapManager.cpp](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.cpp) (mantendo `MODEL_WARP` da saída para Lorencia `354` além dos portais nativos do `World84`), [ZzzInfomation.cpp](file:///home/bob/MuGlok/client-crossplatform/source/ZzzInfomation.cpp), [MoveCommandData.cpp](file:///home/bob/MuGlok/client-crossplatform/source/MoveCommandData.cpp) e [WSclient.cpp](file:///home/bob/MuGlok/client-crossplatform/source/WSclient.cpp) (`ReceiveTeleport` com `Data->Flag == 0` agora limpa `g_bWhileMovingZone` e `LoadingWorld` em caso de falha de teleporte).
    - **Regressão & Testes:** adicionados [CustomMapRegistryTests.cpp](file:///home/bob/MuGlok/client-crossplatform/test/client-assets/CustomMapRegistryTests.cpp) (`54/54` checks) e `SwampOfDarknessPilotMapIsConfiguredAsync` (valida todos os `13` `EnterGates` e caminabilidade integral de seus `TargetGates`) em [ExtendedClassesSkillsDataTest.cs](file:///home/bob/MuGlok/server-openmu/tests/MUnique.OpenMU.Persistence.Initialization.Tests/ExtendedClassesSkillsDataTest.cs).
  - **Critérios de aceite:** entrar no mapa via `/move`, andar/renderizar sem travar, sair pelo gate — validado em jogo.
  - **Validação parcial (`2026-12-18`):** Usuário validou `/move Swamp_of_Darkness`, renderização de `World84`/`Object84` e NPCs (`240`/`253`), reportando travamento ao entrar no portal (diagnóstico mostrou `Gate 407` residual do `Gate.bmd` + ausência de `MapChangeFailedAsync` no servidor + `LoadingWorld = 9999999` sem reset em `ReceiveTeleport`). Fix validado em testes: C++ (`CustomMapRegistryTests` `54/54 PASS`, `TipTextColorTests` `17/17 PASS`, `SkillScriptDecoderTests` `22/22 PASS`), OpenMU NUnit (`-m:1`, `MaxCpuCount=1`: `4/4 PASS, 0 Failed`, `15s`), OpenMU Release (`0 Error(s)`, `pid=114903`, `44405`/`45901`/`5080`), MSBuild `Global Release|Win32` (`/m:1`): `0 Error(s)`, `Main.exe` `7.529.472` bytes (`SHA-256 dd1658db...`), patcher `8088` reiniciado e prerelease `v0.1.0-alpha.25` publicada. **Falta:** reteste ao vivo pelo usuário nos portais de Swamp of Darkness e retorno a Lorencia.

- [ ] `TASK-035` — Skills além do Season 6 (lógica no servidor + efeitos no cliente)
  - **Status:** TODO
  - **Prioridade:** P2
  - **Descrição:** Para skills do RealMu fora das 387+172 do S6: definição + comportamento no OpenMU (`SkillsInitializer`/plugins), ações/efeitos no cliente (modelos v12 ou via TASK-032), aprendizado/uso validados por classe.
  - **Critérios de aceite:** skill aprendível e usável em jogo com efeito correto, sem crash de animação/ação.

- [x] `TASK-036` — Corrigir hijack do painel `TradeX` ("Extended exchange system") e bugs visuais do `CNewUITrade`
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Ao receber respostas padrão do OpenMU (`0x37` de 20B e `0x3C` de 4B), `WSclient.cpp` repassava sem checar o perfil/tamanho para `gTradeX.GCTradeResponseRecv`/`TradeXOkButtonRecv`, que liam bytes fora do pacote (`lpMsg->TradeX`/`tradeX`), abrindo por engano o painel RoxGaming quebrado `Extended exchange system` (`TradeX`) com texturas ausentes. Além disso, `SendRequestTrade` (`wsclientinline.h`) enviava 1 byte extra para o OpenMU e `NewUICommandWindow.cpp` passava `istradex = 1`. Corrigidos os guards `IsOpenMuSeason6Profile()`/tamanho (`WSclient.cpp`, `TradeX.cpp`, `wsclientinline.h`, `NewUICommandWindow.cpp`) e restaurado o layout clássico do `CNewUITrade` em `NewUITrade.cpp` (`IMAGE_TRADE_NICK_BACK`, `IMAGE_TRADE_LINE`, `IMAGE_TRADE_MONEY` alinhado em `m_Pos.x+11`, botão `IMAGE_TRADE_CONFIRM` 36×29 com alpha correto sem parâmetro extra `0`, texto de Zen alinhado sem sobrepor ícone, remoção de `Custom\NewInterface\btn_medium.jpg` ausente e do warp `SetCursorPos`).
  - **Critérios de aceite:** Solicitar/aceitar Trade entre dois jogadores no OpenMU abre o painel clássico Season 6 alinhado (nomes, Zen, botão Confirm, barras, sem telas azuladas/arco-íris do `TradeX`), troca itens/Zen e confirma ponta a ponta.
  - **Validação (`2026-12-14`):** Validado ao vivo pelo usuário entre personagens no `Main.exe` (`v0.1.0-alpha.13`).

- [x] `TASK-037` — Classe piloto #8: Grow Lancer / Mirage Lancer (`Class08`, índice `7`, `Number 28/29`) ponta a ponta
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Implementada a 8ª classe base **Grow Lancer** (e evolução Master **Mirage Lancer**) aproveitando nativamente o espaço de 5 bits do protocolo Season 6 (`28` = `0xE0`, `29` = `0xE8`, sem mudar formato de pacotes). No OpenMU: `CharacterClassNumber`, `CommonEnums`, `CharacterClasses` (`AllLancers`), `CharacterClassHelper`, `ClassGrowLancer.cs`, `CharacterClassInitialization`, skills core (`Defense`, `FallingSlash`, `Lunge`, `Uppercut`, `Cyclone`, `Slash`, `TwistingSlash`, `RagefulBlow`, `DeathStab`), asas compatíveis (`Wings.cs`) e personagem pronta `lancer` (`MirageLancer` Lv 400 full com `Bloodangel Lance`, `Lapid Shield`, set `Bloodangel Lancer #105`, `Wing of Storm` e set `Robust #91` + `Lapid Lance` no inventário) na conta `eusou` (`Eusou.cs`). No cliente C++ (`_WIN32`, `MUGLOK_ADD_GROWLANCER`): separado `MAX_BMD_CLASS = 7` (structs binárias em disco no `_struct.h`, `OpenItemScript` 84B + loader dinâmico `Data\Local\RealMuClassReq.tsv` em `Platform/RealMuModelRegistry.{h,cpp}`) de `MAX_CLASS = 8` em runtime (`_define.h`, `_enum.h`, `CharacterManager.cpp`, `CharMakeWin.cpp` com 8 botões alinhados e preview `NewFace08.bmd`, `ZzzOpenData.cpp`, `ZzzCharacter.cpp`, `ZzzObject.cpp`, `ZzzInfomation.cpp`, `ZzzInventory.cpp`, `NewUIMyInventory.cpp`, `CSItemOption.cpp`). `Data\Logo` isolado de junction e assets `NewFace08`/`*Class08`/`*Class308` + 13 itens exclusivos Grow Lancer importados no staging via `tools/import_realmu_items.py` (`22` itens no total).
  - **Critérios de aceite:** (1) Entrar na `lancer` (`eusou`) e ver set `Bloodangel Lancer #105`, `Bloodangel Lance`, `Lapid Shield`, skills e combate funcionando; (2) Criar uma nova `Grow Lancer` Lv 1 na tela de criação (botão + preview 3D `NewFace08`) e entrar em Lorencia.
  - **Validação (`2026-12-14`):** Validado ao vivo pelo usuário na conta `eusou` (`lancer` + criação de Grow Lancer Lv 1, `v0.1.0-alpha.14`).

- [x] `TASK-038` — Ajustar compatibilidade de sets e equipamentos aceitos pela Grow Lancer / Mirage Lancer
  - **Status:** DONE
  - **Prioridade:** P2
  - **Descrição:** Alinhada integralmente a compatibilidade de armas, escudos, asas, Fenrir e sets nativos da **Grow Lancer / Mirage Lancer** (`Class08`, índice `7`) entre OpenMU (`VersionSeasonSix`), `Item_Eng.bmd`, `RealMuClassReq.tsv` e staging `I:\MuGlok-Dev\run-pc-test`:
    - **Clássicos Season 6 e desync do Fenrir:** liberados para `CharacterClasses.AllLancers` `Rapier (0:2)` ([Weapons.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Weapons.cs)), escudos `Small (6:0)`, `Horn (6:1)`, `Kite (6:2)`, `Buckler (6:4)` e `Dragon Slayer (6:5)` ([Armors.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Armors.cs)) e `Small Wings of Satan (12:134)` ([Wings.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/Wings.cs)); corrigido em `tools/import_realmu_items.py` o requisito de `Horn of Fenrir (13:37)` para todas as classes estendidas (`7..15`) e tornada aditiva a geração de `RealMuImported*.g.cs` (preservando os `23` armamentos e `100` armaduras anteriores).
    - **Progressão nativa importada do `I:\RealMu` (`58` novos itens verificados em disco):**
      - `10` lanças: `Conmocion (3:14)`, `Pluma (3:15)`, `Vis (3:16)`, `Prickle (3:17)`, `Alacran (3:18)`, `Rectuus (3:22)`, `Russell Light (3:23)`, `Darkangel (3:24)`, `Holyangel (3:25)` e `Divine Lance of the Archangel (3:26)` (`12` lanças ao todo).
      - `8` escudos Lancer: `Pluma (6:30)`, `Alacran (6:31)`, `Vis (6:32)`, `Grace (6:40)`, `Constant (6:41)`, `Bloodangel Lancer (6:60)`, `Darkangel Lancer (6:61)` e `Holyangel Lancer (6:62)` (`9` escudos Lancer ao todo).
      - `8` sets completos (`40` peças): `Gru hill (#92)`, `Princie (#93)`, `Hirat (#94)`, `Sate (#95)`, `Grace (#148)`, `Constant (#149)`, `Darkangel Lancer (#145)` e `Holyangel Lancer (#157)` (`10` sets completos no total com `Robust #91` e `Bloodangel Lancer #105`).
      - Staging atualizado: `Item_Eng.bmd` (`CRC=0x090CC0E9`), `RealMuModels.tsv` (`181` entradas), `RealMuClassReq.tsv` (`343` entradas); OpenMU regenerado ([RealMuImportedArmors.g.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/RealMuImportedArmors.g.cs) com `148` definições e [RealMuImportedWeapons.g.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/RealMuImportedWeapons.g.cs) com `33` definições).
    - **Vitrine & Regressão:** `lancer` (`eusou`, [Eusou.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/TestAccounts/Eusou.cs)) equipada com `Bloodangel Lancer Shield (6:60)` + itens de teste na mochila (`Divine Lance of the Archangel 3:26`, `Small Shield 6:0`, `Dragon Slayer Shield 6:5`, `Lapid Shield 6:29`, `Grace Shield 6:40`, `Rapier 0:2`); adicionado teste `GrowLancerEquipmentCompatibilityIsSynchronizedAsync` em [ExtendedClassesSkillsDataTest.cs](file:///home/bob/MuGlok/server-openmu/tests/MUnique.OpenMU.Persistence.Initialization.Tests/ExtendedClassesSkillsDataTest.cs).
  - **Critérios de aceite:** Lista definida de sets/armas/escudos equipável normalmente em cliente e servidor sem desincronização de `RequireClass`.
  - **Validação (`2026-12-18`):** Auditoria cruzada `86/86` itens OpenMU × `Item_Eng.bmd` × `RealMuClassReq.tsv` (`0` desyncs); `dotnet test` (`ExtendedClassesSkillsDataTest|SkillMasterStoreDataTest`, `-m:1`, `MaxCpuCount=1`): **`4/4 PASS, 0 Failed`** (`15s` após restauração de `CommonEnums.cs`); `dotnet build Startup -c Release -m:1`: **`0 Error(s)`** (`1m 33s` incremental); OpenMU ativo (`44405`/`45901`/`5080`, `pid=91589`, zero erros de inicialização/itens; 1 aviso pré-existente de concorrência `CastleSiegePlugIn` em memória no boot); patcher `8088` recarregado (`515` arquivos / `46.092.219` bytes, SHA-256 conferido); e validação ao vivo confirmada pelo usuário (`"ta perfeito"`).

- [x] `TASK-042` — Revisão e ajuste completo de todas as skills das classes #8–#16 (etapa final)
  - **Status:** DONE
  - **Prioridade:** P2
  - **Descrição:** Sincronizadas todas as skills mapeadas em `docs/SKILLS_16_CLASSES_MAP.md` para as 9 classes estendidas (`#8 Grow Lancer` até `#16 Crusader`):
    - **OpenMU (`4c7adc70`):** atualizados `SkillsInitializer.cs`, `Orbs.cs` (Grupo 12), `Scrolls.cs` (Grupo 15), `RealMuImportedWeapons.g.cs` (`TripleShot (24)` em `4:42`/`4:48`), `FireBreath` para `All` e `ExtendedHeroAccountBase.cs`/`Herois.cs`/`Herois2.cs` (4–5 `InitialSkills` por herói em `herois`/`herois2`).
    - **Cliente & Staging (`tools/import_realmu_items.py` + `a77c585b`):** adicionada sincronização `--sync-class-reqs` gerando `269` entradas em `Data\Local\RealMuClassReq.tsv` (Orbs `12:*` + Scrolls `15:*` para `7..15`), bypass de flecha em `CheckArrow()` para `CLASS_GUNCRUSHER`, despacho de auto-attack/arma para `ClassIndex >= CLASS_GROWLANCER` e `DispatchExtendedClassSkill()` em `ZzzInterface.cpp`.
  - **Critérios de aceite:** Todas as classes `#8`–`#16` comprando no Thompson (`231`), aprendendo e conjurando suas skills mapeadas ao vivo sem erros ou regressões.
  - **Validação (`2026-12-18`):** `ExtendedClassesSkillsDataTest` + `SkillMasterStoreDataTest` (`2/2 PASS` em `-m:1` / `MaxCpuCount=1` à época; revalidado com `4/4 PASS` em `2026-12-18`); OpenMU Startup Release (`0 Error(s)`, portas `44405`/`45901`/`5080`, `OPENMU_ZERO_ERRORS`, `SKILL_MASTER_ZERO_OVERFLOW`); MSBuild `Release|x86` (`/m:1`) `MSBUILD_EXIT=0` (`Main.exe` `7.525.376` bytes, `v0.1.0-alpha.18`); patcher `8088` recarregado (`515` arquivos / `46.050.254` bytes); smoke test 12s aprovado (`SMOKE_ALIVE_12S=True`, `> Loading ok.`, `Success Receive Server List.`); e validação ao vivo nas contas `eusou` (`lancer`, `runewiz`), `herois` e `herois2` confirmada pelo usuário em `2026-12-18`.

- [x] `TASK-039` — Nível 2: Infraestrutura de 16 classes (`0..15`, `Number 0..63`) + Piloto Classe #9 (**Rune Wizard / Grand Rune Master**)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Expandido protocolo e cliente para até **16 classes base (`0..15`)** sem alterar tamanho de pacotes nem quebrar classes `0..7` (ver `DEC-006`):
    - **OpenMU (`server-openmu`):** `AppearanceSerializer.cs` grava bit 5 (`Number & 0x20`) no bit livre `0x10` de `target[17]`; `ShowCreatedCharacterPlugIn.cs` grava bit `0x01` em `span[18]` (`0xF3 0x01`); `CharacterClasses.All` corrigido para `-1L` (64 bits completos!); adicionados `RuneWizard = 32` e `GrandRuneMaster = 33` (`CommonEnums.cs`, `CharacterClassNumber.cs`, `CharacterClasses.cs` `1L<<32`/`1L<<33`, `CharacterClassHelper.cs`, `ClassRuneWizard.cs`, `CharacterClassInitialization.cs`), magias e pergaminhos em `SkillsInitializer.cs`/`Scrolls.cs`, asas (`WingsOfHeaven`, `WingsOfSoul`, `WingOfEternal`) em `Wings.cs` e slot 2 `runewiz` (`GrandRuneMaster` Lv 400 full) na conta `eusou` (`Eusou.cs`).
    - **Importador & Assets (`tools/import_realmu_items.py`):** estendida leitura de `rec[657:673]` (16 classes) no `item.bmd`, geração de `RealMuClassReq.tsv` para `7..15` (incluindo asas da Rune Wizard) e importação dos 13 itens da Rune Wizard (`Elemental/Bloodangel Rune Mace`, `Bloodangel Rune Wizard Shield`, sets `Rune Padded #116` e `Bloodangel Rune Mage #122`) → `35` modelos no `RealMuModels.tsv`, `CRC=0x5CCDB03B`. Copiados `NewFace09.bmd`, `*Class09.bmd`, `*Class309.bmd` e texturas `bell_*`/`HQskinClass*` do `I:\RealMu` apenas para o staging local.
    - **Cliente C++ (`client-crossplatform`, `3a7c70ca`):** criado codec puro `Platform/Class16Codec.h` + suíte `test/client-network/Class16ProtocolTests.cpp` (`12/12 PASS` em C++14 e C++17); definidas `MUGLOK_EXTENDED_CLASSES_16` e `MUGLOK_ACTIVE_CLASS_COUNT = 9`, `MAX_CLASS = 16`, `MODEL_BODY_NUM = 48` (preservando `MAX_BMD_CLASS = 7`); layout interno de `BYTE c->Class` trocado para `0x0F` base + `0x10` 2ª + `0x20` 3ª sem colisão em `enum CLASS_TYPE`, `CharacterManager.*`, `LegacyCharacterSceneCompat.cpp`, `LegacyAndroidGameCompat.h`, `LuaUser.h`, `LuaCharacter.h`, `NewUIMasterLevel.cpp`, `WSclient.cpp` (6 callers com `CharSet[17]`/`Equipment[16]`/`Data->Class & 0x01`), `ZzzOpenData.cpp`, `ZzzObject.cpp`, `ZzzCharacter.cpp`, `ZzzInfomation.cpp` (propagação de `allBaseClasses` para 16 classes), `ZzzInventory.cpp`, `NewUIMyInventory.cpp` (`nStat[16][5]`) e `CharMakeWin.cpp` (layout 2 colunas com 9 classes ativas prontas para 16).
  - **Critérios de aceite:** (1) Entrar em `runewiz` (`eusou`) e validar visual do corpo `Class309`, `Bloodangel Rune Mage #122`, `Bloodangel Rune Mace`, escudo, `Wing of Eternal` e spells; (2) Criar nova **Rune Wizard** Lv 1 na coluna esquerda da criação (`NewFace09`) e entrar no jogo sem regressão nas classes `0..7`.
  - **Validação (`2026-12-14` / `2026-12-15`):** Testes C++ `34/34 PASS` (`Class16ProtocolTests` 12/12, `RealMuModelRegistryTests` 13/13, `BmdV15DecryptionTests` 9/9); OpenMU Release `0 Error(s)` + portas `44405`/`45901`/`5080`; MSBuild `MSBUILD_EXIT=0` (`Main.exe` `7.524.352` bytes, `v0.1.0-alpha.15`); smoke test 12s aprovado. **Validado ao vivo pelo usuário** ("perfeito quase tudo funcionando só faltou as skills", com ajuste de skills adiado para `TASK-042`).

- [x] `TASK-041` — Ativação das classes restantes #10–#16 (`Slayer` .. `Crusader`) + contas vitrine `herois` e `herois2` (`v0.1.0-alpha.16`)
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Ativadas as 7 classes restantes para completar as 16 classes do projeto (`Slayer=36/37`, `GunCrusher=40/41`, `WhiteWizard=44/45`, `Mage=48/49`, `IllusionKnight=52/53`, `Alchemist=56/57`, `Crusader=60/61`):
    - **OpenMU (`server-openmu`, `314699f3`):** `CommonEnums.cs`, `CharacterClassNumber.cs`, `CharacterClasses.cs` (`AllSlayers..AllCrusaders`, `AllMasters`, `AllSecondClass`), `CharacterClassHelper.cs`, `ClassExtendedHeroes.cs`, `CharacterClassInitialization.cs`, alargamento `byte` → `short` em `ArmorInitializerBase.cs` e `AccountInitializerBase.cs` (sets `>= 256`), ajustes em `Weapons.cs` (dual-wield Slayer/IllusionKnight, Gun Crusher sem consumo de flecha, Cajados WhiteWizard/Mage/Alchemist) e `Wings.cs` (asas compatíveis). Contas vitrine `herois`/`herois` (`slayer`, `guncrush`, `whitewiz`, `lemuria`, `illusion`) e `herois2`/`herois2` (`alche`, `crusader` + 3 slots livres para criação Lv 1) em `ExtendedHeroAccountBase.cs`, `Herois.cs` e `Herois2.cs`.
    - **Importador & Staging (`tools/import_realmu_items.py`):** 87 novos itens + `RealMuModels.tsv` (`123` entradas), `RealMuClassReq.tsv` (`143` entradas), `Item_Eng.bmd` (`CRC=0xFF680DC4`) e assets `NewFace10..16`, `*Class10..16`, `*Class310..316` (+ texturas/alfas) copiados apenas para `I:\MuGlok-Dev\run-pc-test\Data\`.
    - **Cliente C++ (`client-crossplatform`, `9f41e153`):** `MUGLOK_ACTIVE_CLASS_COUNT = 16` em `Defined_Global.h`, `_enum.h`, `CharacterManager.cpp`, `CharMakeWin.cpp`, `ZzzInfomation.cpp` e `ZzzInventory.cpp`.
  - **Critérios de aceite:** (1) Validar os 5 personagens Lv 400 da conta `herois`/`herois` (`slayer`, `guncrush`, `whitewiz`, `lemuria`, `illusion`); (2) Validar os 2 personagens da conta `herois2`/`herois2` (`alche`, `crusader`) e criar personagens Lv 1 nos slots vazios.
  - **Validação (`2026-12-15`):** Testes C++ offline `34/34 PASS` (`Class16ProtocolTests` 12/12 C++14, `RealMuModelRegistryTests` 13/13, `BmdV15DecryptionTests` 9/9); OpenMU Release rodando limpo (`OPENMU_ZERO_ERRORS`, portas `44405`/`45901`/`5080`); MSBuild `Main.sln` `Release|x86` `MSBUILD_EXIT=0` (`Main.exe` `7.524.864` bytes, `v0.1.0-alpha.16`); patcher `8088` recarregado (`515` arquivos / `46.048.301` bytes); smoke test 12s aprovado (`SMOKE_ALIVE_12S=True`, `> Loading ok.`, `Success Receive Server List.`). **Validado ao vivo pelo usuário** ("a unica coisa que não funcionou é o npc de skills no bar do lado da lumen...").

- [x] `TASK-040` — NPC "Skill Master" em Lorencia (perto do bar) vendendo todas as skills do jogo
  - **Status:** DONE
  - **Prioridade:** P1
  - **Descrição:** Nova_loja em Lorencia junto ao bar (Lumen/Julia ~139–145,130–145): reaproveitada a definição 231 (Thompson, sem spawn em nenhum mapa S6) como "Skill Master" com `MerchantStore` gerado de **todos os itens que ensinam skill** (`Items.Where(Skill != null)` — orbs, livros/pergaminhos e armas-livro), spawn #28 em (143,142) no `Lorencia.cs` S6. Sem restart da sessão atual do utilizador até o build ficar pronto; restart derruba a sessão demo (contas recriadas pelos initializers, `eusou` mantida).
  - **Critérios de aceite:** servidor recompila (0 erros) e sobe limpo; NPC visível perto do bar em Lorencia; loja lista os itens de skill e comprar/aprender funciona em jogo (validação do utilizador).
  - **Implementado (2026-12-15, aguardando validação no jogo):** def 231 (Thompson, sem spawn em nenhum mapa S6) reaproveitada como "Skill Master" com `CreateAllSkillsStore` em `MerchantStores.cs` (1 item de cada definição com `Skill != null`, slots sequenciais); spawn #28 em Lorencia (143,142) ao lado do bar (Lumen/Julia). Build Release `-p:ci=true` exit 0; servidor reiniciado limpo (PID 12378, bootstrap admin OK, portas ativas); jogo aberto p/ o utilizador logar `eusou` e conferir o NPC/loja.
  - **Posição corrigida (2026-12-15):** utilizador não encontrou o NPC em (143,142) (geometria do bar) e pediu ao lado da Lumen **dentro** do bar — spawn movido p/ (147,147) ao lado do spawn dela (145,145, wandering). Modelo do 231 no cliente é `MODEL_DEVIAS_TRADER` (existe). Servidor recompilado + reiniciado limpo (PID 20833); aguarda confirmação visual/loja do utilizador.
  - **Ajuste loja/posição (2026-12-15):** spawn movido p/ (146,145) colado na Lumen dentro do bar; loja empacotada em grade 8-colunas first-fit (maior→menor) — grade do comerciante é 8×15=120 células, restam de fora só 4 armas-livro grandes (Bill of Balrog, Brova, Dragon Spear, Great Scythe; skills seguem disponíveis via orbs/livros). Servidor recompilado + reiniciado limpo (PID 26103).
  - **Posição final (2026-12-15):** utilizador não encontrou o NPC dentro do bar em (143,142) nem (146,145) — tiles enterrados na geometria do balcão (o cliente spawna o 231, modelo `MODEL_DEVIAS_TRADER` existe, sem erro no log). Spawn movido p/ **(141,151), na praça em frente à porta do bar** — visível ao sair/entrar no bar. Servidor recompilado + reiniciado limpo (PID 32423); aguarda confirmação do utilizador.
  - **Causa raiz encontrada (2026-12-15):** a Lumen é a definição **255** (`LumenTheBarmaid` em Version075), spawn #14 de Lorencia S6 em **(123,135)** — as posições anteriores foram derivadas do spawn do Sebastian (240 @147,145) e do Martin wandering (248 @6,145), não dela. Spawn #28 movido p/ **(124,136)**, 1 tile diagonal ao lado dela dentro do bar, mesma direção (SouthWest).
  - **Fix visual pergaminhos Rage Fighter (`2026-12-15`, `fcddb45c`, `v0.1.0-alpha.17`):** os 7 pergaminhos RF (`15:30`–`15:36`) ficavam invisíveis na loja/inventário/chão porque `ZzzOpenData::OpenItemTextures()` carregava as texturas de `MODEL_ETC+30..36`, mas `ZzzOpenData::OpenItems()` não chamava `AccessModel(..., "Data\\Item\\", "rollofpaper")`. Adicionado loop `_nRollIndex = 0..6` em `ZzzOpenData.cpp`; recompilado via `MSBuild Release|x86` (`/m:1`) com `MSBUILD_EXIT=0` (`Main.exe` `7.524.864` bytes, SHA-256 `7F8F58A9AFA7159556878C61CB6FBFDB944E461F4DF0C1C5A3179E3815BFBB30`), implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup `Main.exe.pre-alpha17.bak`), patcher `8088` recarregado (`515` arquivos / `46.048.301` bytes), smoke test 12s aprovado (`SMOKE_ALIVE_12S=True`, `> Loading ok.`, `Success Receive Server List.`, zero erros de `rollofpaper`) e publicado em `v0.1.0-alpha.17`. **Validado ao vivo pelo usuário** ("esta tudo correto até agora").

- [x] `TASK-044` — **CRÍTICO:** `Skill_eng.bmd` Season 6 (88B/registro) lido como 80B corrompe todas as skills em memória (nenhuma skill ataca/anima/dá dano)
  - **Status:** DONE (`2026-12-17`, validado ao vivo pelo usuário em `v0.1.0-alpha.20`/`alpha.21`; arquivo `57.204` bytes = `650 × 88` + `4` CRC2)
  - **Prioridade:** P0
  - **Descrição:** Causa raiz de "nenhuma skill ataca, anima ou dá dano" (log do OpenMU com zero erros/avisos no teste com `lancer`/`runewiz` — o cliente barrava antes de enviar pacotes). O `Data\Local\eng\Skill_eng.bmd` do staging (formato Season 6 Ep3 do Cliente ME - Medium) tem **88 bytes/registro** (`DWORD SkillBrand` 4B em vez de 1B + `BYTE SkillRank`, `BYTE ItemSkill`, `BYTE IsDamage`, `WORD Effect`), mas `SKILL_ATTRIBUTE` no cliente tem `sizeof = 80`. A checagem `(payload_size % Size) == 0` em `OpenSkillScript` passou por coincidência (57.200 é múltiplo de 88 e de 80), o loader avançou de 80 em 80 aplicando `BuxConvert(pSeek, 80)` na fase XOR errada (80%3=2 vs 88%3=1) e preencheu Mana/AG/Distance/Delay/Energy/Strength/Dexterity/SkillUseType com lixo binário para todo índice ≥ 1 — o disparo era barrado silenciosamente antes de animação/pacotes `0x19`/`0x1E`/`0x4A`/`0x4B`. Referências corretas decodificando como 88B: id 9 `Evil Spirit`, 39 `Ice Storm`, 41 `Twisting Slash`, 42 `Rageful Blow`, 43 `Death Stab`, 264 `Dragon Roar`. Mesmo tipo de divergência S6 já corrigido para `Item_eng.bmd` em `OpenItemScript`.
  - **Implementado (`2026-12-17`):** criado decoder header-only `Platform/SkillScriptDecoder.h` (`DetectSkillRecordSize` sondando o registro `#1` no offset 88 antes de cair p/ 80B + `DecodeSeason6SkillRecord88` mapeando todos os campos dos 88B p/ `SKILL_ATTRIBUTE` 80B) e integrado em `OpenSkillScript()` (`ZzzInfomation.cpp`) com log diagnóstico no `MuError.log`.
  - **Validação:** `SkillScriptDecoderTests.cpp` `22/22 PASS` (sintético 88B/80B + `Skill_eng.bmd` real do staging: IDs `1, 6, 9, 17, 39, 41, 42, 43, 65, 215, 232, 236, 260, 264, 265, 330, 385`); smoke test 30s do `Main.exe` (`MuError.log`: `> OpenSkillScript: Data\Local\Eng\Skill_Eng.bmd loaded 600/650 skills (record=88B, struct=80B)`).
  - **Área/arquivos:** `client-crossplatform/source/Platform/SkillScriptDecoder.h`, `client-crossplatform/source/ZzzInfomation.cpp`, `client-crossplatform/test/client-assets/SkillScriptDecoderTests.cpp`.
  - **Dependências:** nenhuma (desbloqueia TASK-042/TASK-043 para validação de combate ao vivo).

- [x] `TASK-045` — "Agility Bug": teto na velocidade efetiva de animação p/ personagens com 32767 AGI
  - **Status:** DONE (`2026-12-17`, validado ao vivo em `v0.1.0-alpha.20`/`alpha.21`)
  - **Prioridade:** P1
  - **Descrição:** Personagens full (`lancer`, `runewiz`, `mama`, `herois`, `herois2`) têm `BaseAgility = 32767` (`Eusou.cs`/initializers), gerando `AttackSpeed ≈ 2184..3640` e `MagicSpeed ≈ 1638..3640` em `CHARACTER_MACHINE::CalculateAttackSpeed`. Em `SetAttackSpeed` (`ZzzCharacter.cpp:759`), `PlaySpeed` soma `AttackSpeed * 0.004f`/`MagicSpeed * 0.004f` → 6,9–14,6 keyframes/tick: `BMD::PlayAnimation` termina a animação em 1 frame e volta ao idle (personagem parece parado/travado) e pula as janelas 3.0f/7.0f de `CMonkSystem::IsConsecutiveAtt` nas skills consecutivas de Rage Fighter (`Beast Uppercut`, `Chain Drive`, `Dragon Slasher`).
  - **Implementado (`2026-12-17`):** em `SetAttackSpeed()` (`ZzzCharacter.cpp`), aplicado `kMaxAnimSpeed = 300` (`clampedAttackSpeed` / `clampedMagicSpeed`) **apenas** no cálculo local de `PlaySpeed` (incluindo `RageAttackSpeed`), preservando intactos os atributos exibidos no cliente e servidor.
  - **Contorno parcial prévio no servidor (`2026-12-15`):** `BaseAgility` da `mama` (`Eusou.cs`) mantido em `1500` conforme pedido prévio do utilizador; `lancer`/`runewiz` seguem com `32767`.
  - **Critérios de aceite:** personagem full com 32767 AGI ataca com animação visível completa (sem snap p/ idle em 1 frame); skills consecutivas RF encadeiam corretamente; stats exibidos no servidor intactos.
  - **Dependências:** `TASK-044`.

- [x] `TASK-046` — `CheckSkillDelay` bloqueando skills com Delay > 0 fora do Dark Lord (Charisma)
  - **Status:** DONE (`2026-12-17`, validado ao vivo em `v0.1.0-alpha.20`/`alpha.21`)
  - **Prioridade:** P1
  - **Descrição:** Em `CSkillManager::CheckSkillDelay` (`SkillManager.cpp:125`), quando `Delay > 0` ainda havia a checagem `iCharisma > (Charisma + AddCharisma)` sem restringir a `CLASS_DARK_LORD`, bloqueando skills como `Electric Spike` (ID 65, Delay=5000, Charisma=340) em Grow Lancer, Gun Crusher e Crusader.
  - **Implementado (`2026-12-17`):** em `CSkillManager::CheckSkillDelay()` (`SkillManager.cpp`), checagem de `iCharisma` protegida sob `#ifdef MUGLOK_ADD_GROWLANCER` apenas quando `gCharacterManager.GetBaseClass(Hero->Class) == CLASS_DARK_LORD`.
  - **Critérios de aceite:** `Electric Spike` (65) e demais skills com Delay > 0 funcionam em Grow Lancer/Gun Crusher/Crusader; Dark Lord mantém a exigência de Charisma; cooldown (Delay) segue respeitado em todas as classes.
  - **Área/arquivos:** `client-crossplatform/source/SkillManager.cpp`.
  - **Dependências:** `TASK-044`.

- [x] `TASK-047` — Teste + build + deploy + release `v0.1.0-alpha.20` das correções TASK-044/045/046
  - **Status:** DONE (`2026-12-17`, `v0.1.0-alpha.20` validado ao vivo pelo usuário)
  - **Prioridade:** P1
  - **Descrição:** Etapa final do plano de correção das skills: (1) teste automatizado `SkillScriptDecoderTests.cpp` (`22/22 PASS`); (2) build incremental do `Main.exe` (`MSBuild /m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false`, `MSBUILD_EXIT=0`, `7.526.912` bytes, SHA-256 `459cb02503aa9bf331d67aeda7d0c51be3e85148e76e88632a63fb845a899faa`); (3) deploy em `I:\MuGlok-Dev\run-pc-test\Main.exe` + patcher `8088` atualizado (`515` arquivos / `46.051.790` bytes, manifesto conferido); (4) smoke test 30s (`SMOKE_ALIVE_30S=True`, `OpenSkillScript: Data\Local\Eng\Skill_Eng.bmd loaded 600/650 skills (record=88B, struct=80B)`, `Main Scene init success`); (5) publicação GitHub Release prerelease `v0.1.0-alpha.20` (`Main.exe` + `Main.exe.sha256`); (6) validação ao vivo de combate pelo utilizador (`lancer`, `runewiz`, `mama`, `herois`, `herois2`) fechando `TASK-042`..`TASK-047`.
  - **Critérios de aceite:** testes verdes (`22/22`); `MSBUILD_EXIT=0`; manifesto do patcher com o SHA novo; smoke OK; release alpha.20 publicada e conferida; validação de combate ao vivo registrada.
  - **Dependências:** `TASK-044`, `TASK-045`, `TASK-046`.
  - **Auditado e OK (não mexer):** protocolo C2S/S2C (`0x19`, `0x1E`, `0xDB`, `0x4A`, `0x4B`, `0xF3 0x11`, `0x26`, `0x27`) idêntico cliente×OpenMU; envio HP/Mana/AG no servidor com `.ToUInt16Clamped()` (`UpdateCharacterStatsPlugIn.cs`/`UpdateStatsPlugIn.cs`); `MonkSystem` e `DispatchExtendedClassSkill` (TASK-043) corretos.

## Programa de Planejamento MU ALL SEASONS (Prompts 01–07) — somente planejamento, nenhuma implementação autorizada

> Diretriz global (2026-12-15): este bloco é **exclusivamente planejamento**. Nenhuma task abaixo autoriza implementar funcionalidade, modificar código/banco/configuração, rodar migration ou alterar protocolo/pacotes. Entregáveis são relatórios/catálogos/planos. Toda informação deve ser classificada como `CONFIRMADO` / `PARCIAL` / `AUSENTE` / `DESCONHECIDO` / `RISCO`. Nenhuma etapa futura começa sem aprovação explícita (ver TASK-080). Escalas de prioridade deste programa: P0 segurança/funcionamento, P1 fundação, P2 importante, P3 expansão de conteúdo, P4 refinamento.

### Prompt 01 — Auditoria completa do projeto

- [ ] `TASK-048` — Auditoria de estrutura: servidor, cliente, linguagens, frameworks, persistência, comunicação e build/deploy
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Auditoria técnica
  - **Objetivo:** inventariar módulos, pontos de entrada, serviços, dependências e relacionamentos (servidor OpenMU, cliente C++, launcher, patcher, Android) sem propor mudanças.
  - **Estado atual:** DESCONHECIDO até a investigação (não inventar estruturas).
  - **Escopo permitido:** somente leitura de código/docs e relatório. **Fora do escopo:** qualquer alteração de código/config/dependência.
  - **Dependências:** nenhuma. **Habilita:** TASK-049..052.
  - **Riscos:** RISCO de conclusões apressadas por não localizar referência inicial — investigar antes de classificar como AUSENTE.
  - **Critérios de aceite:** relatório com mapa estrutural, linguagens/frameworks/bibliotecas, persistência, autenticação, comunicação cliente-servidor, protocolos/mensagens, build/deploy/execução, pontos de entrada e dependências; tudo classificado (CONFIRMADO/PARCIAL/AUSENTE/DESCONHECIDO/RISCO).

- [ ] `TASK-049` — Auditoria funcional de sistemas existentes (personagens, mapas, monstros, NPCs, itens, skills, combate, grupos, guildas, eventos, quests, admin)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Auditoria técnica
  - **Objetivo:** para cada sistema: nome, localização, responsabilidade, dependências, estado atual, uso, testes existentes, riscos de alteração e pontos de extensão segura (expandir > substituir).
  - **Estado atual:** DESCONHECIDO até a investigação; quests/classes #8–#16 têm itens parciais em tarefas anteriores apenas como referência histórica, a reconfirmar no código.
  - **Escopo permitido:** leitura e relatório. **Fora do escopo:** propor implementação ou refatoração executável nesta etapa.
  - **Dependências:** TASK-048.
  - **Riscos:** RISCO de declarar sistema ausente sem busca completa (incluir plugins e sistemas legados).
  - **Critérios de aceite:** tabela por sistema com os campos acima + seção de sistemas incompletos/ausentes e funcionalidades que não podem ser quebradas.

- [ ] `TASK-050` — Auditoria de banco de dados e persistência (entidades, relacionamentos, transações, integridade, backup)
  - **Status:** PLANEJADA | **Prioridade:** P0 | **Sistema:** Auditoria de dados
  - **Objetivo:** mapear entidades/tabelas/coleções, índices, identificadores, persistência de personagem/item/progresso, transações, integridade, histórico e estratégia de backup; indicar o que pode atender novos sistemas e o que exigiria expansão planejada.
  - **Estado atual:** PARCIAL conhecido apenas em alto nível (demo em memória + inicializers); modelo real a confirmar no código/migrations.
  - **Escopo permitido:** leitura de entidades/migrations/config; nenhum acesso destrutivo, nenhuma migration. **Fora do escopo:** alterar schema/dados.
  - **Dependências:** TASK-048.
  - **Riscos:** RISCO de persistência inconsistente em sistemas futuros que gravem progresso/recompensas.
  - **Critérios de aceite:** relatório de dados com ER textual, pontos de transação/integridade, gaps p/ quests/progressão e estratégia de backup avaliada.

- [ ] `TASK-051` — Auditoria de segurança (autoridade do servidor, duplicação, manipulação de XP/Zen/progresso, concorrência, abuso de eventos)
  - **Status:** PLANEJADA | **Prioridade:** P0 | **Sistema:** Segurança
  - **Objetivo:** avaliar validação server-side, superfície de duplicação de itens, exploração de recompensas, manipulação de experiência/Zen/progresso, corridas/concorrência e abuso multiplataforma — sem testes invasivos.
  - **Estado atual:** DESCONHECIDO até a investigação.
  - **Escopo permitido:** leitura de handlers/validações e relatório de riscos. **Fora do escopo:** exploits, testes invasivos, correções de código nesta etapa.
  - **Dependências:** TASK-048, TASK-049.
  - **Riscos:** RISCO alto se sistemas futuros (quests/recompensas) replicarem padrões inseguros existentes.
  - **Critérios de aceite:** relatório com vetores investigados, classificação por risco, evidências no código e recomendações de planejamento (sem implementar).

- [ ] `TASK-052` — Auditoria de testes e relatório consolidado de maturidade técnica (Prompt 01, entregável final)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Auditoria técnica
  - **Objetivo:** inventariar testes unitários/integração/comunicação/persistência/regressão/performance, ferramentas de diagnóstico e cobertura; consolidar o relatório Prompt 01 em 13 seções (arquitetura, servidor, cliente, BD, sistemas, incompletos, ausentes, dependências, pontos críticos, riscos, intocáveis, oportunidades, dúvidas) + maturidade técnica.
  - **Estado atual:** DESCONHECIDO até a investigação (suítes existentes citadas em tarefas anteriores devem ser reconfirmadas).
  - **Escopo permitido:** leitura/inventário e relatório. **Fora do escopo:** criar/alterar testes ou rodar suites que alterem estado.
  - **Dependências:** TASK-048..051.
  - **Riscos:** RISCO de tratar teste ignorado/desativado como aprovado.
  - **Critérios de aceite:** relatório final do Prompt 01 aprovado como base factual p/ os Prompts 02–07; nenhuma afirmação sem classificação.

### Prompt 02 — Inventário universal do universo MU

- [ ] `TASK-053` — Catálogo de classes e evoluções (identidade, requisitos, skills, equipamentos, NPCs, limitações)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Conteúdo/Classes
  - **Objetivo:** catalogar todas as classes/evoluções da versão confirmada pela auditoria (incl. estendidas #8–#16 quando confirmadas), diferenciando confirmado × planejado × pesquisa necessária.
  - **Estado atual:** PARCIAL (histórico em tarefas anteriores); revalidar contra o código auditado.
  - **Escopo permitido:** levantamento documental/técnico. **Fora do escopo:** implementar classe/skill/evolução.
  - **Dependências:** TASK-049, TASK-052.
  - **Critérios de aceite:** catálogo por classe com campos do prompt e dependências técnicas/limitações classificadas.

- [ ] `TASK-054` — Catálogo de mapas (existentes, parciais, ausentes, eventos, bosses, PvP, conexões e requisitos)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Conteúdo/Mapas
  - **Objetivo:** mapear mapas e planejar por mapa história, NPCs, monstros, bosses, quests, recursos, segredos, eventos e recompensas — sem inventar mapas "oficiais".
  - **Estado atual:** DESCONHECIDO até cruzar auditoria × definição no servidor/cliente.
  - **Escopo permitido:** levantamento e plano. **Fora do escopo:** criar mapa/gate/spawn.
  - **Dependências:** TASK-049, TASK-052.
  - **Critérios de aceite:** catálogo com disponibilidade classificada e ficha planejada por mapa.

- [ ] `TASK-055` — Catálogo de NPCs (comércio, evolução, quests, eventos, equipamentos, serviços, história, facções, secretos)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Conteúdo/NPCs
  - **Objetivo:** inventariar NPCs existentes por função e planejar quais podem receber novas responsabilidades sem comprometer as atuais.
  - **Estado atual:** PARCIAL (ex.: Skill Master 231/TASK-040); inventário completo a confirmar.
  - **Escopo permitido:** leitura de definições/spawns e plano. **Fora do escopo:** alterar NPC/loja/diálogo.
  - **Dependências:** TASK-049, TASK-054.
  - **Critérios de aceite:** catálogo classificado por tipo com funções atuais, extensões possíveis e riscos.

- [ ] `TASK-056` — Catálogo de monstros e bosses (comuns, raros, invasão, world bosses, eventos, exclusivos planejados)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Conteúdo/Monstros
  - **Objetivo:** catalogar criaturas e prever usos em quests/eventos/desafios/progressão.
  - **Estado atual:** DESCONHECIDO até a investigação das definições/spawns.
  - **Escopo permitido:** levantamento e plano. **Fora do escopo:** criar/alterar criatura ou spawn.
  - **Dependências:** TASK-049, TASK-054.
  - **Critérios de aceite:** catálogo com identificadores conhecidos, origem, disponibilidade e usos planejados.

- [ ] `TASK-057` — Catálogo de itens e equipamentos (armas, sets, shields, wings, pendants, rings, pets, montarias, ancient/excellent, crafting, relíquias, missão)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Conteúdo/Itens
  - **Objetivo:** catalogar por categoria com dependências entre itens e sistemas existentes (incl. grupos/importados já confirmados na auditoria).
  - **Estado atual:** PARCIAL (pipelines/grupos em tarefas anteriores); reconfirmar no código.
  - **Escopo permitido:** levantamento documental. **Fora do escopo:** criar item/alterar grupos/requisitos.
  - **Dependências:** TASK-049, TASK-052.
  - **Critérios de aceite:** catálogo com IDs/grupos conhecidos, disponibilidade, origem e dependências técnicas.

### Prompt 03 — Arquitetura dos novos sistemas

- [ ] `TASK-058` — Arquitetura da Quest Engine (tipos de missão, objetivos sequenciais/paralelos/condicionais, eventos de progresso)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Quest Engine
  - **Objetivo:** desenhar motor capaz de missões principais/secundárias/diárias/semanais/repetíveis/secretas/cooperativas/guilda/evento/endgame e objetivos (matar, coletar, entregar, falar, visitar, fabricar, equipar, PvP, participar de evento, sobreviver…), reutilizando o existente.
  - **Estado atual:** DESCONHECIDO até TASK-049 confirmar se há sistema de quests (legado ou plugins) reaproveitável.
  - **Escopo permitido:** desenho de arquitetura/entidades/interfaces/eventos. **Fora do escopo:** código, schema, migration.
  - **Dependências:** TASK-049, TASK-050, TASK-053..057.
  - **Riscos:** RISCO de duplicar sistema legado existente; RISCO de autoridade do cliente sobre progresso.
  - **Critérios de aceite:** documento de arquitetura com responsabilidades, entidades, relacionamentos, persistência, interfaces, eventos, segurança, testes futuros e migração necessária (se houver).

- [ ] `TASK-059` — Arquitetura de progressão (classe/evolução, maestria, prestígio, títulos, conquistas, coleções, reputação, facções, endgame)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Progressão
  - **Objetivo:** planejar progressão preservando balanceamento PvP/PvE e reutilizando level/master existentes confirmados na auditoria.
  - **Estado atual:** PARCIAL (level/master existem); prestígio/títulos/conquistas/reputação a classificar na auditoria.
  - **Escopo permitido:** desenho. **Fora do escopo:** alterar regras de XP/level/master.
  - **Dependências:** TASK-058, TASK-053.
  - **Critérios de aceite:** arquitetura com entidades, regras, anti-exploit por autoridade de servidor e estratégia de testes/migração.

- [ ] `TASK-060` — Arquitetura de profissões (ferreiro, alquimista, minerador, caçador, arqueólogo, comerciante; coleta, receitas, especializações, níveis, economia)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Profissões
  - **Objetivo:** planejar profissões compatíveis com crafting/economia existentes, sem inflacionar moeda/itens.
  - **Estado atual:** DESCONHECIDO até auditoria de crafting/itens.
  - **Escopo permitido:** desenho. **Fora do escopo:** implementar coleta/receita/profissão.
  - **Dependências:** TASK-050, TASK-057, TASK-058.
  - **Critérios de aceite:** documento com especializações, níveis, receitas-modelo, sinks econômicos e testes de segurança futuros.

- [ ] `TASK-061` — Arquitetura de facções (história, NPCs, reputação, missões, requisitos, recompensas, relações entre facções)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Facções
  - **Objetivo:** planejar facções/reputação integráveis à Quest Engine e a NPCs existentes.
  - **Estado atual:** AUSENTE/DESCONHECIDO até auditoria (não presumir existência).
  - **Escopo permitido:** desenho. **Fora do escopo:** criar facção/reputação.
  - **Dependências:** TASK-055, TASK-058, TASK-059.
  - **Critérios de aceite:** arquitetura com modelo de reputação, matriz de relações e recompensas exclusivas sem vantagem injusta.

- [ ] `TASK-062` — Arquitetura de exploração (baús escondidos, mapas do tesouro, relíquias, passagens secretas, puzzles, descobertas, coleções)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Exploração
  - **Objetivo:** planejar exploração descobrível no mundo existente (mapas/spawns confirmados), com recompensas server-side.
  - **Estado atual:** DESCONHECIDO até auditoria de mapas/objetos interativos.
  - **Escopo permitido:** desenho. **Fora do escopo:** criar objeto/coordenada/recompensa em jogo.
  - **Dependências:** TASK-054, TASK-058.
  - **Critérios de aceite:** arquitetura por tipo de exploração com persistência de descoberta, anti-repetição e testes futuros.

- [ ] `TASK-063` — Arquitetura de companheiros (pets, montarias, criaturas especiais, evolução, vínculos, coleções, aparências)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Companheiros
  - **Objetivo:** investigar possibilidades compatíveis com pets/montarias existentes e planejar evolução/coleções sem quebrar o atual.
  - **Estado atual:** PARCIAL (pets/montarias existem); evolução/vínculos a classificar.
  - **Escopo permitido:** investigação + desenho. **Fora do escopo:** alterar item/pet/montaria existente.
  - **Dependências:** TASK-049, TASK-057.
  - **Critérios de aceite:** documento com compatibilidade por tipo, modelo de dados necessário e riscos de regressão.

- [ ] `TASK-064` — Arquitetura de eventos dinâmicos (invasões, world bosses, fendas, caça ao tesouro, cooperativos, sazonais, guilda, defesa de território)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Eventos
  - **Objetivo:** planejar eventos sobre o sistema de eventos confirmado na auditoria, com escalabilidade de participantes e recompensa única server-side.
  - **Estado atual:** PARCIAL (eventos legados/earlier tasks); inventário a confirmar.
  - **Escopo permitido:** desenho. **Fora do escopo:** criar evento/spawn/recompensa.
  - **Dependências:** TASK-049, TASK-056, TASK-058.
  - **Critérios de aceite:** arquitetura por tipo de evento com gatilhos, estados, anti-abuso de repetição e plano de performance/testes.

- [ ] `TASK-065` — Arquitetura de diário e interface (quests ativas, objetivos, progresso, recompensas, concluídas, conquistas, reputação, contratos, notificações)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Interface
  - **Objetivo:** planejar UI respeitando padrões tecnológicos/visuais do cliente atual e protocolo existente (qualquer pacote novo exige desenho de compatibilidade na arquitetura, sem implementá-lo).
  - **Estado atual:** DESCONHECIDO até auditoria de UI/pacotes.
  - **Escopo permitido:** desenho de telas/fluxos/dados necessários. **Fora do escopo:** alterar cliente/protocolo/pacote.
  - **Dependências:** TASK-048, TASK-058.
  - **Critérios de aceite:** documento com telas, estados, dados por pacote (planejado), acessibilidade de uso em jogo e riscos de compatibilidade classificados como RISCO quando aplicável.

- [ ] `TASK-066` — Arquitetura de dados consolidada dos novos sistemas (entidades, persistência, migração futura, integridade e transações)
  - **Status:** PLANEJADA | **Prioridade:** P0 | **Sistema:** Dados (transversal)
  - **Objetivo:** consolidar o modelo de dados de quests/progressão/profissões/facções/eventos/companheiros: entidades, relacionamentos, índices, identificadores, transações, idempotência de recompensa e estratégia de migration/rollback **planejada** (não executada).
  - **Estado atual:** DESCONHECIDO até TASK-050/TASK-058..065.
  - **Escopo permitido:** desenho e plano de migração. **Fora do escopo:** migration, alteração de schema/banco.
  - **Dependências:** TASK-050, TASK-058..065.
  - **Riscos:** RISCO de duplicidade de recompensa/item e de progresso inconsistente sem desenho transacional.
  - **Critérios de aceite:** modelo consolidado aprovado como pré-requisito de qualquer implementação futura de persistência.

### Prompt 04 — Planejamento de quests e narrativas

- [ ] `TASK-067` — Planejamento da campanha principal em capítulos (mitologia MU × criação original sinalizada, mistérios, reviravoltas, chefes, arcos)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Narrativa
  - **Objetivo:** desenhar campanha episódica com introdução, ameaça, recorrentes, revelações, chefes e preparação de expansões, marcando o que é oficial × original ALL SEASONS.
  - **Escopo permitido:** documento narrativo/estrutural. **Fora do escopo:** implementar quest/diálogo/NPC.
  - **Dependências:** TASK-054, TASK-055, TASK-058, TASK-064.
  - **Critérios de aceite:** outline por capítulo com ganchos, pré-requisitos e dependências entre capítulos.

- [ ] `TASK-068` — Planejamento de campanhas por classe (origem, mestres, habilidades, equipamentos, desafios, evoluções, conflitos, reconhecimento)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Narrativa/Classes
  - **Objetivo:** linha narrativa própria por classe confirmada (TASK-053), sem reduzir-se a variar contagem de monstros.
  - **Escopo permitido:** planejamento. **Fora do escopo:** implementar missão por classe.
  - **Dependências:** TASK-053, TASK-067.
  - **Critérios de aceite:** ficha por classe com arco, marcos de evolução e conteúdos especiais ligados ao catálogo.

- [ ] `TASK-069` — Planejamento de quests por mapa (campanha regional: história, NPCs, ≥3 secundárias planejadas, desafio especial, recompensas, conexões)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Narrativa/Mapas
  - **Objetivo:** desenhar a campanha regional de cada mapa do catálogo (TASK-054).
  - **Escopo permitido:** planejamento de conteúdo. **Fora do escopo:** implementar quest/gate/spawn.
  - **Dependências:** TASK-054, TASK-055, TASK-056, TASK-067.
  - **Critérios de aceite:** ficha regional por mapa com pré-requisitos, objetivos, dificuldade e recompensas propostas.

- [ ] `TASK-070` — Catálogo de quests especiais e endgame (lendários, relíquias, guardiões, arqueologia, recompensas, ordens, alianças, guilda, classe, secretas, endgame)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Narrativa/Endgame
  - **Objetivo:** planejar quests especiais usando catálogos de mapas/NPCs/monstros/itens e a Quest Engine desenhada.
  - **Escopo permitido:** catálogo planejado. **Fora do escopo:** implementar qualquer quest listada.
  - **Dependências:** TASK-056, TASK-057, TASK-058, TASK-062.
  - **Critérios de aceite:** lista com ID proposto, categoria, pré-requisitos, objetivos, repetibilidade, dependências e conclusão — no modelo do Prompt 06 (sem código).

- [ ] `TASK-071` — Planejamento de NPCs narrativos (personalidade, história, diálogos-modelo, arcos, relacionamentos e reaparecimentos)
  - **Status:** PLANEJADA | **Prioridade:** P3 | **Sistema:** Narrativa/NPCs
  - **Objetivo:** dar ficha narrativa a NPCs importantes existentes/planejados, sem alterar função atual no jogo.
  - **Escopo permitido:** documento de personagem. **Fora do escopo:** alterar nome/modelo/diálogo/loja de qualquer NPC.
  - **Dependências:** TASK-055, TASK-067..070.
  - **Critérios de aceite:** fichas com função atual preservada, arco por capítulo, relações e pontos de aparecimento.

- [ ] `TASK-072` — Diretrizes de balanceamento de recompensas (XP, Zen, itens, materiais, equipamentos, títulos, cosméticos, reputação, conquistas)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Economia/Balanceamento
  - **Objetivo:** definir tetos, fontes e sorvedouros para recompensas não destruírem a economia nem criarem vantagem injusta; autoridade exclusivamente do servidor.
  - **Dependências:** TASK-050, TASK-057, TASK-066.
  - **Riscos:** RISCO de inflação/duplicidade se recompensas forem desenhadas sem teto e idempotência.
  - **Critérios de aceite:** tabela de diretrizes por tipo de recompensa com limites, frequência e critérios de auditoria server-side (planejado).

### Prompt 05 — Estratégia de testes e segurança

- [ ] `TASK-073` — Matriz de testes unitários e de integração por sistema (quests, progressão, recompensas, reputação, profissões, eventos, persistência, guildas)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Qualidade/Testes
  - **Objetivo:** planejar testes futuros por sistema/etapa (objetivos, requisitos, recompensas, persistência; cliente×servidor, servidor×BD, NPC×Quest Engine, monstros×objetivos, eventos×recompensas, guildas×missões).
  - **Escopo permitido:** matriz documental. **Fora do escopo:** escrever/rodar testes que alterem estado nesta fase.
  - **Dependências:** TASK-052, TASK-058..066.
  - **Critérios de aceite:** matriz sistema×camada com casos planejados, dados necessários e ambiente (sem depender de internet/BD de produção/servidor público).

- [ ] `TASK-074` — Estratégia de regressão (lista de sistemas afetados por funcionalidade; suítes existentes como rede de proteção)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Qualidade/Regressão
  - **Objetivo:** definir como cada entrega futura prova que o existente não quebrou (incl. compatibilidade PC/Android e protocolo).
  - **Dependências:** TASK-052, TASK-073.
  - **Critérios de aceite:** procedimento por tipo de mudança com suítes nomeadas, evidências exigidas e regra "ignorado ≠ aprovado".

- [ ] `TASK-075` — Estratégia de segurança anti-exploit para sistemas futuros (recompensa duplicada, item duplicado, progresso falsificado, XP/Zen, repetição de evento, corridas, abuso cooperativo)
  - **Status:** PLANEJADA | **Prioridade:** P0 | **Sistema:** Segurança
  - **Objetivo:** planejar validações server-authoritative, idempotência, controle de concorrência e auditoria de conclusão para todos os sistemas desenhados.
  - **Dependências:** TASK-051, TASK-066, TASK-072.
  - **Critérios de aceite:** documento com vetores × mitigações planejadas × testes futuros correspondentes; nenhum sistema aprovado sem seção de segurança.

- [ ] `TASK-076` — Estratégia de performance e carga (muitos jogadores, muitas quests ativas, progresso frequente, eventos mundiais, bosses com plateia, rankings, persistência simultânea)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Qualidade/Performance
  - **Objetivo:** planejar cenários, métricas e limites de aceite, respeitando o teto de hardware do host/VM (anti-travamento do AGENTS.md) — planejamento apenas, sem executar carga.
  - **Dependências:** TASK-052, TASK-073.
  - **Critérios de aceite:** plano com cenários, métricas, ambientes seguros e critérios numéricos a definir na execução futura (sem rodar nada agora).

- [ ] `TASK-077` — Critérios de aprovação por tarefa (testes definidos, aceite, segurança, performance quando pertinente, regressão, evidências)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Governança de qualidade
  - **Objetivo:** formalizar que nenhuma tarefa futura é concluída apenas porque compila: exigir evidências e gates por prioridade.
  - **Dependências:** TASK-073..076, TASK-080.
  - **Critérios de aceite:** checklist obrigatório por tarefa, ligado ao fluxo A–G da TASK-080.

### Prompt 06 — Roadmap e divisão em pequenas tarefas

- [ ] `TASK-078` — Roadmap geral e ordem recomendada (fundação → sistemas → conteúdo, menor conjunto inicial com valor real)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Planejamento/Roadmap
  - **Objetivo:** consolidar diagnóstico + inventário + arquiteturas + narrativas + testes em roadmap faseado por frentes (fundação, quest engine, classes, mapas, NPCs, narrativa, monstros/bosses, progressão, profissões, facções, conquistas, companheiros, multiplayer, eventos, endgame, interface, ferramentas admin), com dependências e primeira etapa recomendada.
  - **Escopo permitido:** documento de roadmap. **Fora do escopo:** iniciar implementação de qualquer frente.
  - **Dependências:** TASK-052..077.
  - **Critérios de aceite:** roadmap com ordem, dependências, menor fatia inicial de valor e critérios de aprovação por etapa.

- [ ] `TASK-079` — Decomposição em micro-tarefas executáveis (modelo obrigatório completo por tarefa, escopo/rollback/estimativa)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Planejamento/Backlog
  - **Objetivo:** transformar cada frente do roadmap em micro-tarefas pequenas/independentes (modelo de dados, persistência, validação, integração, UI, testes, regressão…), cada uma com ID, nome, prioridade, sistema, objetivo, contexto, estado, arquivos (só pós-auditoria), dependências, escopo permitido/fora, riscos, plano futuro, testes, critérios de aceite/segurança/regressão, rollback, estimativa e pré-requisitos de aprovação.
  - **Escopo permitido:** gerar o backlog detalhado planejado. **Fora do escopo:** executar qualquer micro-tarefa gerada.
  - **Dependências:** TASK-078.
  - **Critérios de aceite:** backlog completo com grafo de dependências, priorização P0–P4 e ordem recomendada; esta task gera as tasks de implementação futuras (hoje inexistentes de propósito).

### Prompt 07 — Governança do desenvolvimento

- [ ] `TASK-080` — Processo de governança A–G (aprovação → investigação → implementação → testes → revisão → relatório → encerramento) e regras permanentes
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Governança
  - **Objetivo:** formalizar as 8 regras permanentes e o fluxo obrigatório por tarefa futura; nenhuma tarefa inicia sem aprovação explícita e nenhuma amplia escopo por iniciativa própria.
  - **Escopo permitido:** documento de processo. **Fora do escopo:** aplicar/executar qualquer tarefa sem aprovação.
  - **Dependências:** TASK-077.
  - **Critérios de aceite:** processo versionado com responsáveis por etapa, evidências exigidas e proibição de paralelismo sem avaliação de risco.

- [ ] `TASK-081` — Controle de progresso (registro por tarefa: ID, estado, responsável, data, dependências, evidências, resultado de testes, aprovação, próxima etapa)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Governança
  - **Objetivo:** planejar/definir o registro persistente de acompanhamento com os estados permitidos (PLANEJADA → AGUARDANDO APROVAÇÃO → APROVADA → EM INVESTIGAÇÃO → EM IMPLEMENTAÇÃO → EM TESTES → EM REVISÃO → CONCLUÍDA / BLOQUEADA / REPROVADA) e onde ele vive no projeto.
  - **Escopo permitido:** desenho do registro/template. **Fora do escopo:** marcar qualquer task de implementação como iniciada/concluída.
  - **Dependências:** TASK-080.
  - **Critérios de aceite:** template/estrutura definida e ligada ao BACKLOG/STATUS existentes, sem executar nada.

> **Primeira tarefa recomendada do programa:** `TASK-048` (auditoria de estrutura) — nenhuma outra task deste bloco deve ser executada antes dela, e nenhuma implementação está autorizada por este bloco.

## Missão de Auditoria — Interface Visual Completa do Cliente Season 6 (somente investigação, nenhuma modificação autorizada)

> Missão recebida em 2026-12-17: auditar **somente** (investigar, mapear, documentar, reportar) toda a interface visual do cliente MU Online Season 6, como preparação para uma futura reconstrução visual **ainda não autorizada**. É proibido modificar/criar/remover qualquer arquivo do projeto, HUD, textura, posição, estrutura ou código durante esta auditoria; permissível apenas leitura/análise (comandos leves e direcionados, conforme o limite anti-travamento do `AGENTS.md`) e documentação. O local/forma do relatório final (chat × arquivo em `docs/`) precisa de definição/aprovação antes da consolidação, pois a missão proíbe criar arquivos. Nenhuma etapa abaixo foi executada ainda.

- [ ] `TASK-084` — Auditoria §3: estrutura do projeto e mapa de arquivos/sistemas de interface (Relatório 01)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Auditoria de interface/cliente
  - **Objetivo:** inventariar diretórios completos, arquivos de UI/HUD, classes de janelas, renderização, botões, texturas, config visual, eventos, abertura/fechamento de painéis, posicionamento/escala, fontes/textos, animações/efeitos e dependências — incluindo arquivos sem nome óbvio de UI que contenham construção visual.
  - **Escopo permitido:** somente leitura e relatório. **Fora do escopo:** qualquer modificação/correção/refatoração; não presumir inexistência sem busca completa.
  - **Dependências:** nenhuma (primeira etapa recomendada desta missão). **Habilita:** TASK-085..094.
  - **Critérios de aceite:** Relatório 01 (arquitetura, tecnologias, estrutura, sistemas de interface) com caminhos exatos e funções; registro de progresso dos arquivos analisados (a auditoria é dividida em etapas).
  - **Risco:** `RISCO` de conclusões incompletas se a busca ficar só em `HUD/UI/Window` — cobrir também render, textura, fonte e input.

- [ ] `TASK-085` — Auditoria §4A: HUD principal (barra inferior/superior, HP/MP/SD/AG, XP, nível, Zen, coordenadas, FPS, status)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Interface/HUD principal
  - **Objetivo:** catalogar cada elemento com o template §5 (arquivo, classe, render, interação, dependências, texturas, fontes, dimensões/posição/coordenadas, estados, animações, abertura/fechamento, eventos, limitações; `NÃO IDENTIFICADA` quando aplicável, sem inventar).
  - **Escopo permitido:** leitura e fichas técnicas. **Fora do escopo:** tocar em HUD/textura/posição.
  - **Dependências:** TASK-084. **Critérios de aceite:** fichas §5 completas dos elementos §4A nos Relatórios 02/03.

- [ ] `TASK-086` — Auditoria §4B/§4C: inventário/equipamentos e personagem/status (slots, tooltips, drag&drop, atributos, botões `+`, defesa/ataque/velocidade)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Interface/Inventário e Personagem
  - **Objetivo:** fichas §5 dos painéis de inventário/equipamento e de status, incluindo confirmações e interações de arrastar/soltar.
  - **Escopo permitido:** leitura e fichas. **Fora do escopo:** qualquer alteração de janela/slot/tooltip.
  - **Dependências:** TASK-084. **Critérios de aceite:** fichas §5 completas (§4B/§4C) nos Relatórios 02/03.

- [ ] `TASK-087` — Auditoria §4D/§4E: skills/combate e chat/comunicação (hotbar, ícones, cooldown, alvos; canais, histórico, privado/guild/party)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Interface/Skills e Chat
  - **Objetivo:** fichas §5 de seleção/uso de skills e de todas as janelas de chat (incl. identificação de jogadores e mensagens privadas).
  - **Escopo permitido:** leitura e fichas. **Fora do escopo:** alterar lógica de skill/cooldown/chat.
  - **Dependências:** TASK-084. **Critérios de aceite:** fichas §5 completas (§4D/§4E) nos Relatórios 02/03.

- [ ] `TASK-088` — Auditoria §4F/§4I: party, guild e sistemas sociais (membros, barras de HP, hierarquia, convites/solicitações)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Interface/Party-Guild-Social
  - **Objetivo:** fichas §5 dos painéis de party/guild e elementos sociais correlatos.
  - **Escopo permitido:** leitura e fichas. **Fora do escopo:** alterar qualquer painel social.
  - **Dependências:** TASK-084. **Critérios de aceite:** fichas §5 completas (§4F/§4I).

- [ ] `TASK-089` — Auditoria §4G: mapas e navegação (minimapa, mapa completo, seleção, coordenadas, marcadores de NPC, zoom)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Interface/Mapas
  - **Objetivo:** fichas §5 de todos os elementos de navegação/localização existentes (ou registro de ausência confirmada por investigação).
  - **Escopo permitido:** leitura e fichas. **Fora do escopo:** alterar minimapa/coordenadas.
  - **Dependências:** TASK-084. **Critérios de aceite:** fichas §5 completas (§4G).

- [ ] `TASK-090` — Auditoria §4H/§4J: lojas/comércio e sistemas/eventos (NPC, compra/venda, baú, trade, Chaos Machine, Personal Store, quests, timers/rankings, teleportes, telas iniciais e configuração)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Interface/Comércio e Eventos
  - **Objetivo:** fichas §5 de lojas/trade/baú e de todos os sistemas adicionais encontrados (incl. login, seleção de servidor/personagem/classe e painéis de configuração).
  - **Escopo permitido:** leitura e fichas. **Fora do escopo:** alterar loja/preço/confirmação de qualquer sistema.
  - **Dependências:** TASK-084. **Critérios de aceite:** fichas §5 completas (§4H/§4J).

- [ ] `TASK-091` — Auditoria §4K: elementos gerais e estados especiais (botões, ícones, bordas, fundos, tooltips, scrollbars, abas, pop-ups, hover/clique/disabled/selecionado, morte/eventos/mapas especiais/NPC)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Interface/Componentes gerais
  - **Objetivo:** catalogar todo elemento visual genérico e estados que só aparecem em situações específicas, sem deixar componente de fora.
  - **Escopo permitido:** leitura e fichas. **Fora do escopo:** criar/alterar qualquer componente.
  - **Dependências:** TASK-085..088. **Critérios de aceite:** inventário §4K completo com ocorrências por tela/sistema.

- [ ] `TASK-092` — Auditoria §5: fichas técnicas consolidadas por componente + inventário técnico (Relatório 03)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Auditoria de interface
  - **Objetivo:** reunir as fichas dos 19 campos do §5 de **todos** os componentes (com `NÃO IDENTIFICADA` explícito quando não for possível identificar), fechando o inventário técnico: arquivos, classes, funções de render/interação, dependências, sistemas de renderização e eventos.
  - **Escopo permitido:** consolidação documental do já investigado. **Fora do escopo:** novas alterações ou investigações invasivas.
  - **Dependências:** TASK-084..089.
  - **Critérios de aceite:** Relatório 03 sem componente sem ficha; caminhos/funções exatos sempre que existirem.

- [ ] `TASK-093` — Auditoria §6: diagnóstico visual e de UX por componente (Relatório 05)
  - **Status:** PLANEJADA | **Prioridade:** P2 | **Sistema:** Diagnóstico visual/UX
  - **Objetivo:** avaliar apenas os problemas atuais vs. padrões modernos (aparência ultrapassada, hierarquia, consistência de ícones/texturas/tipografia, espaçamento, bordas, legibilidade, navegação, feedback, responsividade), explicando objetivamente o que existe e por que precisará reavaliação — **sem propor implementação**.
  - **Escopo permitido:** análise documental a partir das fichas e evidências visuais (capturas existentes, sem alterar o cliente). **Fora do escopo:** redesign/proposta de solução executável nesta etapa.
  - **Dependências:** TASK-092.
  - **Critérios de aceite:** Relatório 05 com problema → componente → evidência, sem conclusões genéricas ("precisa modernizar" sem detalhe não conta).

- [ ] `TASK-094` — Auditoria §7: componentes compartilhados, dependências e riscos cruzados (Relatório 06)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Arquitetura visual
  - **Objetivo:** mapear sistemas reutilizados (botões, bordas, fundos, tooltips, fontes, ícones, gerenciamento de janelas), quem compartilha o quê e o impacto de uma futura alteração em cada um.
  - **Escopo permitido:** leitura e grafo documental. **Fora do escopo:** refatorar/compartilhar qualquer componente.
  - **Dependências:** TASK-092.
  - **Critérios de aceite:** Relatório 06 com mapa de compartilhamento, dependências entre painéis e riscos técnicos de alteração futura.

- [ ] `TASK-095` — Auditoria §8: resolução, escala e responsividade (origem, suportadas, coordenadas/dimensões fixas, âncoras, widescreen, limitações de render)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Arquitetura visual/Resolução
  - **Objetivo:** documentar tudo que possa interferir numa futura modernização visual, incluindo o sistema atual de taxas/escala de tela do cliente.
  - **Escopo permitido:** leitura de código de resolução/escala/UI e relatório. **Fora do escopo:** alterar resolução/escala/posicionamento.
  - **Dependências:** TASK-084, TASK-092.
  - **Critérios de aceite:** seção §8 completa com constantes/funções identificadas (ou `NÃO IDENTIFICADA`) e limitações listadas.

- [ ] `TASK-096` — Auditoria §9: inventário de assets visuais (texturas, sprites, ícones, fundos, bordas, botões, fontes, animações, compactados) (Relatório 04)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Assets visuais
  - **Objetivo:** por recurso: nome, localização, formato, dimensões quando disponíveis, componentes usuários, quantidade de compartilhamentos, reutilização futura e sinais de obsolescência/duplicação/inconsistência — sem alterar nenhum asset.
  - **Escopo permitido:** inventário por listagem/leitura de metadados e código de carga. **Fora do escopo:** modificar/extrair/substituir asset (inventário leve, sem varreduras pesadas que travem o PC).
  - **Dependências:** TASK-084, TASK-092.
  - **Critérios de aceite:** Relatório 04 com contagens baseadas em evidência (arquivos listados), compartilhamentos por recurso.

- [ ] `TASK-097` — §10: classificação de modernização futura por componente (reconstrução/redesign/reavaliação/reutilização/não identificado × prioridade)
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Planejamento de modernização
  - **Objetivo:** classificar preliminarmente cada componente (categorias e prioridades CRÍTICA/ALTA/MÉDIA/BAIXA da missão) como avaliação prévia — **não é autorização para modificar nada**.
  - **Dependências:** TASK-092..094.
  - **Critérios de aceite:** classificação por componente consistente com as fichas §5 (sem componente fora da matriz).

- [ ] `TASK-098` — §11 Relatórios 07/08/09: matriz de modernização, mapa hierárquico da interface e itens não investigados
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Auditoria de interface
  - **Objetivo:** produzir a tabela-matriz (Componente | Arquivo | Categoria | Problema | Classificação | Prioridade | Complexidade), o mapa hierárquico (painéis → subpainéis → botões → dependências) e a lista honesta de itens não investigados com motivo e informação necessária.
  - **Dependências:** TASK-092..095.
  - **Critérios de aceite:** Relatórios 07, 08 e 09 completos; nada declarado investigado sem evidência.

- [ ] `TASK-099` — §11/§12: relatório final consolidado (Relatórios 01–10) e conclusão com contagens evidenciadas
  - **Status:** PLANEJADA | **Prioridade:** P1 | **Sistema:** Auditoria de interface
  - **Objetivo:** consolidar os 10 relatórios e fechar a missão com: totais de interfaces/painéis/botões/componentes interativos/assets (somente contagens evidenciadas), quantitativos de reconstrução completa × redesign, principais riscos/limitações e escopo total estimado da futura modernização — com critérios de qualidade do §12 verificados item a item.
  - **Escopo permitido:** consolidação documental no formato aprovado (definir antes: chat × arquivo). **Fora do escopo:** iniciar modernização, redesign ou qualquer correção.
  - **Dependências:** TASK-084..096.
  - **Critérios de aceite:** relatório final entregue e, ao concluir, aguardar novas instruções — **não iniciar a modernização sem autorização explícita**.

> **Primeira etapa recomendada desta missão:** `TASK-084` (estrutura e mapa de arquivos/sistemas de interface). Nenhuma task acima foi executada; execução depende de autorização explícita etapa a etapa.

- [ ] `TASK-104` — Warps `/move` que caem na tela de login/seleção de servidor em vez do mundo de destino (15 warps)
  - **Status:** TODO (reportado pelo utilizador em 2026-12-18; inventário em `docs/MAPS_AND_MOVES.md`)
  - **Prioridade:** P1
  - **Descrição:** Os warps executam no servidor, mas o cliente exibe o mapa/fundo da tela de login onde se escolhe o servidor, em vez do mundo de destino. Warps afetados: `/move KanturuRuins1`, `/move KanturuRuins2`, `/move KanturuRelics`, `/move Elveland`, `/move Elveland2`, `/move PeaceSwamp`, `/move Ferea`, `/move Vulcanus`, `/move Elveland3`, `/move LorenMarket`, `/move KanturuRuins3`, `/move LaCleon`, `/move Uruk_Coast`, `/move Acheron_Sanctuary`, `/move Event_Square`. Contexto verificado: servidor S6 tem **81 mapas** definidos e **50 entradas** de WarpList (`Gates.cs`); os mapas acima correspondem a números 37/38 (Kanturu), Elvenland (número a confirmar), 56 (SwampOfCalmness/PeaceSwamp/LaCleon), 63 (Vulcanus), 79 (LorenMarket), 75 (UrukCoast), 76 (AcheronSanctuary), 82 (EventSquare), 87 (Ferea). Hipóteses (a confirmar diagnosticando servidor × cliente): (1) cliente sem mapeamento `WD_*`/`LoadWorld` p/ esses números, com fallback p/ a cena de login — mesma cena de fundo tratada na TASK-027 (WD_73/World74); (2) `Data\WorldXX` ausente/incompleto no staging `run-pc-test` p/ esses mundos; (3) cache de mundo não recarregado na troca de mapa.
  - **Plano:** (a) reproduzir 1 warp de cada grupo (clássico: KanturuRuins1; novo: Uruk_Coast) conferindo lado servidor (posição/mapa logados) × log do cliente (`MuError.log`: cena carregada/arquivos não encontrados); (b) mapear número do mapa → `WD_*`/pasta `WorldXX` no cliente (`ZzzOpenData`/carregamento de mundo) e listar o que falta; (c) corrigir com mundos isolados no staging (nunca via junction p/ manter o Cliente ME intacto; sem commitar assets), registrando qualquer importação v15 via TASK-032; (d) confirmar o número do Elvenland e completar `docs/MAPS_AND_MOVES.md`.
  - **Critérios de aceite:** os 15 warps pousam no mundo correto (terreno/render/NPCs visíveis, sem fundo de login) em validação ao vivo; nenhum warp hoje funcional regride (amostra: Lorencia, Devias, Noria, Atlans, LostTower, Icarus); build single-worker exit 0 e release publicada pela regra da skill.
  - **Área/arquivos:** `client-crossplatform/source/ZzzOpenData.cpp` (load de mundos), enum WD, staging `Data\WorldXX` (somente leitura até isolar cópia), `MuError.log` de diagnóstico; servidor apenas leitura (`Gates.cs`).
  - **Dependências:** nenhuma p/ diagnosticar; correção pode tocar a importação de mundos da TASK-034 (mapa piloto) se faltar mundo no staging.
  - **Riscos:** escrever em junction de mundos altera o cliente de exemplo (verificar `LinkType` antes de qualquer escrita); modelos v15 sem suporte travam o loading (TASK-032 já trata, mas validar por mundo).

- [ ] `TASK-105` — Bug ao vender item Excellent +15 no NPC: vende uma vez e as próximas vendas bugam
  - **Status:** TODO (reportado pelo utilizador em 2026-12-18)
  - **Prioridade:** P0 (risco de duplicação de zen/item se a venda não remover o item corretamente)
  - **Descrição:** Ao vender um item **Excellent +15** para um NPC comerciante, a **primeira venda funciona**, mas as **vendas seguintes no NPC bugam** (comportamento exato a reproduzir/detalhar no diagnóstico: erro visual, item que não sai do inventário, zen que não credita, ou loja que trava). Sintoma típico de estado residual após a 1ª transação (ex.: slot da loja/inventário não liberado, pacote de venda seguinte dessincronizado, ou exceção no handler de sell que deixa a sessão da loja inconsistente). Hipóteses iniciais — só hipóteses, a confirmar reproduzindo: (1) item Excellent/+15 com preço/valor que estoura faixa esperada pelo cliente/servidor na 2ª venda; (2) `ItemSlot`/estado da loja não limpo após a 1ª venda no `MerchantNpc`/handler; (3) cliente não reenvia/atualiza o inventário após venda de item com opções excellents.
  - **Plano:** (a) reproduzir com 2 itens Excellent +15 seguidos no mesmo NPC e registrar passos/resultado exato (zen antes/depois, slots); (b) conferir logs do servidor (`task-*.log`/OpenMU log) e do cliente (`MuError.log`) no momento da 2ª venda; (c) localizar o handler de venda (`SellItem` no GameLogic/handlers de NPC) e a resposta ao cliente, comparando 1ª × 2ª transação; (d) corrigir a causa raiz sem alterar o preço de venda dos demais itens.
  - **Critérios de aceite:** vender 3+ itens Excellent +15 seguidos no mesmo NPC funciona repetidamente (item sai do inventário, zen credita 1× por venda, sem duplicar item/zen); vendas de itens comuns/+0 e de outros NPCs sem regressão; teste/validação ao vivo pelo utilizador.
  - **Área/arquivos prováveis (confirmar no diagnóstico):** servidor `src/GameLogic` (handler de venda de NPC/`MerchantNpc`), cliente `source/NewUINPCShop.cpp`/`NewUIInventoryCtrl.cpp` somente se o log indicar dessincronia do cliente.
  - **Dependências:** nenhuma. **Riscos:** corrigir no lugar errado pode mascarar duplicação — validar contabilidade de zen/item antes/depois de cada venda nos testes.

- [ ] `TASK-106` — Bug do mapa (tecla `M`): lista de mapas abre, mas navegar só clicando no mapa não funciona
  - **Correção de dados aplicada (2026-12-18, sem alteração de código, a pedido do utilizador):** `Data\Local\eng\movereq_eng.bmd` e `Data\Local\movereq.bmd` do staging regenerados a partir da WarpList do servidor (`Gates.cs` S6): 50 registros (índice/nome/nível/zen/gate), incluindo os warps que faltavam (49, 64–70) e removendo os sem warp no servidor (54–62); LorenMarket 48→44 e Ferea 63→69 alinhados. Backup dos originais em `I:\MuGlok-Dev\backups\movereq-20261218\`. **Publicado via patch server `8088` em `2026-12-19`** (manifest com hash `689e05e4...`; `movereq_por`/`movereq_spn` também alinhados em `TASK-101`/`v0.1.0-alpha.28`, e a tecla `M` foi reativada no cliente na mesma task). Não validado em jogo ainda (cenas de destino = TASK-104).
  - **Status:** TODO (reportado pelo utilizador em 2026-12-18)
  - **Prioridade:** P1
  - **Descrição:** Ao apertar **`M`**, abre a janela/lista de mapas, porém a navegação **somente clicando no mapa não funciona** — clicar no destino não move/navega o personagem (comportamento exato a detalhar na reprodução: clique ignorado, clique que só fecha a janela, ou clique que tenta mover para tile inválido/bloqueado). Esperado: com o mapa aberto, **clicar num ponto do mapa navega o personagem até lá** (dentro do mesmo mapa, com validação do servidor — autoridade do servidor sobre posição, respeitando tiles bloqueados), e fechar com `M`/`ESC` volta ao jogo sem travar a entrada de movimento.
  - **Diagnóstico corrigido (2026-12-18, leitura do código + decodificação do `movereq_eng.bmd`):** o alvo é o **menu de navegação** `CNewUIMoveCommandWindow` (`INTERFACE_MOVEMAP`), não o minimapa fullscreen do TAB (`CNewUIMiniMap`, só visualização — diagnóstico anterior desta task estava no alvo errado e foi substituído). Abertura: botão de menu (`NewUIWindowMenu.cpp:111`/`CGFxMainUi.cpp:5032`); as linhas da tecla `M` estão comentadas (`NewUIHotKey.cpp:146,279`). Clique: `BtnProcess` só envia se `_bCanMove` (nível/zen/PK calculados no cliente a partir do `movereq_eng.bmd` em `SettingCanMoveMap`) e chama `SendRequestMoveMap` = pacote `C1 8E 02` + chave + índice (10B — confere com `WarpCommandRequest` do servidor, handler `WarpHandlerPlugIn` por `WarpList.Index`). Causa raiz = **dessincronia entre o `movereq_eng.bmd` do cliente (RoxGaming, 52 registros) e a WarpList do OpenMU**: (1) **LorenMarket**: cliente índice **48** (gate 333) × servidor índice **44** (gate 333) — clicar envia 48 = warp LaCleon do servidor (`isWarpable: false`) → não viaja; (2) **Ferea**: cliente **63** × servidor **69** (gate 365) → índice 63 inexistente → `UnknownWarpIndex`; (3) **Uruk_Coast/Acheron_Sanctuary/Event_Square/Acheron/Debenter/Custom_Arena/Swamp_of_Darkness** (ids 49,64–68,70 do servidor) **nem existem no movereq do cliente** → fora do menu; (4) entradas do cliente sem warp no servidor: Kardamahal Underground (62) e variantes de duelo Survivor/DMxDM/GMxGM/BKxBK/RFxRF/LExLE/ELFxELF/SUMxSUM (54–61) → `UnknownWarpIndex`; (5) onde o índice bate (Elveland, KanturuRuins, PeaceSwamp, Vulcanus…) o warp executa no servidor e a **cena do cliente** cai na tela de login (TASK-104). Correção: regenerar o `movereq_eng.bmd` do staging a partir da WarpList do servidor (índice/nome/nível/zen/gate do `Gates.cs` S6 como fonte única), conferir `_bCanMove` (PK/nível/zen cliente × servidor) e tratar a cena em conjunto com a TASK-104; opcional reativar a tecla `M` p/ abrir o menu.
  - **Plano:** (a) reproduzir no cliente atual (qualquer mapa, ex.: Lorencia): `M` abre → clicar em ponto visível do mapa → registrar o que acontece (nada/fecha/erro) + `MuError.log`; (b) localizar o handler do clique na janela do mapa (prováveis: `NewUIMiniMap`/janela de mapa em `ZzzInterface.cpp`) e o envio de movimento/warp correspondente; (c) corrigir o fluxo clique→destino→servidor reutilizando o caminho de movimento/warp já existente (sem teleporte client-side), tratando clique fora do mapa e tile bloqueado; (d) validar nos mapas da TASK-104 conforme forem corrigidos (o clique não pode mascarar warp quebrado).
  - **Critérios de aceite:** `M` abre o mapa; clicar num ponto válido move o personagem até lá (ritmo normal de caminhada/warp do servidor); clicar em área bloqueada/fora do mapa não teleporta nem trava; `M`/`ESC` fecha e o controle volta ao normal; `/move` e clique-direito de movimento sem regressão; validação ao vivo pelo utilizador.
  - **Área/arquivos prováveis (confirmar no diagnóstico):** `client-crossplatform/source/ZzzInterface.cpp` (janela de mapa/`M`), `NewUIMiniMap.cpp`; servidor somente leitura (validação de movimento/warp existente), salvo evidência de pacote faltando.
  - **Dependências:** nenhuma. **Riscos:** implementar teleporte direto por clique no cliente quebraria a autoridade do servidor — a navegação deve passar pelo caminho de movimento/warp já validado no servidor.

- [ ] `TASK-107` — Popular com monstros os mapas novos/custom vazios (UrukCoast, Acheron, Debenter, Ferea etc.)
  - **Status:** IMPLEMENTED_PENDING_VALIDATION (`2026-12-26` — `dotnet test` `5/5 PASS`, `dotnet build -c Release` `0 Error(s)`, OpenMU ativo com os novos spawns; pendente teste ao vivo em jogo)
  - **Prioridade:** P1
  - **Implementado (pendente build/teste OpenMU):**
    - `CustomStagingMapBase.cs`: suporte a áreas `(X1, Y1, X2, Y2, Quantity)`.
    - `Gates.cs` + `tools/generate_staging_maps.py`: corrigido warp de **Ferea (87)** — antes `365` `(31..33,126..128)` caía em ilha isolada de safezone com `0` monstros alcançáveis; agora cai na safezone leste conectada `(147..149,16..18)` com saída `366` em `(147..149,13..14)`.
    - `CustomArena` (92): 16 áreas × 4 = **64** monstros (Lv 72–85). `EventSquare` (82): 7 áreas × 4 = **28** (Lv 88–98). `UrukCoast` (75): 16 áreas × 5 = **80** (Lv 99–114). `AcheronSanctuary` (76): 5 áreas × 5 = **25** (Lv 102–115). `Acheron` (84): 16 áreas × 5 = **80** (Lv 111–129). `Debenter` (85): 16 áreas × 5 = **80** (Lv 120–134). `Ferea` (87): 10 áreas × 5 = **50** (Lv 131–148). `SwampOfDarkness` (83): 16 áreas × 5 = **80** (Lv 123–145). Total: **102 áreas / 487 monstros**.
    - `ExtendedClassesSkillsDataTest.cs`: checa todos os tiles de cada retângulo `[X1..X2, Y1..Y2]` (`WalkMap==true`, `SafezoneMap==false` para monstros) e mínimo de `>= 25` monstros/mapa.
    - Validador Python BFS offline: `8/8` mapas, `bad_tiles=0`, `unreach_tiles=0`, `bad_ids=[]`, gates `365`/`366` `[1]`.
  - **Descrição:** Dos 81 mapas definidos no servidor, **18 não têm nenhum spawn de monstro no initializer**. Além dos intencionalmente vazios (cidades: LorenMarket/SantaVillage; PvP: Arena/DuelArena; evento com spawn em runtime: Doppelgaenger1-4 via minigame, ValleyOfLoren de siege), há **7 mapas novos/custom definidos e com `/move` funcionando, mas completamente vazios**: `UrukCoast` (75), `AcheronSanctuary` (76), `EventSquare` (82), `Acheron` (84), `Debenter` (85), `Ferea` (87) e `CustomArena` (92). `Exile` (5) e `SilentMap` (40) também estão sem spawn — confirmar se é intencional antes de popular.
  - **Plano:** (a) para cada mapa-alvo, definir tema/nível/fronteira (comparando com mapas vizinhos de mesma faixa — ex.: UrukCoast/Acheron com SwampOfDarkness/Raklion), reusando definições de monstro existentes (não criar criatura nova sem necessidade); (b) implementar `CreateMonsterSpawns` (+ `CreateMonsters` apenas se faltar definição) no padrão já usado pelos mapas 075/S6 (`MonsterSpawnLayout`/áreas nomeadas), respeitando a safezone e os gates existentes; (c) validar em jogo por mapa: monstros visíveis, agro/respawn corretos, cliente renderiza os modelos (BMD presente no staging), sem atravessar geometria inválida; (d) `EventSquare` avaliar se deve continuar vazio como praça de evento — decisão registrada antes de popular.
  - **Critérios de aceite:** os mapas-alvo confirmados pelo utilizador têm população de monstros coerente com a faixa (quantidade/nível/respawn), validados ao vivo um a um; safezone e gates/`/move` intactos; nenhum mapa hoje funcional regride; alteração restrita aos initializers dos mapas tocados.
  - **Área/arquivos:** `server-openmu/src/Persistence/Initialization/VersionSeasonSix/Maps/{UrukCoast,AcheronSanctuary,EventSquare,Acheron,Debenter,Ferea,CustomArena}.cs` (+ `Exile`/`SilentMap` se confirmados como alvo); cliente somente se faltar modelo de monstro no staging (aí via pipeline já existente, sem assets commitados).
  - **Dependências:** TASK-104 (os warps de Uruk_Coast/Acheron_Sanctuary/Event_Square/Ferea hoje caem na tela de login — popular antes/depois faz sentido só com o warp visualmente correto; diagnosticar em conjunto se necessário).
  - **Riscos:** spawn em área errada (dentro de geometria indevida ou sobre gate/safezone) e balanceamento (densidade/nível incompatível com o mapa vizinho) — validar área por área em jogo.

## MASTERIES SYSTEM — Árvore de Maestria (planejamento completo; implementação NÃO autorizada)

> Especificação/programa em `docs/planning/MASTERIES_SYSTEM_PLAN.md` (DOC 01–10). Tasks abaixo seguem o modelo da missão (EPIC/FASE/PRIORIDADE/TIPO, objetivo/contexto, escopo/regras, dependências, arquivos, critérios, testes, riscos, complexidade, definição de pronto) adaptado ao formato deste backlog. **Nenhuma task abaixo autoriza implementar** — execução somente com aprovação explícita, uma a uma (governança TASK-080). Prioridades desta missão: Crítica/Alta/Média/Baixa.

### EPIC 01 — Auditoria e arquitetura

- [ ] `TASK-108` — Auditoria do cliente p/ nova janela (NewUI, eventos, recursos, pacotes disponíveis)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 01/Fundação/Alta/Frontend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** documentar como uma janela NewUI é registrada/renderizada/aberta/fechada/atualizada (`NewUIManager`, `NewUI*.cpp`, `_TextureIndex.h`), eventos de mouse/teclado, fontes (`CreateFont`), texturas `.OZJ` e o canal cliente→servidor reutilizável.
  - **Escopo/Regras:** somente leitura; nenhum protótipo de janela.
  - **Arquivos:** `client-crossplatform/source/NewUI*.cpp`, `NewUIManager.*`, `GlobalBitmap.cpp`, `ZzzInterface.cpp`, `WSclient.cpp` (inventário de pacotes).
  - **Dependências:** nenhuma. **Critérios/Testes:** relatório com caminho/classe/função por ponto + pendências marcadas; sem afirmação sem evidência.
  - **Riscos/Complexidade:** média (código legado extenso). **Pronto:** relatório da EPIC 01 (cliente) aprovado.

- [ ] `TASK-109` — Auditoria do servidor: pontos de integração de bônus (atributos, XP, drop, zen, persistência, pacotes)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 01/Fundação/Crítica/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** localizar onde dano/defesa/regen/XP/zen/drop são calculados (`GameLogic`, `DefaultDropGenerator.cs`, AttributeSystem/`Stats`/`AttributeRelationship`, entidade `Character`), limites de pacote S6 e padrão de persistência EF/migrations.
  - **Escopo/Regras:** somente leitura; mapear por sistema: arquivo/função, como plugar multiplicador sem alterar a base, risco de regressão.
  - **Dependências:** nenhuma (paralela à 108, mas sequência segura é 108→109). **Critérios/Testes:** tabela de integração por bônus com evidências + pendências explícitas (incl. drop por joia/mapa/monstro).
  - **Riscos/Complexidade:** alta (fórmulas espalhadas). **Pronto:** mapa de integração aprovado.

- [ ] `TASK-110` — Arquitetura do MASTERIES SYSTEM (módulos, fronteiras, autoridade do servidor)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 01/Fundação/Crítica/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** desenhar módulo GameLogic dedicado (catálogo, saldo, validações, recálculo de bônus via AttributeSystem, auditoria), integração com drop sem tocar chances base, e compatibilidade PC/Android.
  - **Escopo/Regras:** documento de arquitetura; nenhuma reescrita de sistemas existentes; decisão D1/D3 registradas aqui se aprovadas.
  - **Arquivos:** (`server-openmu/src/GameLogic`, NEWUI/pacotes somente como referência de desenho).
  - **Dependências:** TASK-108, TASK-109. **Critérios/Testes:** diagrama de módulos + fluxo de desbloqueio validado contra a auditoria; revisões de regressão listadas.
  - **Riscos/Complexidade:** alta. **Pronto:** arquitetura aprovada (gate p/ EPIC 05/06).

- [ ] `TASK-111` — Modelo de dados conceitual (entidades, relacionamentos, chaves, concorrência)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 01/Fundação/Crítica/Database — **Status:** PLANEJADA
  - **Objetivo/Contexto:** especificar as 3 entidades do DOC 06 (skills por personagem, estado/saldo, auditoria), unicidades, índices e estratégia de migration/rollback — sem criar tabela.
  - **Escopo/Regras:** por personagem (recomendado); idempotência de recompensa por desenho; compatível com dados existentes.
  - **Dependências:** TASK-109, TASK-110. **Critérios/Testes:** diagrama ER textual + lista de validações; plano de backup/migração reversível.
  - **Riscos/Complexidade:** média. **Pronto:** modelo aprovado (gate p/ TASK-126).

- [ ] `TASK-112` — Desenho do protocolo cliente-servidor (mensagens, tamanhos, validações, erros)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 01/Fundação/Crítica/Network — **Status:** PLANEJADA
  - **Objetivo/Contexto:** definir mensagens do DOC 06 (solicitar dados, dados, desbloquear, evoluir, reconfigurar, atualizar recurso, erro tipado), limites de tamanho no pipeline S6 e semântica transacional (tudo-ou-nada na desconexão).
  - **Escopo/Regras:** cliente nunca decide saldo/requisito; compatibilidade com perfis atuais preservada ou impacto explícito aprovado.
  - **Dependências:** TASK-108, TASK-110. **Critérios/Testes:** tabela de mensagens campo a campo + matriz de erros; revisão de segurança (TASK-152 depende disto).
  - **Riscos/Complexidade:** alta. **Pronto:** protocolo aprovado (gate p/ EPIC 07).

### EPIC 02 — Design e experiência visual

- [ ] `TASK-113` — Identidade visual MU + paleta HEX + tipografia (fontes do cliente)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 02/Design/Alta/UI-UX — **Status:** PLANEJADA
  - **Objetivo/Contexto:** fechar identidade dark-fantasy MU (DOC 04), paleta com HEX/função, tipografia exequível nas fontes legadas (`CreateFont`) e referência aos assets All Seasons.
  - **Escopo/Regras:** nada de sci-fi/neon/mobile; texto dinâmico nunca dentro da textura.
  - **Dependências:** TASK-108 (+ decisões D6). **Critérios/Testes:** spec visual aprovada com swatches e exemplos de uso sobre mock estático.
  - **Riscos/Complexidade:** baixa-média. **Pronto:** D6 decidida e spec congelada p/ TASK-114.

- [ ] `TASK-114` — Design system de componentes (botões, molduras, tooltips, barras, abas, alertas, confirmações)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 02/Design/Alta/UI-UX — **Status:** PLANEJADA
  - **Objetivo/Contexto:** especificar cada componente (tamanhos no canvas 480h, espaçamentos, cores, estados normal/hover/clique/disabled/selecionado) reutilizando slots/padrões NewUI existentes quando possível.
  - **Dependências:** TASK-113. **Critérios/Testes:** folha de componentes com medidas; componentes compartilhados marcados (impacto cruzado).
  - **Riscos/Complexidade:** média. **Pronto:** design system aprovado (gate p/ EPIC 08).

- [ ] `TASK-115` — Layout da janela principal, painel de detalhes e navegação
  - **EPIC/FASE/PRIORIDADE/TIPO:** 02/Design/Alta/UI-UX — **Status:** PLANEJADA
  - **Objetivo/Contexto:** desenhar os 15 blocos do DOC 04 §8.3 (cabeçalho, saldo, árvore, detalhes, custo/requisitos, progresso, reconfigurar, fechar) + abas das 6 árvores, pan/zoom/scroll e teclado.
  - **Dependências:** TASK-113, TASK-114. **Critérios/Testes:** mockups em 800×600 e 3440×1440 (canvas 480h) aprovados.
  - **Riscos/Complexidade:** média. **Pronto:** layout aprovado (gate dura p/ EPIC 08).

- [ ] `TASK-116` — Estados visuais dos nós e brief de ícones (um ícone por habilidade)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 02/Design/Média/UI-UX — **Status:** PLANEJADA
  - **Objetivo/Contexto:** especificar os 7 estados do nó, molduras por raridade e produzir o brief de arte (54–72 ícones conforme catálogo) no estilo MU, já fatiado por estado se necessário.
  - **Dependências:** TASK-114 + lista de nós de TASK-118 (nomes do DOC 03 bastam p/ começar).
  - **Critérios/Testes:** folha de estados + brief por ícone com ID do nó.
  - **Riscos/Complexidade:** média (volume de arte). **Pronto:** brief aprovado e entregue ao designer/ilustrador.

- [ ] `TASK-117` — Responsividade: escala 480h, resoluções e Android
  - **EPIC/FASE/PRIORIDADE/TIPO:** 02/Design/Média/UI-UX — **Status:** PLANEJADA
  - **Objetivo/Contexto:** validar navegação/legibilidade da janela em 800×600→3440×1440 e o sync de taxas SEASON3B no Android, sem redesenhar por resolução.
  - **Dependências:** TASK-108, TASK-115. **Critérios/Testes:** matriz de resoluções com comportamento esperado por tela.
  - **Riscos/Complexidade:** média. **Pronto:** regras de escala registradas na spec da TASK-115.

### EPIC 03 — Estrutura de progressão

- [ ] `TASK-118` — Grafo das 6 especializações (nós, ramificações, dependências, lendários)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 03/Game Design/Alta/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** desenhar o grafo por especialização (inicial→básico→intermediário→especializado→lendário), tipos de nó (passivo/progressivo/especializado/desafio/lendário; ativo fora da v1 salvo D2) e caminhos alternativos.
  - **Dependências:** TASK-110. **Critérios/Testes:** grafo revisado contra redundâncias; todo lendário com pré-requisito de investimento na árvore.
  - **Riscos/Complexidade:** média. **Pronto:** grafo aprovado (gate p/ 119–122).

- [ ] `TASK-119` — Custos por nível, requisitos e curvas (Essência, nível, resets, desafios)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 03/Game Design/Crítica/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** fechar a curva por nível (partir de 1/3/6/10/15) calibrada pela economia real (fontes da TASK-123) e os requisitos por faixa de nó.
  - **Dependências:** TASK-118 + estimativas da TASK-123. **Critérios/Testes:** tabela custo×tempo de obtenção p/ iniciante/veterano; sem desbloqueio indiscriminado.
  - **Riscos/Complexidade:** média (balanceamento). **Pronto:** tabela aprovada (gate p/ TASK-128).

- [ ] `TASK-120` — Limites globais de pontos e regras de acumulação (tetos por árvore/global/PvP)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 03/Game Design/Crítica/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** definir teto de pontos investidos (árvore e global), ordem/prioridade de modificadores e a fronteira PvE×PvP×boss×evento de cada bônus.
  - **Dependências:** TASK-118, TASK-119. **Critérios/Testes:** matriz bônus×contexto com teto duro por sistema; aprovação explícita de D3/D4.
  - **Riscos/Complexidade:** média-alta. **Pronto:** limites congelados (gate p/ EPIC 06).

- [ ] `TASK-121` — Catálogo detalhado: Fortuna, Destruição e Resistência (ficha completa por nó)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 03/Game Design/Alta/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** 8–12 habilidades por árvore com a ficha §13 (benefício/nível, limite, aplicação, impacto, complexidade técnica), joia a joia na Fortuna.
  - **Dependências:** TASK-119, TASK-120. **Critérios/Testes:** catálogo sem redundância; cada valor dentro dos tetos da TASK-120.
  - **Riscos/Complexidade:** média. **Pronto:** DOC 05 (metade) aprovado.

- [ ] `TASK-122` — Catálogo detalhado: Arcana, Ascensão e Caçador
  - **EPIC/FASE/PRIORIDADE/TIPO:** 03/Game Design/Alta/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** idem TASK-121 p/ as outras 3 árvores, com olhar por classe na Arcana e teto anti-inflação de XP na Ascensão.
  - **Dependências:** TASK-119, TASK-120. **Critérios/Testes:** idem 121.
  - **Riscos/Complexidade:** média. **Pronto:** DOC 05 completo (gate p/ TASK-116 e EPIC 06).

### EPIC 04 — Economia e recompensas

- [ ] `TASK-123` — Essência Ancestral: definição (saldo × item) e fontes de obtenção
  - **EPIC/FASE/PRIORIDADE/TIPO:** 04/Economia/Crítica/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** recomendar saldo persistido por personagem **[D1]**; mapear fontes (bosses, Blood/Chaos/Devil, invasões, eventos automáticos, diárias/semanais futuras) com quantidades/atividade e anti-farm.
  - **Dependências:** TASK-109. **Critérios/Testes:** tabela fonte×quantidade×limite; tempo até 1º nó e até lendário estimados.
  - **Riscos/Complexidade:** média (inflação). **Pronto:** D1 decidida + tabela aprovada.

- [ ] `TASK-124` — Integração das recompensas de bosses/eventos/missões ao saldo
  - **EPIC/FASE/PRIORIDADE/TIPO:** 04/Economia/Alta/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** desenhar os pontos de concessão (1× por evento/conclusão, idempotente) e limites diários/semanais por fonte.
  - **Dependências:** TASK-123. **Critérios/Testes:** matriz fonte×gatilho×limite; replay de evento não concede 2× (teste na TASK-152).
  - **Riscos/Complexidade:** média. **Pronto:** desenho aprovado (implementação na EPIC 05/06).

- [ ] `TASK-125` — Balanceamento econômico final + Pedra de Reconfiguração (recomendação)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 04/Economia/Alta/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** fechar o modelo econômico completo (fontes×sorvedouros) e recomendar a Pedra: consumível de evento + zen, confirmação dupla, respec por árvore/nó, cooldown **[D5]**.
  - **Dependências:** TASK-119, TASK-123, TASK-124. **Critérios/Testes:** simulação simples de inflação (detalhe na TASK-153) + regra de respec escrita.
  - **Riscos/Complexidade:** média. **Pronto:** D5 decidida.

### EPIC 05 — Backend e persistência

- [ ] `TASK-126` — Entidades EF + migration planejada (skills, estado/saldo, auditoria)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 05/Backend/Crítica/Database — **Status:** PLANEJADA
  - **Objetivo/Contexto:** implementar o modelo da TASK-111 com chaves/índices/unique (personagem+skill), concorrência otimista no saldo e migration reversível com plano de backup.
  - **Escopo/Regras:** migration só com task aprovada; nunca em produção sem backup verificado.
  - **Dependências:** TASK-111. **Critérios/Testes:** migration up/down testada em BD limpo e populado; persistência em restart (demo via initializer espelho p/ testes).
  - **Riscos/Complexidade:** alta. **Pronto:** up/down verdes + rollback documentado.

- [ ] `TASK-127` — Carga/salvamento e hidratação no login (estado → bônus ativos)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 05/Backend/Alta/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** carregar nós/saldo no login, montar o conjunto de bônus ativos e salvar nas transações, sem tocar nos atributos base.
  - **Dependências:** TASK-126. **Critérios/Testes:** religar recarrega exatamente o investido; desconexão não perde/duplica.
  - **Riscos/Complexidade:** média. **Pronto:** ciclo login→jogo→logout íntegro.

- [ ] `TASK-128` — Validações server-side de desbloqueio/evolução (saldo, requisitos, dependências, estado)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 05/Backend/Crítica/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** validar **toda** operação no servidor (nunca confiar no cliente): saldo, nível/resets, pré-requisitos, nível máximo, teto global, estado atual do nó.
  - **Dependências:** TASK-119, TASK-120, TASK-126. **Critérios/Testes:** matriz de rejeição (erro tipado por motivo); replay não consome 2×.
  - **Riscos/Complexidade:** média-alta. **Pronto:** validações aprovadas (gate p/ EPIC 07/08).

- [ ] `TASK-129` — Desbloqueio/evolução transacional com auditoria
  - **EPIC/FASE/PRIORIDADE/TIPO:** 05/Backend/Alta/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** aplicar débito de Essência + nível do nó + registro de auditoria numa única transação; recalcular bônus ao final.
  - **Dependências:** TASK-127, TASK-128. **Critérios/Testes:** falha no meio não deixa saldo/nó dessincronizados; audit log completo.
  - **Riscos/Complexidade:** média. **Pronto:** fluxo E2E servidor verde em teste.

- [ ] `TASK-130` — Reconfiguração (respec) no servidor: consumo da Pedra, reembolso e cooldown **[D5]**
  - **EPIC/FASE/PRIORIDADE/TIPO:** 05/Backend/Alta/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** implementar a regra decidida na TASK-125 (escopo árvore/nó, custo, confirmação server-side, trilha de auditoria).
  - **Dependências:** TASK-125, TASK-129. **Critérios/Testes:** respec não devolve Essência indevida; replay bloqueado.
  - **Riscos/Complexidade:** média. **Pronto:** respec íntegro e auditado.

### EPIC 06 — Sistema de bônus

- [ ] `TASK-131` — Bônus de drop/joias da Fortuna (por joia, com tetos duros)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 06/Bônus/Crítica/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** aplicar multiplicadores calculados dos nós ativos **dentro** do gerador de drop (`DefaultDropGenerator` e correlatos de evento), com teto por tabela de joia e sem bônus de combate.
  - **Dependências:** TASK-109, TASK-121, TASK-128. **Critérios/Testes:** simulação estatística antes/depois por joia; base inalterada sem o nó; teto nunca estourado.
  - **Riscos/Complexidade:** alta (inflação). **Pronto:** drop com/sem Fortuna medido.

- [ ] `TASK-132` — Bônus de Zen e experiência (Fortuna: Golden Touch/Wealth; Ascensão: XP)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 06/Bônus/Alta/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** multiplicadores de zen/XP derivados dos nós, com tetos da TASK-120 e arredondamento único no servidor.
  - **Dependências:** TASK-121, TASK-122, TASK-128. **Critérios/Testes:** ganho medido em mapa fixo com/sem nó; sem efeito colateral em drop além do desenhado.
  - **Riscos/Complexidade:** média. **Pronto:** multiplicadores aprovados.

- [ ] `TASK-133` — Bônus de ataque da Destruição com separação PvE×PvP
  - **EPIC/FASE/PRIORIDADE/TIPO:** 06/Bônus/Crítica/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** dano/crítico/excelente/velocidade via AttributeSystem apenas do lado servidor, contexto PvE (e boss conforme nó); PvP desliga por configuração **[D3]**.
  - **Dependências:** TASK-109, TASK-120, TASK-121. **Critérios/Testes:** DPS PvE com/sem nó; arena PvP idêntico com/sem árvore.
  - **Riscos/Complexidade:** alta (fórmulas de dano). **Pronto:** matriz PvE/PvP medida.

- [ ] `TASK-134` — Bônus defensivos da Resistência (HP, defesa, SD, regen, redução)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 06/Bônus/Alta/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** aplicar via AttributeSystem nos pontos confirmados pela TASK-109, com redução de dano limitada (nunca imunidade por soma).
  - **Dependências:** TASK-109, TASK-121. **Critérios/Testes:** sobrevivência medida em mapa fixo; tetos respeitados inclusive combinados.
  - **Riscos/Complexidade:** alta. **Pronto:** defesa com/sem árvore comparada.

- [ ] `TASK-135` — Bônus mágicos da Arcana por classe (MP, dano mágico, regen, custo)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 06/Bônus/Alta/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** compatibilizar cada nó com as classes (incl. estendidas #8–16) e com custo/regen de mana reais; o que não se aplicar a uma classe fica documentado, não forçado.
  - **Dependências:** TASK-109, TASK-122. **Critérios/Testes:** matriz classe×nó validada; custo de skill nunca negativo.
  - **Riscos/Complexidade:** média-alta. **Pronto:** matriz aprovada.

- [ ] `TASK-136` — Bônus do Caçador (bosses/golden/invasões/ancient) + aplicação dos limites globais
  - **EPIC/FASE/PRIORIDADE/TIPO:** 06/Bônus/Crítica/Backend+GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** dano/recompensa contextual por tipo de criatura/evento no servidor (sem afetar PvP) e enforcement final dos tetos globais da TASK-120 sobre a soma das árvores.
  - **Dependências:** TASK-120, TASK-122, TASK-124. **Critérios/Testes:** boss/golden/invasão medidos; soma de árvores nunca passa o teto global.
  - **Riscos/Complexidade:** alta. **Pronto:** limites globais provados em teste.

### EPIC 07 — Comunicação

- [ ] `TASK-137` — Pacotes de dados da árvore (solicitar/enviar/atualizar recursos)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 07/Integração/Crítica/Network — **Status:** PLANEJADA
  - **Objetivo/Contexto:** implementar as mensagens da TASK-112 nos dois lados (cliente fork + servidor), respeitando limites de tamanho do pipeline S6.
  - **Dependências:** TASK-112, TASK-127. **Critérios/Testes:** login→abrir→receber estado íntegro em PC e (via build Android) sem distorção de protocolo.
  - **Riscos/Complexidade:** alta. **Pronto:** round-trip de dados verde E2E.

- [ ] `TASK-138` — Pacotes de desbloqueio/evolução/reconfiguração + erros tipados
  - **EPIC/FASE/PRIORIDADE/TIPO:** 07/Integração/Crítica/Network — **Status:** PLANEJADA
  - **Objetivo/Contexto:** request/response das operações com código de erro por motivo (saldo/requisito/dependência/estado), idempotência por operação.
  - **Dependências:** TASK-112, TASK-129, TASK-130. **Critérios/Testes:** cada erro da TASK-128 chega ao cliente com texto correto; replay não duplica.
  - **Riscos/Complexidade:** alta. **Pronto:** operações E2E com erros mapeados.

- [ ] `TASK-139` — Sincronização de bônus (login, troca de mapa, desbloqueio em sessão)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 07/Integração/Alta/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** recalcular/aplicar automaticamente os modificadores nos pontos de entrada existentes, sem exigir relog do jogador após desbloquear.
  - **Dependências:** TASK-133..136, TASK-137. **Critérios/Testes:** bônus vale após trocar de mapa e após relogar; remover nó (respec) retira o bônus na sessão.
  - **Riscos/Complexidade:** média. **Pronto:** sincronização provada nos 3 gatilhos.

- [ ] `TASK-140` — Tratamento de erros, desconexão e reenvio (sem cobrança/duplicação)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 07/Integração/Alta/Network — **Status:** PLANEJADA
  - **Objetivo/Contexto:** desenhar/implementar timeout, resposta perdida (cliente consulta estado em vez de repetir débito) e desconexão durante a operação.
  - **Dependências:** TASK-138. **Critérios/Testes:** matar a conexão no meio de um desbloqueio resulta em tudo-ou-nada verificado no próximo login.
  - **Riscos/Complexidade:** alta. **Pronto:** cenários de queda cobertos em teste.

### EPIC 08 — Interface do cliente

- [ ] `TASK-141` — Janela principal do Masteries (NewUI): cabeçalho, saldo, abas-mãe e moldura
  - **EPIC/FASE/PRIORIDADE/TIPO:** 08/Cliente/Alta/Frontend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** criar `NewUIMasteryWindow` registrada no `NewUIManager` (abrir/fechar/atualizar) com cabeçalho MASTERIES SYSTEM, nome da especialização, dados do personagem e moldura do design system.
  - **Arquivos:** novo `client-crossplatform/source/NewUIMasteryWindow.cpp/.h` (+ registro em `NewUIManager`), slots de textura próprios em `_TextureIndex.h`, arte em `Data\AllSeasons\` (isolada, sem junction).
  - **Dependências:** TASK-115, TASK-137. **Critérios/Testes:** janela abre/fecha limpa em 800×600 e ultrawide; nenhuma janela existente regride.
  - **Riscos/Complexidade:** alta. **Pronto:** janela funcional com dados reais do servidor.

- [ ] `TASK-142` — Árvore de nós renderizada (ícones, conexões, estados, indicadores de nível)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 08/Cliente/Alta/Frontend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** desenhar os nós do grafo (TASK-118) com conexões e os 7 estados (TASK-116), dentro dos limites de performance do render legado.
  - **Dependências:** TASK-141, TASK-116. **Critérios/Testes:** todas as 6 árvores legíveis; hover/seleção/bloqueio distintos sem depender só de cor.
  - **Riscos/Complexidade:** alta. **Pronto:** árvore navegável por mouse.

- [ ] `TASK-143` — Painel de detalhes + ações (desbloquear/evoluir/reconfigurar com confirmação)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 08/Cliente/Alta/Frontend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** painel do DOC 04 §8.5 completo; botões chamam a EPIC 07 e refletem erros tipados sem travar a UI.
  - **Dependências:** TASK-142, TASK-138. **Critérios/Testes:** fluxo §12 da doc-mãe ponta a ponta; custo/requisitos conferem com o servidor.
  - **Riscos/Complexidade:** média-alta. **Pronto:** desbloqueio pela UI afeta o servidor (e só ele).

- [ ] `TASK-144` — Navegação da árvore (abas ×6, pan/zoom/scroll, centralizar, teclado)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 08/Cliente/Média/Frontend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** implementar a navegação da spec (TASK-115) com limites que não quebrem o canvas 480h nem o foco de teclado das outras janelas.
  - **Dependências:** TASK-142. **Critérios/Testes:** navegar as 6 árvores sem perder o nó selecionado; fecha/abre preservando última aba (se a spec decidir).
  - **Riscos/Complexidade:** média. **Pronto:** navegação aprovada em jogo.

- [ ] `TASK-145` — Tooltips, feedback visual e animação de desbloqueio
  - **EPIC/FASE/PRIORIDADE/TIPO:** 08/Cliente/Média/UI-UX — **Status:** PLANEJADA
  - **Objetivo/Contexto:** tooltips de nó/benefício, feedback de sucesso/erro e animação discreta ao desbloquear (sem custo de frame no render legado).
  - **Dependências:** TASK-143. **Critérios/Testes:** feedback em todos os erros da TASK-138; FPS sem regressão na cena.
  - **Riscos/Complexidade:** média. **Pronto:** feedback completo e leve.

- [ ] `TASK-146` — Integração cliente-servidor completa (fluxo §12: abrir→consultar→desbloquear→sincronizar)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 08/Cliente/Alta/Frontend+Network — **Status:** PLANEJADA
  - **Objetivo/Contexto:** fechar o laço: solicitar estado ao abrir, atualizar saldo/estados após cada operação e após relog, sem cache dessincronizado.
  - **Dependências:** TASK-139, TASK-143. **Critérios/Testes:** E2E completo em PC; segunda janela/sessão não dessincroniza.
  - **Riscos/Complexidade:** alta. **Pronto:** fluxo §12 verde de ponta a ponta.

- [ ] `TASK-147` — Validação visual em resoluções e Android (mesma janela NewUI)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 08/Cliente/Média/QA — **Status:** PLANEJADA
  - **Objetivo/Contexto:** conferir escala/leitura/toque em 800×600, 1920×1080, 3440×1440 e no build Android (taxas SEASON3B sincronizadas).
  - **Dependências:** TASK-117, TASK-141. **Critérios/Testes:** checklist visual por resolução aprovado; Android abre sem distorcer.
  - **Riscos/Complexidade:** média. **Pronto:** matriz de resoluções assinada.

### EPIC 09 — Testes e qualidade

- [ ] `TASK-148` — Testes unitários de regras (desbloqueio, requisitos, custos, persistência, respec)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 09/QA/Alta/QA — **Status:** PLANEJADA
  - **Objetivo/Contexto:** cobrir a matriz da TASK-128/129/130 (incl. teto global e nós de desafio) em testes automatizados offline, single-worker.
  - **Dependências:** TASK-128..130. **Critérios/Testes:** suíte verde em `-m:1`/`MaxCpuCount=1` conforme regra anti-travamento.
  - **Riscos/Complexidade:** média. **Pronto:** regras provadas sem subir o jogo.

- [ ] `TASK-149` — Testes de integração cliente-servidor, desconexões e sincronização
  - **EPIC/FASE/PRIORIDADE/TIPO:** 09/QA/Alta/QA — **Status:** PLANEJADA
  - **Objetivo/Contexto:** E2E do fluxo §12, queda de conexão no meio da operação, relog e troca de mapa (TASK-139/140).
  - **Dependências:** TASK-146. **Critérios/Testes:** nenhum cenário deixa saldo/nó/bônus dessincronizados.
  - **Riscos/Complexidade:** alta. **Pronto:** integração aprovada.

- [ ] `TASK-150` — Testes dos bônus por sistema e classe (PvE×PvP, drop/zen/XP/dano/defesa/magia/boss)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 09/QA/Alta/QA — **Status:** PLANEJADA
  - **Objetivo/Contexto:** medir cada bônus da EPIC 06 com/sem árvore, por classe (0–15), separando PvE/PvP/boss/evento.
  - **Dependências:** TASK-131..136, TASK-149. **Critérios/Testes:** tabelas antes/depois; qualquer estouro de teto reprova.
  - **Riscos/Complexidade:** alta. **Pronto:** matriz de bônus assinada.

- [ ] `TASK-151` — Testes visuais, de resolução e de performance da janela
  - **EPIC/FASE/PRIORIDADE/TIPO:** 09/QA/Média/QA — **Status:** PLANEJADA
  - **Objetivo/Contexto:** resoluções da TASK-147, FPS com a janela aberta e recálculo de atributos com árvore cheia em mapa movimentado.
  - **Dependências:** TASK-147. **Critérios/Testes:** sem queda de FPS relevante; sem vazamento de foco entre janelas.
  - **Riscos/Complexidade:** média. **Pronto:** performance aprovada.

- [ ] `TASK-152` — Testes de segurança e regressão geral (pacotes manipulados, duplicação, compra indevida)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 09/QA/Crítica/QA — **Status:** PLANEJADA
  - **Objetivo/Contexto:** tentar desbloquear sem saldo/requisito, repetir pacote (replay), forjar/desconectar no meio, e rodar regressão (combate, drop base, lojas atuais, warps).
  - **Dependências:** TASK-149, TASK-150. **Critérios/Testes:** nenhum vetor concede vantagem; regressão verde; evidências arquivadas.
  - **Riscos/Complexidade:** alta. **Pronto:** segurança aprovada (gate dura p/ EPIC 10).

### EPIC 10 — Balanceamento e lançamento

- [ ] `TASK-153` — Simulação de progressão e economia (tempo até marcos, inflação de joias/zen/XP)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 10/Balanceamento/Alta/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** simular com os números das EPIC 03/04 medidos nos testes: tempo ao 1º nó, à primeira árvore e ao lendário, para iniciante e veterano.
  - **Dependências:** TASK-121..125, TASK-150. **Critérios/Testes:** relatório com tempos e taxas; desvios viram ajuste na TASK-154.
  - **Riscos/Complexidade:** média. **Pronto:** simulação aprovada.

- [ ] `TASK-154` — Ajuste fino (custos, bônus, limites, recompensas) a partir das medições
  - **EPIC/FASE/PRIORIDADE/TIPO:** 10/Balanceamento/Alta/GameDesign — **Status:** PLANEJADA
  - **Objetivo/Contexto:** aplicar somente ajustes derivados de evidência (TASK-150/153), sempre via configuração/catálogo — sem hardcode novo no cálculo.
  - **Dependências:** TASK-153 (+150). **Critérios/Testes:** antes/depois medido; nenhum teto global violado.
  - **Riscos/Complexidade:** média. **Pronto:** valores congelados p/ produção.

- [ ] `TASK-155` — Configuração de produção e monitoramento (métricas de uso/economia/alertas)
  - **EPIC/FASE/PRIORIDADE/TIPO:** 10/Lançamento/Média/Backend — **Status:** PLANEJADA
  - **Objetivo/Contexto:** preparar flags/limites de produção, logs de auditoria consultáveis e métricas mínimas (desbloqueios, respecs, inflação por joia).
  - **Dependências:** TASK-154. **Critérios/Testes:** dá para desligar um nó/árvore por configuração sem deploy de código.
  - **Riscos/Complexidade:** média. **Pronto:** produção operável e observável.

- [ ] `TASK-156` — Lançamento faseado e plano de manutenção/rollback
  - **EPIC/FASE/PRIORIDADE/TIPO:** 10/Lançamento/Média/QA — **Status:** PLANEJADA
  - **Objetivo/Contexto:** rollout por etapas (ex.: servidor de teste → grupo → geral), comunicação ao jogador, rollback por migration/config e rotina de manutenção dos valores.
  - **Dependências:** TASK-152, TASK-155. **Critérios/Testes:** plano escrito com critérios de avanço/recuo; rollback ensaiado.
  - **Riscos/Complexidade:** média. **Pronto:** go-live aprovado e reversível.

- [ ] `TASK-157` — Aumentar XP significativamente e densificar spawns de monstros nos mapas de farm
  - **Status:** TODO (investigação concluída em 2026-12-18; valores finais de taxa/escopo a aprovar pelo utilizador antes de implementar)
  - **Prioridade:** P1
  - **Descrição:** Pedido do utilizador: XP muito maior e quantidade de monstros de spawn consideravelmente maior. Diagnóstico no código real do servidor (re-verificar antes de implementar):
    - **XP (fórmula):** `PlayerExperience.CalculateAfterKillAsync` + `AttackableExtensions.CalculateBaseExperience` (base = `((nívelMonstro+25)×nívelMonstro/3)×1.25`, com penalidade se o killer passar +10 níveis e bônus p/ monstro ≥65; summonados = 0). Multiplicadores em ordem: `GameConfiguration.ExperienceRate`/`MasterExperienceRate` (hoje `1.0f` em `GameConfigurationInitializerBase.cs:42` / `DataInitializationBase.cs:313`) × (atributo `ExperienceRate`/`MasterExperienceRate` + `BonusExperienceRate` do jogador) × `GameMapDefinition.ExpMultiplier` (hoje `1` via `BaseMapInitializer.cs:127`). Party (`Party.cs:390+`): × `memberCount` × bônus (`PartyExperienceMultiplier^(n-1)`) × `ExpMultiplier` do mapa do monstro, com taxas normal/master separadas. **Não** mexer na fórmula base nem no nível dos monstros (arrasta HP/dano).
    - **Spawns:** cada mapa define em `CreateMonsterSpawns()` áreas `CreateMonsterSpawn(nº, definição, x1, x2, y1, y2, quantity)` (`BaseMapInitializer.cs:256`) e definições em `CreateMonsters()` (com `RespawnDelay` por monstro). 63/81 mapas têm spawn estático; 18 sem (ver `docs/MAPS_AND_MOVES.md` §6).
  - **Plano:** (1) aprovar valores: taxa global (`ExperienceRate`+`MasterExperienceRate`, ex. 20×/50×/100× — decisão do utilizador) e/ou `ExpMultiplier` por mapa nos mapas de farm; (2) aplicar no initializer S6 (demo em memória = fonte da verdade, como as contas-teste) sem tocar fórmulas; (3) onda 1 de spawns nos mapas de farm principais (ex.: Karutan1/2, Aida, Tarkan, Icarus, KanturuRuins/Relics, SwampOfCalmness, Vulcanus, Ferea quando populado): `quantity` ×2–3, retângulos de área alargados só em tiles caminháveis/vazios (fora de safezone/gates), `RespawnDelay` reduzido (ex.: 10s→3–5s); instâncias de evento (Blood/Chaos/Devil/Kalima/Illusion/Doppelganger/ImperialElite) fora desta onda; (4) medir antes/depois: XP/min solo+party+master num mapa fixo, monstros simultâneos por tela, FPS do cliente e CPU/memória do servidor.
  - **Critérios de aceite:** taxa aplicada medida em jogo (XP/min coerente com o fator escolhido, normal e Master); densidade de spawns visivelmente maior nos mapas da onda 1 sem spawn dentro de geometria/safezone; servidor e cliente sem degradação relevante de performance; progressão (level/resets da conta `eusou`) sem erro; valores finais registrados no backlog/doc de mapas.
  - **Área/arquivos:** `server-openmu/src/Persistence/Initialization/VersionSeasonSix/GameConfigurationInitializer.cs` (+ base se necessário), `BaseMapInitializer.cs` (somente leitura de referência), `Maps/*.cs` dos mapas da onda 1; `docs/MAPS_AND_MOVES.md` para registrar taxas/densidades finais.
  - **Dependências:** TASK-107 (mapas novos vazios — Ferea entra na onda de spawns após populado); decisão de valores do utilizador é pré-requisito de implementação.
  - **Riscos:** inflação de XP/zen/itens se taxa+densidade combinarem sem teto (medir economia junto); lag por excesso de monstros/pacotes de visão — subir em ondas e medir; spawn em tile bloqueado gera monstro preso na geometria — validar área a área.

- [x] `TASK-158` — Corrigir opção "Ataque Automático" do menu de opções (não persiste e pode não acionar)
  - **Status:** DONE (`2026-12-21`, validada ao vivo pelo usuário em `v0.1.0-alpha.27`)
  - **Prioridade:** P1
  - **Descrição:** Pedido do utilizador: a opção de ataque automático no menu de opções não funciona. Diagnóstico no código real do cliente/servidor (re-verificar antes de implementar):
    - **Fluxo do checkbox:** `CNewUIOptionWindow::UpdateMouseEvent` (`NewUIOptionWindow.cpp:87`) alterna `m_bAutoAttack` **sem chamar `SaveOptions()`** — a mudança vale só na sessão atual. `SaveOptions()` (`ZzzOpenData.cpp:4935`) monta `options[20]` com `AUTOATTACK_ON/OFF` e envia `C1 F3 30` (`wsclientinline.h:1680`), mas só é chamado em logout/warp (`NewUICustomMessageBox.cpp:2439/2466/2495`, `NewUIMoveCommandWindow.cpp:509`, `ZzzInterface.cpp:7414`, `CSMapServer.cpp:74`) — nunca ao marcar o checkbox.
    - **Roundtrip servidor:** `CharacterKeyConfigurationPacketHandlerPlugIn` (0xF3/0x30) grava `character.KeyConfiguration`; ao entrar no mundo `Player.cs:2265` → `ApplyKeyConfigurationPlugIn` devolve o blob; `ReceiveOption` (`WSclient.cpp:9758`) lê `Data->GameOption` e força `SetAutoAttack(true/false)` conforme bit `AUTOATTACK_ON` (0x01, `_define.h:298`).
    - **Causa-raiz de persistência:** `CreateDefaultKeyConfiguration()` (`CharacterInitialization.cs:111`) retorna `byte[20]=0` — `GameOption=0` ⇒ `ReceiveOption` força `SetAutoAttack(false)` em **todo login** até que `SaveOptions()` tenha sido chamado ao menos uma vez na vida da personagem. Combinado com o checkbox não chamar `SaveOptions()`, o utilizador marcou a opção, saiu do jogo (chama `SaveOptions` nos fluxos de logout padrão) e mesmo assim pode perder a preferência se o logout não passar por esses caminhos (ex.: crash, fecho direto, warp por `SendRequestMoveMap` sem o caminho que grava).
    - **Causa-raiz de acionamento (suspeita, confirmar em runtime):** a máquina de auto-ataque vive em `MoveHero()` (`ZzzInterface.cpp:7655`): exige `IsAutoAttack() && Attacking==1 && SelectedCharacter!=-1`. `Attacking=1` só é setado em `ZzzInterface.cpp:7776` (clique com alvo selecionado). `SelectObjects()` (`ZzzInterface.cpp:8150`) roda antes e, se `IsAutoAttack()` for true, limpa `SelectedCharacter`/`Attacking` quando `MouseLButton||MouseLButtonPush||MouseRButton||MouseRButtonPush` está ativo ou alvo morreu (`ZzzInterface.cpp:8165-8180`) — ou seja, **segurar/clicar o mouse zera o alvo** e o auto-ataque só religa no próximo frame sem botão pressionado. Se `MouseLButtonPush` permanecer true por frames consecutivos (padrão `KEY_PRESS→KEY_REPEAT` em `NewUICommon.cpp:470-500`, sem limpeza automática), o alvo nunca estabiliza e o ataque automático nunca sustenta. `AutoMouseLimitTime` = 3600 s (`ZzzInterface.cpp:97`) também desarma após 1 h de LMB pressionado.
    - **Ordem de inicialização:** `InitGame()` (`WSclient.cpp:715`) seta `SetAutoAttack(true)` no login, mas `ReceiveOption` chega depois e pode sobrescrever para `false` (byte[20]=0 do servidor).
  - **Plano (em ordem, cada passo verificado):**
    1. **[DONE 2026-12-19] Persistência (cliente):** `SaveOptions()` chamado imediatamente após alternar `m_bAutoAttack` em `NewUIOptionWindow.cpp:87` (idem whisper/slide para consistência) — envia `C1 F3 30` e o servidor grava.
    2. **[DONE 2026-12-19] Padrão do servidor:** `CreateDefaultKeyConfiguration()` (`CharacterInitialization.cs:111`) agora seta `AUTOATTACK_ON` (0x01) no byte `20` do blob, alinhando o default do servidor com `InitGame()` do cliente. **Nota:** personagens existentes com `byte[20]=0` explícito continuam desligados — precisam marcar o checkbox uma vez (agora persistido); sem migração de dados.
    3. **Acionamento em runtime:** reproduzir em jogo (marcar checkbox → clicar monstro → soltar mouse) e instrumentar/ler `Attacking`/`SelectedCharacter`/`MouseLButtonPush` por frame; se confirmar que `SelectObjects()` zera o alvo com `MouseLButtonPush` preso, corrigir a limpeza (ex.: tratar `KEY_REPEAT` diferente de `KEY_PRESS` no gate, ou não limpar `SelectedCharacter` em frame de `KEY_PRESS` do próprio clique que selecionou o alvo).
    4. **Validação:** marcar opção → matar monstro com auto-ataque sustentado → relogar → opção continua marcada e auto-ataque ativo no primeiro login seguinte; whisper/slide-help sem regressão; `SaveOptions()` não dispara spam de pacotes (só no toggle).
  - **Critérios de aceite:** opção marcada persiste entre sessões (servidor grava e devolve `AUTOATTACK_ON`); clicar num monstro após marcar inicia e **sustenta** o ataque automático sem precisar segurar o mouse; desmarcar interrompe; sem regressão em teclas Q/W/E/R de skill nem no fluxo de logout/warp.
  - **Área/arquivos:** `client-crossplatform/source/NewUIOptionWindow.cpp` (toggle + `SaveOptions`), `client-crossplatform/source/ZzzOpenData.cpp` (`SaveOptions`, referência), `client-crossplatform/source/ZzzInterface.cpp` (`MoveHero` 7655/7776, `SelectObjects` 8150) e `client-crossplatform/source/WSclient.cpp` (`InitGame` 715, `ReceiveOption` 9735) só se o passo 3 confirmar; `server-openmu/src/GameLogic/CharacterInitialization.cs` (`CreateDefaultKeyConfiguration`).
  - **Dependências:** nenhuma bloqueante; passo 3 depende de reprodução em runtime com servidor + cliente de teste (`run-pc-test`).
  - **Riscos:** chamar `SaveOptions()` no toggle pode enviar `C1 F3 30` com hotkeys ainda não prontas se o jogador estiver em cena incompleta — validar contexto; mudar o default do servidor afeta contas novas (desejável) e exigir tratamento para contas existentes com blob zero; mexer no gate de `SelectObjects` pode afetar other comportamentos de seleção (trade, party, NPC) — restringir ao caminho de auto-ataque.

## P2 — Média
- [x] `TASK-006` — Fase 0/Build PC: Instalar VS 2022 Build Tools em `I:\MuGlok-Dev\`, compilar cliente C++ Windows (`Main.sln`) e montar staging
  - **Status:** DONE
  - **Prioridade:** P2
  - **Descrição:** Instalado VS 2022 Build Tools (`I:\MuGlok-Dev\VS2022BuildTools`, `MSBuild 17.14.60.43110`, MSVC `14.44.35207` Win32/x86, ATL/MFC, Windows SDK `10.0.26100.0`), corrigidas regressões Win32 (`stdafx.h`, `ZzzCharacter.cpp`, `ZzzInfomation.cpp`, `Main.vcxproj` PCH `NotUsing`, `PacketManager.h`, `Protect.h`, `GameBootstrapTexture.cpp`, `GameConnectServerBootstrap.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.cpp`, `OpenGLESRenderBackend.cpp`), compilado `Main.exe` (`Release|x86` → `Global Release|Win32`, `$env:CL="/MP2"`, `/m:1`), criada ferramenta `tools/gen_client_configs.cpp` e montado staging `I:\MuGlok-Dev\run-pc-test\` sobre `I:\MuExemploComData\Data`.
  - **Critérios de aceite:** Build MSBuild `exit 0` gerando `Main.exe` real (`7.252.480` bytes, SHA-256 `D4DCAF361BE73306AC82A8C58EEB175D4151B15EDD10A98D9A5FFB7B1B0DFA58`) e staging pronto sem modificar `I:\MuExemploComData`.

- [x] `TASK-008` — Fase 4 (integração completa): Integrar `mu-launcher.exe` ao cliente PC com catálogo HTTP real e patcher SHA-256
  - **Status:** DONE (`2026-12-17`)
  - **Prioridade:** P1
  - **Descrição:** Corrigida descoberta portátil de `launcher.config.json` (ao lado de `mu-launcher.exe` com resolução relativa de `clientDirectory`/`clientExecutablePath`), corrigida detecção de processo `Main.exe` em `GameClient.ts` (evitando falso positivo de `mu-launcher.exe` na busca `"MU"`), criado servidor HTTP local de catálogo e patcher SHA-256 (`tools/patch-server.js`, 497 arquivos / 43,6 MB em `http://127.0.0.1:8088`), empacotado `mu-launcher.exe` no Windows (`npm test` 19/19, `npm run lint` 0 erros, `npm run package` exit 0) e integrado em `I:\MuGlok-Dev\run-pc-test\launcher\` + atalho `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd`.
  - **Critérios de aceite:** Usuário abrir `MuGlokLauncher.cmd` (ou `launcher\mu-launcher.exe`), confirmar painel de servidor/notícias, clicar em **Play** (ou **Repair Client**) e entrar no jogo via `Main.exe`.
  - **Dependências:** `TASK-002`, `TASK-010`, `TASK-013`.
  - **Área/arquivos:** `launcher-pc/`, `tools/patch-server.js`, `I:\MuGlok-Dev\run-pc-test\launcher\`.

- [x] `TASK-082` — Corrigir loop infinito nas 9 skills de Rage Fighter (`260`–`268`) + suporte cliente a `Phoenix Shot` (`270`) (`v0.1.0-alpha.21`)
  - **Status:** DONE (`2026-12-17`, validado ao vivo pelo usuário)
  - **Prioridade:** P1
  - **Descrição:** Na auditoria completa de todas as skills/ações do cliente, identificou-se que `Defined_Global.h` ativa `PBG_ADD_NEWCHAR_MONK_SKILL` sem `PBG_ADD_NEWCHAR_MONK_ANI`, deixando o bloco de parada `[PLAYER_SKILL_THRUST..PLAYER_SKILL_HP_UP_OURFORCES]` (`247..255`) em `ZzzCharacter.cpp::PlayerStopAnimationSetting` compilado fora e fazendo todas as 9 skills do Rage Fighter (`Killing Blow` 260, `Beast Uppercut` 261, `Chain Drive` 262, `Dark Side` 263, `Dragon Roar` 264, `Dragon Slasher` 265, `Ignore Defense` 266, `Increase Health` 267, `Increase Block` 268) repetirem infinitamente após 1 ciclo (em vez de ativar `PBG_ADD_NEWCHAR_MONK_ANI` globalmente, pois os índices `256..282` de `_enum.h` divergem em -1 de `Player.bmd` `257..283`). Aplicada correção cirúrgica sob `#elif defined(PBG_ADD_NEWCHAR_MONK_SKILL)` em `ZzzCharacter.cpp` (incluindo reset de `InitDarksideTarget`/`InitConsecutiveState`/`InitEffectOnce` para `Hero`) e `GOBoid.cpp` (Fenrir `FENRIR_STAND`), e adicionado suporte cliente a `AT_SKILL_PHOENIX_SHOT = 270` (`SkillManager.h`, `SkillManager.cpp`, `ZzzInterface.cpp`, `MonkSystem.cpp`, `WSclient.cpp`).
  - **Critérios de aceite:** Todas as 9 skills de RF executam 1 ciclo limpo e param sem travar movimento; `Phoenix Shot` (`270`) conjura, anima, aplica dano via OpenMU e encerra sem loop; nenhuma regressão nas demais skills já operacionais.

- [x] `TASK-083` — Corrigir enquadramento de classes novas no `CharMakeWin` (`Crusader`, `Mage_Lemuria` e `#8`–`#16`), pacotes `LevelUp`/`AddPoint` (HUD `C`) e colisão da arena em Lorencia (`World1`) (`v0.1.0-alpha.22`)
  - **Status:** DONE (`2026-12-17`, validado ao vivo pelo usuário)
  - **Prioridade:** P0
  - **Descrição:** Corrigidos 4 bugs reportados no cliente PC: (1) Em `CharMakeWin.cpp::RenderCreateCharacter`, reset de `o->Position` antes de `MoveCharacterCamera` para `CharacterView.Class >= CLASS_GROWLANCER` e escalas/offsets medidos por classe (`GL 8.30`, `RW 7.85`, `Slayer 8.35`, `GC 5.70`, `WW 7.50`, `Mage_Lemuria 0.086`, `IK 7.35`, `Alchemist 8.80`, `Crusader 0.137` — corrigindo `NewFace13` altura `1159.04` e `NewFace16` altura `730.16` que saíam da câmera, e aproximando `#8`–`#16` para altura equivalente ao `DW` `~98-100`); (2) Em `WSclient.cpp`, adicionados branches `IsOpenMuSeason6Profile()` com `ReadU16LE` em `ReceiveLevelUp` (`0xF3 0x05`, pacote `CharacterLevelUpdateRef` de 24B) e `ReceiveAddPoint` (`0xF3 0x06`, pacote `CharacterStatIncreaseResponseRef` de 12B, com guarda anti-underflow em `LevelUpPoint`), corrigindo números aleatórios no HUD (`C`) ao subir de nível; (3) No staging `I:\MuGlok-Dev\run-pc-test\Data\World1`, substituída a junction para `I:\Cliente ME - Medium\Data\World1` por pasta isolada copiando texturas e sobrescrevendo `EncTerrain1.att/.map/.obj`, `TerrainHeight.ozb` e `TerrainLight.ozj` a partir de `I:\MuExemploComData\Data\World1` (verificado `center_ring_diffs = 0` contra `Terrain1.att` do servidor, preservando `Cliente ME - Medium` intacto).
  - **Critérios de aceite:** `Crusader` e `Mage` aparecem corretamente na criação de personagem com câmera próxima como o `DW`; HUD (`C`) exibe `LevelUpPoint` real após `LevelUp` e distribuição de pontos; personagem caminha livremente no centro de Lorencia sem teleportar/rubber-banding.
  - **Área/arquivos:** `client-crossplatform/source/CharMakeWin.cpp`, `client-crossplatform/source/WSclient.cpp`, staging `I:\MuGlok-Dev\run-pc-test\Data\World1`.

- [x] `TASK-100` — Restaurar cores dos títulos e atributos nos tooltips de itens (`RenderTipTextList` / `RenderTextList`) (`v0.1.0-alpha.23`)
  - **Status:** DONE (`2026-12-17`, validado ao vivo pelo usuário)
  - **Prioridade:** P1
  - **Descrição:** Após a migração para `RenderBackend`, `ZzzOpenglUtil.cpp::RenderBitmap` passou a gravar cor de vértice branca fixa `(1,1,1,alpha)`, ignorando `glColor3f(...)`. Em `ZzzInventory.cpp::RenderTipTextList` e `RenderTextList`, as linhas ainda mantinham `SetTextColor(0xffffffff)` e dependiam de `glColor3f`, fazendo com que todos os títulos e opções de itens aparecessem brancos sobre fundo preto opaco. Criado `client-crossplatform/source/Platform/TipTextColor.h` (`ResolveTipTextColorStyle(int)`) mapeando os códigos `TEXT_COLOR_*` (`0..13`) para RGBA de texto e fundo reais, aplicado via `SetTextColor`/`SetBgColor` em `RenderTipTextList` e `RenderTextList`, ajustada transparência da caixa de tooltip (`0.82f` preenchimento / borda `0.25f, 0.9f`) com `EndRenderColor()`, e ampliada a limpeza de `TextListColor`/`TextBold`/`TextList` em `RenderItemInfo` para todos os 50 slots.
  - **Critérios de aceite:** Títulos de itens (Normal, `+7..+15`, Excellent, Ancient, Socket, Archangel, Joias, Asas) e atributos (requisitos não atendidos, incompatibilidade de classe, Luck/Skill/Add/Excellent, Harmony, 380 PvP, Sockets, Ancient set, expiração) exibem suas cores características do MU Online.
  - **Área/arquivos:** `client-crossplatform/source/Platform/TipTextColor.h`, `client-crossplatform/source/ZzzInventory.cpp`, `client-crossplatform/test/client-assets/TipTextColorTests.cpp`.

- [x] `TASK-101` — Investigar e corrigir comportamento intermitente do `/move` e tecla `M` (`movereq_eng.bmd` vs OpenMU `WarpList`)
  - **Status:** DONE (`2026-12-21`, validada ao vivo pelo usuário em `v0.1.0-alpha.28`, commit `9071c50a`)
  - **Prioridade:** P2
  - **Descrição:** Usuário relatou que `/move` às vezes funciona e às vezes falha; além disso `NewUIHotKey.cpp` está com o atalho `'M'` comentado e `movereq_eng.bmd` possui índices divergentes/ausentes em relação ao OpenMU (`LorenMarket` `48` vs `44`, `Crywolf` `26`, `LorenDeep` `24`, `Barracks` `53`, etc.). Pausada por decisão do usuário para priorizar a inclusão dos mapas faltantes (`TASK-103`/`TASK-102`).
  - **Implementado e publicado (`2026-12-19`, `v0.1.0-alpha.28`):**
    - **Dados:** `movereq_por.bmd` e `movereq_spn.bmd` do staging alinhados à WarpList do servidor (mesmos `50` registros de `movereq.bmd`/`movereq_eng.bmd`, hash `689e05e4...`; originais em `I:\MuGlok-Dev\backups\movereq-20261218\`) — antes eram `52` registros antigos e quebravam `/move`/janela quando o cliente usava `Por`/`Spn`. Os 4 arquivos `movereq*` do staging agora são idênticos (`689e05e4...`).
    - **Cliente — tecla `M`:** reativado `Toggle(INTERFACE_MOVEMAP)` nos dois blocos comentados de `NewUIHotKey.cpp` (cadeia principal e `eBuff_DuelWatch`).
    - **Cliente — `/move` nominal:** `IsIllegalMovementByUsingMsg` (`ZzzInterface.cpp`) passou a casar o nome do mapa como **token exato** (helper `Platform/MapNameTokenMatch.h`), evitando falso positivo por prefixo (`/move Atlans2`/`Atlans3` eram bloqueados como `Atlans` com helper equipado, embora a janela os permitisse); `/move Atlans`/`Icarus` seguem bloqueados com as mesmas regras de helper/asa/anel.
  - **Validação (`2026-12-19`):** teste offline `MapNameTokenMatchTests.cpp` (`-Wall -Wextra -Werror`) `ALL PASSED (checks=19, failures=0)`; `MSBuild Main.vcxproj "Global Release|Win32"` (`/m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false`, `CL=/MP1`) `BUILD_EXIT=0`; `Main.exe` `7.531.008` bytes (`SHA-256 e53b6f71f6af9a12a3121c81fa82f764fc78bfff5f1dbb3506997ab62a1e7ddc`); implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup do `alpha.27` em `I:\MuGlok-Dev\backups\main-exe-20261219\Main.exe.alpha27`); patch server `8088` recarregado (`515` arquivos / `46.058.267` bytes, manifest com `Main.exe` `e53b6f71...` e os 4 `movereq*` `689e05e4...`); smoke test `SMOKE_ALIVE_30S=True` (`127.0.0.1:44405`, `Login Scene init success`, `Main Scene init success`); prerelease `v0.1.0-alpha.28`.
  - **Pendência:** validação ao vivo pelo utilizador (`M` abre/fecha a janela, clique nas linhas envia o warp e `/move <mapa>` determinístico nos 50 warps). A cena de destino cair na tela de login em alguns mapas continua sendo a `TASK-104` (fora do escopo desta task).
  - **Critérios de aceite:** Todos os comandos `/move <mapa>` e a janela `M` funcionam de forma determinística para todos os mapas habilitados no OpenMU, sem falhas silenciosas.

- [ ] `TASK-102` — Fase 2 de mapas: decifrador `ModulusCryptor` (`ATT\x01`/`MAP\x01`/`OBJ`) e importação dos ~38 mapas oficiais Season 7–19 de `I:\RealMu`
  - **Status:** TODO
  - **Prioridade:** P2
  - **Descrição:** `I:\RealMu\Data` contém ~38 mundos pós-Season 6 adicionais (`World92` Acheron oficial, `World94..99`, `101`, `103`, `111..147`, `161`, `200`, incluindo Nars, Nixies Lake, Kubera Mine, Deep Dungeon, Atlans Abyss, Scorched Canyon, etc.) cifrados com cabeçalhos `ATT\x01`/`MAP\x01` (ModulusCryptor AES/Twofish/RC6/CAST5/IDEA + compressão) e objetos `Object*` em BMD v15. Implementar conversor `ATT\x01`/`MAP\x01`→legado ou suporte direto em `ZzzLodTerrain`/`ZzzObject` e importar cada mapa validando spawns, NPCs, gates e texturas sem quebrar o loading.
  - **Critérios de aceite:** Decifrador validado em lote sobre os `World*` do RealMu; cada mapa importado abre sem artefatos ou erro de textura e tem spawns/portais caminháveis no OpenMU.

- [x] `TASK-103` — Fase 1 de mapas: implementar todos os `7` mapas nativos do staging + desbloquear `4` warps Season 6 (`v0.1.0-alpha.26`)
  - **Status:** DONE (`2026-12-21`, validada ao vivo pelo usuário em `v0.1.0-alpha.26`)
  - **Prioridade:** P1
  - **Descrição:** Implementados ponta a ponta todos os `7` mapas nativos já presentes no staging (`I:\MuGlok-Dev\run-pc-test\Data`) e ausentes no OpenMU (`Map 75 Uruk Coast`, `Map 76 Acheron Sanctuary`, `Map 82 Event Square`, `Map 84 Acheron`, `Map 85 Debenter`, `Map 87 Ferea`, `Map 92 Custom Arena`), além do desbloqueio de `4` warps Season 6 faltantes/travados (`LorenDeep 24`, `Crywolf 26`, `Loren_Market 44`, `Barracks 53`).
    - **OpenMU (`VersionSeasonSix`):** criado [generate_staging_maps.py](file:///home/bob/MuGlok/tools/generate_staging_maps.py) extraindo `Terrain{76,77,83,85,86,88,93}.att` (`65.539` bytes cada, embutidos no `.csproj`); criada classe base [CustomStagingMapBase.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Maps/CustomStagingMapBase.cs) e os `7` inicializadores (`UrukCoast`, `AcheronSanctuary`, `EventSquare`, `Acheron`, `Debenter`, `Ferea`, `CustomArena`) registrados em [GameMapsInitializer.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/GameMapsInitializer.cs) com NPCs `240`/`253` e spawns caminháveis verificados (`441..449`); adicionados em [Gates.cs](file:///home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Gates.cs) os target gates `355, 357, 359, 361, 363, 365, 367, 393..396`, enter gates de saída para Lorencia (`356, 358, 360, 362, 364, 366, 368`) + `4` portais internos de Debenter (`387..390`), e warps `24, 26, 44, 53, 64..70`.
    - **Cliente PC (`Main.exe`, `v0.1.0-alpha.26`):** elevado `MAX_WORLD_OBJECTS` de `160` para `256` em [_enum.h](file:///home/bob/MuGlok/client-crossplatform/source/_enum.h); adicionados os `7` valores `WD_*` em [MapManager.h](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.h); generalizado [CustomMapRegistry.h](file:///home/bob/MuGlok/client-crossplatform/source/Platform/CustomMapRegistry.h) (`CustomMapDef`, `IsAcceptedWorldFileMapId`, `GetCustomMapExitPortal`, `47` gates e `9` warps `44, 49, 64..70`); generalizada carga de `MODEL_WARP` de saída em [MapManager.cpp](file:///home/bob/MuGlok/client-crossplatform/source/MapManager.cpp).
  - **Critérios de aceite:** entrar nos `7` novos mapas e nos `4` warps S6 via `/move`, andar/renderizar sem travar, caçar monstros, usar NPCs e retornar pelo portal de saída — validado ao vivo pelo usuário.
  - **Validação parcial (`2026-12-18`):** `CustomMapRegistryTests.cpp` (`124/124 PASS`), OpenMU `ExtendedClassesSkillsDataTest` (**`5/5 PASS`**, incluindo `AllStagingCustomMapsAreConfiguredAsync`), OpenMU Release (`0 Error(s)`, `pid=129930`, `44405`/`45901`/`5080`), MSBuild `Global Release|Win32` (`0 Error(s)`, `46s`, `Main.exe` `7.530.496` bytes SHA-256 `01f13b7f...`), patcher `8088` verificado (`46.058.427` bytes) e prerelease **`v0.1.0-alpha.26`** publicada.

## Combat Engine + Smart Hunt Roadmap (`TASK-159`–`TASK-192`)
> Especificação completa, riscos, testes e critérios de aceite em [docs/combat-engine/TASKS_BACKLOG.md](file:///home/bob/MuGlok/docs/combat-engine/TASKS_BACKLOG.md) (ver também [PROJECT_AUDIT.md](file:///home/bob/MuGlok/docs/combat-engine/PROJECT_AUDIT.md), [COMBAT_ENGINE_ARCHITECTURE.md](file:///home/bob/MuGlok/docs/combat-engine/COMBAT_ENGINE_ARCHITECTURE.md), [IMPLEMENTATION_ROADMAP.md](file:///home/bob/MuGlok/docs/combat-engine/IMPLEMENTATION_ROADMAP.md), [TEST_STRATEGY.md](file:///home/bob/MuGlok/docs/combat-engine/TEST_STRATEGY.md) e [FEASIBILITY_REPORT.md](file:///home/bob/MuGlok/docs/combat-engine/FEASIBILITY_REPORT.md)).

- [ ] `TASK-159` — Fundação Mobile: `MobileControlsTypes.h` e `MobileTouchRouter` (multi-touch real por `pointerId` + `ReleaseAllPointers()`)
  - **Status:** PARTIAL_PENDING_PHONE_VALIDATION (`2026-12-23` — semi-concluída; offline `100/100 PASS` + compilada/assinada; pendente validação multi-touch no celular físico)
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/{MobileControlsTypes.h,MobileTouchRouter.h,MobileTouchRouter.cpp}`, `client-crossplatform/test/mobile-controls/MobileTouchRouterTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`, `client-crossplatform/android/app/src/main/cpp/android_bootstrap.cpp`.
  - **Isolamento PC:** zero arquivos Win32/`Main.vcxproj` alterados.
- [ ] `TASK-160` — Fundação Mobile: emissão real de `MouseRButton` no Android + `MobileGestureRecognizer` (`Tap`, `LongPress`, `DoubleTap`, pinça/rotação 2 dedos)
  - **Status:** PARTIAL_PENDING_PHONE_VALIDATION (`2026-12-23` — semi-concluída; offline `32/32` + `100/100 PASS` + compilada/assinada; pendente teste de gestos no celular físico)
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/{MobileControlsTypes.h,MobileGestureRecognizer.h,MobileGestureRecognizer.cpp,MobileTouchRouter.h,MobileTouchRouter.cpp}`, `client-crossplatform/test/mobile-controls/{MobileGestureRecognizerTests.cpp,MobileTouchRouterTests.cpp}`, `client-crossplatform/android/app/src/main/cpp/{CMakeLists.txt,android_bootstrap.cpp}`.
  - **Isolamento PC:** zero arquivos Win32/`Main.vcxproj` alterados.
- [ ] `TASK-161` — Fundação Mobile: remoção de hover-gate em `CNewUISkillList::UpdateMouseEvent()` e ocultação de `RenderCursor()` em modo touch
  - **Status:** PARTIAL_PENDING_PHONE_VALIDATION (`2026-12-23` — semi-concluída; **ocultação de `RenderCursor()` validada ao vivo no MuMu**, troca de skills em 1 toque pendente de validação no celular físico)
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/NewUIMainFrameWindow.cpp`, `client-crossplatform/source/ZzzScene.cpp`.
- [ ] `TASK-162` — Fundação Mobile: toque, tooltip e drag-and-drop no `CNewUIMyInventory` / `CNewUIInventoryCtrl`
  - **Status:** PARTIAL_PENDING_PHONE_VALIDATION (`2026-12-23` — semi-concluída; offline `16/16 PASS` + compilada/assinada; pendente teste no celular físico)
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/MobileInventoryTouchPolicy.h`, `client-crossplatform/test/mobile-controls/MobileInventoryTouchPolicyTests.cpp`, `client-crossplatform/source/{NewUIInventoryCtrl.h,NewUIInventoryCtrl.cpp,NewUIMyInventory.cpp}`.
- [ ] `TASK-163` — Gate de regressão da Etapa A (Android dev/full APK + PC `MSBuild`)
  - **Status:** PARTIAL_PENDING_PHONE_VALIDATION (`2026-12-23` — semi-concluída; `MSBuild` `exit 0` `7.531.520B` `3bc1fc73...`; APK full **`v0.1.0-alpha.29`** publicado em https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.29 — `1.330.746.342B`, SHA-256 `1b6e5273...`, `apksigner` v2 OK, `19.828` assets; ocultação do cursor validada no MuMu, demais gestos pendentes no celular físico).
  - **Prioridade:** P0
- [ ] `TASK-164` — Etapa B: `MobileVirtualJoystick` sobre `PathFinding2` + `MobileControlsBridge`
  - **Status:** IMPLEMENTED_PENDING_VALIDATION (`2026-12-23` — `MobileVirtualJoystickTests` `33/33 PASS`, total `190/190 PASS` em 5 suítes offline; código apenas no WSL enquanto `task-8905` empacota `v0.1.0-alpha.29`; ativação visual virá em `TASK-165` `MobileHudOverlay`).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/{MobileVirtualJoystick.h,MobileVirtualJoystick.cpp,MobileControlsBridge.h,MobileControlsBridge.cpp}`, `client-crossplatform/test/mobile-controls/MobileVirtualJoystickTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`, `client-crossplatform/source/ZzzInterface.cpp` (`#if defined(__ANDROID__)`).
- [ ] `TASK-165` — Etapa B: `MobileHudLayout` responsivo/safe-area + `MobileHudOverlay` OpenGL ES + bridge multi-touch
  - **Status:** IMPLEMENTED_PENDING_VALIDATION (`2026-12-23` — `MobileHudLayoutTests` `528/528 PASS`, total `718/718 PASS` em 6 suítes offline; zero sobreposição em `4:3`, `16:9`, `20:9`, `21:9`; código apenas no WSL enquanto `task-8905` finaliza `v0.1.0-alpha.29`).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/{MobileHudLayout.h,MobileHudLayout.cpp,MobileHudOverlay.h,MobileHudOverlay.cpp,MobileControlsBridge.h,MobileControlsBridge.cpp}`, `client-crossplatform/test/mobile-controls/MobileHudLayoutTests.cpp`, `client-crossplatform/android/app/src/main/cpp/{CMakeLists.txt,android_bootstrap.cpp}`, `client-crossplatform/source/ZzzScene.cpp` (`#if defined(__ANDROID__)`).
- [ ] `TASK-166` — Etapa B: Ações reais do cluster de combate (`ATK`, `TGT`, `LOOT`, `S1..S4`, poções `Q/W/E/R`)
  - **Status:** IMPLEMENTED_PENDING_VALIDATION (`2026-12-23` — `MobileCombatClusterTests` `39/39 PASS`, total `757/757 PASS` em 7 suítes offline; 100% isolado do `Main.exe`).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/{MobileCombatCluster.h,MobileCombatCluster.cpp,MobileControlsBridge.h,MobileControlsBridge.cpp}`, `client-crossplatform/test/mobile-controls/MobileCombatClusterTests.cpp`, `client-crossplatform/android/app/src/main/cpp/{CMakeLists.txt,android_bootstrap.cpp}`, `client-crossplatform/source/{NewUIMainFrameWindow.h,NewUIMainFrameWindow.cpp,ZzzInterface.cpp}` (`#if defined(__ANDROID__)`).
- [ ] `TASK-167` — Etapa B: Barra retrátil de atalhos (`MAP/MINI/INV/CHAR/PTY/GLD/CMD/AUTO/ALT/PVP/ESC`), botão `CHAT`/IME e menu contextual de jogador
  - **Status:** IMPLEMENTED_PENDING_VALIDATION (`2026-12-23` — `MobileHudLayoutTests` `2188/2188 PASS`, `MobileCombatClusterTests` `50/50 PASS`, total **`2428/2428 PASS`** em 7 suítes offline; 100% isolado do `Main.exe`).
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/{MobileHudLayout.h,MobileHudLayout.cpp,MobileCombatCluster.h,MobileCombatCluster.cpp,MobileControlsBridge.h,MobileControlsBridge.cpp}`, `client-crossplatform/test/mobile-controls/{MobileHudLayoutTests.cpp,MobileCombatClusterTests.cpp}`, `client-crossplatform/source/{ZzzInterface.cpp,NewUIHotKey.cpp}` (`#if defined(__ANDROID__)`), `client-crossplatform/android/app/src/main/cpp/android_bootstrap.cpp`.
- [ ] `TASK-168` — Etapa B: Câmera 3D touch (pinça zoom, rotação 2 dedos e botão `CAM` reset `F10`)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `MobileCameraTouchControllerTests` `15/15 PASS`, `MobileTouchRouterTests` `110/110 PASS`, `MobileHudLayoutTests` `2304/2304 PASS`; compilada/assinada no gate `TASK-169`).
  - **Prioridade:** P2
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/{MobileCameraTouchController.h,MobileTouchRouter.h,MobileTouchRouter.cpp,MobileHudLayout.h,MobileHudLayout.cpp,MobileCombatCluster.h,MobileControlsBridge.h,MobileControlsBridge.cpp}`, `client-crossplatform/test/mobile-controls/{MobileCameraTouchControllerTests.cpp,MobileTouchRouterTests.cpp,MobileHudLayoutTests.cpp}`, `client-crossplatform/source/Camera3D.cpp` (`#if defined(__ANDROID__)`), `client-crossplatform/android/app/src/main/cpp/android_bootstrap.cpp`.
- [ ] `TASK-169` — Gate de validação simultânea da Etapa B (PC `MSBuild` + APK dev Android + MuMu)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `MSBuild` `exit 0` `7.531.520B` `98aad031...`; Gradle `exit 0` `107.4s` `4.680.627B` `40287b95...`; `apksigner` v2 OK; `2569/2569 PASS` offline; instalação pendente pois o MuMu está offline).
  - **Prioridade:** P0
- [ ] `TASK-170` — Etapa C: `CombatTypes.h` e `TargetManager` (Lock, Cycle, Smart Target)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `TargetManagerTests` `37/37 PASS`; compilada/assinada no gate Etapa C: PC `MSBUILD_EXIT=0` + APK dev `4a1c15be...`, `.so` `14.243.024B` `CRC 0x55f97f81`).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/Combat/{CombatTypes.h,TargetManager.h,TargetManager.cpp}`, `client-crossplatform/test/combat/TargetManagerTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-171` — Etapa C: `SkillController` unificado sobre snapshots de `CSkillManager`
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `SkillControllerTests` `28/28 PASS`; 14 status determinísticos + bônus Dark Horse `+2` + regra Charisma DL; compilada/assinada no gate Etapa C).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/Combat/{SkillController.h,SkillController.cpp}`, `client-crossplatform/test/combat/SkillControllerTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-172` — Etapa C: `SkillQueue` limitada e anti-spam (buffer fixo `max=3`, TTL, limpeza em morte/warp)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `SkillQueueTests` `32/32 PASS`; ring-buffer sem alocação; compilada/assinada no gate Etapa C).
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/Combat/{SkillQueue.h,SkillQueue.cpp}`, `client-crossplatform/test/combat/SkillQueueTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-173` — Etapa C: `ComboAssistant` orientado a estado (sem macro cego)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `ComboAssistantTests` `26/26 PASS`; avança apenas por confirmação real de estado, exige `player_action_active`, timeout/troca de alvo/morte resetam; compilada/assinada no gate Etapa C).
  - **Prioridade:** P2
  - **Arquivos:** `client-crossplatform/source/Platform/Combat/{ComboAssistant.h,ComboAssistant.cpp}`, `client-crossplatform/test/combat/ComboAssistantTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-174` — Etapa C: `CombatProfileStore` (6 perfis + serialização atômica `.tmp` + rename)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `CombatProfileStoreTests` `34/34 PASS`; bloqueia sobrescrita de `client_runtime.ini`, clamps seguros e tolerância a entrada corrompida; compilada/assinada no gate Etapa C).
  - **Prioridade:** P2
  - **Arquivos:** `client-crossplatform/source/Platform/Combat/{CombatProfileStore.h,CombatProfileStore.cpp}`, `client-crossplatform/test/combat/CombatProfileStoreTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-175` — Etapa C: `CombatHudIndicators` + banner compacto topo-central no `MobileHudOverlay` (dados reais)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `CombatHudIndicatorsTests` `34/34 PASS`; target/distância, `SkillDelay[]` real em `S1..S4`, contagem real de buffs/debuffs sem timer/ping falso; compilada/assinada no gate Etapa C).
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/Combat/{CombatHudIndicators.h,CombatHudIndicators.cpp}`, `client-crossplatform/test/combat/CombatHudIndicatorsTests.cpp`, `client-crossplatform/source/Platform/MobileControls/{MobileControlsBridge.h,MobileControlsBridge.cpp,MobileHudOverlay.cpp}`, `client-crossplatform/source/ZzzInterface.cpp` (`#if defined(__ANDROID__)`), `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-176` — Etapa D: FSM `SmartHuntController` (área, raio, âncora e interrupções)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `SmartHuntFsmTests` `21/21 PASS`; compilada/assinada no gate Etapa D: PC `MSBUILD_EXIT=0` `3ed63564...`, APK dev `9f94f0ae...`, `.so` `14.277.120B` `CRC 0xd89acd9c`).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/Automation/{SmartHuntTypes.h,SmartHuntController.h,SmartHuntController.cpp}`, `client-crossplatform/test/automation/SmartHuntFsmTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-177` — Etapa D: Seleção estritamente PvE e fallback de skill (`SmartHuntController`)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `SmartHuntFsmTests` `21/21 PASS`; filtro estrito `EntityKind::Monster`, fallback sem mana/CD, blacklist fixa, leash; compilada/assinada no gate Etapa D).
  - **Prioridade:** P0
- [ ] `TASK-178` — Etapa D: `AutoPotionController` (HP/MP, prioridade `HP > MP`, intervalo seguro e Secret Potions)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `AutoPotionControllerTests` `11/11 PASS`; compilada/assinada no gate Etapa D).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/Automation/{AutoPotionController.h,AutoPotionController.cpp}`, `client-crossplatform/test/automation/AutoPotionControllerTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-179` — Etapa D: `AutoBuffController` (presença real do buff sem timers inventados + retry-backoff)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `AutoBuffControllerTests` `8/8 PASS`; compilada/assinada no gate Etapa D).
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/Automation/{AutoBuffController.h,AutoBuffController.cpp}`, `client-crossplatform/test/automation/AutoBuffControllerTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-180` — Etapa D: `AutoLootFilter` (categorias, whitelist/blacklist, espaço livre e cooldown anti-flood)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `AutoLootFilterTests` `13/13 PASS`; blacklist vence whitelist, Zen ignora inventário cheio, cooldown pós-recusa `0x22`; compilada/assinada no gate Etapa D).
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/Automation/{AutoLootFilter.h,AutoLootFilter.cpp}`, `client-crossplatform/test/automation/AutoLootFilterTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-181` — Etapa D: `AutoReturnPolicy` (`TownPortalScroll` → `WarpToCity` → `PauseOnly` e bloqueio em evento)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `AutoReturnPolicyTests` `8/8 PASS`; verifica nível/Zen/mapa restrito; compilada/assinada no gate Etapa D).
  - **Prioridade:** P2
  - **Arquivos:** `client-crossplatform/source/Platform/Automation/{AutoReturnPolicy.h,AutoReturnPolicy.cpp}`, `client-crossplatform/test/automation/AutoReturnPolicyTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-182` — Etapa D: `SmartHuntPanelModel` + painel compacto retrátil `HUNT` no `MobileHudOverlay`
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `SmartHuntPanelModelTests` `17/17 PASS`, `MobileHudLayoutTests` `2424/2424 PASS` com 26 botões sem sobreposição em `4:3`–`21:9`; compilada/assinada no gate Etapa D).
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/Automation/{SmartHuntPanelModel.h,SmartHuntPanelModel.cpp}`, `client-crossplatform/test/automation/SmartHuntPanelModelTests.cpp`, `client-crossplatform/source/Platform/MobileControls/{MobileHudLayout.h,MobileHudLayout.cpp,MobileControlsBridge.h,MobileControlsBridge.cpp,MobileHudOverlay.cpp}`, `client-crossplatform/test/mobile-controls/MobileHudLayoutTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-183` — Etapa E: `ClassCombatCatalog` (7 classes clássicas)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `ClassCombatCatalogTests` `91/91 PASS`; IDs 100% reais de `docs/SKILLS_16_CLASSES_MAP.md`, filtro `HasLearnedSkillFn`, compilada no PC `33cfca71...` e APK full `04f02a20...`).
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/Combat/{ClassCombatCatalog.h,ClassCombatCatalog.cpp}`, `client-crossplatform/test/combat/ClassCombatCatalogTests.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`.
- [ ] `TASK-184` — Etapa E: Catálogo 16 classes (`#8`–`#16` `available_on_android=false`) + ativação Android opcional
  - **Status:** PARTIAL_CATALOG_ONLY (`2026-12-23` — metadados `#8`–`#16` validados em `ClassCombatCatalogTests` `91/91 PASS`; ativação das flags experimentais `#8`–`#16` no Android mantida adiada para preservar boot estável).
  - **Prioridade:** P2
- [ ] `TASK-185` — Etapa E: Validação prática por classe (PvE e PvP assistido)
  - **Status:** PENDING_LIVE_VALIDATION (`2026-12-23` — aguardando teste ao vivo nas 7 classes clássicas no APK full).
  - **Prioridade:** P1
- [ ] `TASK-186` — Etapa F: `CombatTelemetry` + `CombatHistoryRing` (`256` eventos reais) + hooks Android em `WSclient.cpp`
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `CombatTelemetryTests` `18/18 PASS`; ganchos `#if defined(__ANDROID__)` em `ReceiveDamage`/`ReceiveAttackDamage`/`ReceiveDieExp*`/`ReceiveDie`/`ReceiveGetItem`; exportação atômica com bloqueio de `client_runtime.ini`).
  - **Prioridade:** P1
  - **Arquivos:** `client-crossplatform/source/Platform/Telemetry/{TelemetryTypes.h,CombatHistoryRing.h,CombatHistoryRing.cpp,CombatTelemetry.h,CombatTelemetry.cpp}`, `client-crossplatform/test/telemetry/CombatTelemetryTests.cpp`, `client-crossplatform/source/WSclient.cpp` (`#if defined(__ANDROID__)`), `client-crossplatform/source/Platform/MobileControls/MobileControlsBridge.{h,cpp}`.
- [ ] `TASK-187` — Etapa F: `MobilePreferencesStore` + `MobileInputDevicePolicy` (preservando `client_runtime.ini`)
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `MobilePreferencesStoreTests` `21/21 PASS`; merge atômico preservando `ProtocolProfile`/`ConnectServerHost`/`Resolution`/`WindowMode` e override manual anti-falso-positivo de emulador).
  - **Prioridade:** P2
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/{MobileInputDevicePolicy.h,MobilePreferencesStore.h,MobilePreferencesStore.cpp}`, `client-crossplatform/test/mobile-controls/MobilePreferencesStoreTests.cpp`.
- [ ] `TASK-188` — Etapa F: Auditoria de performance, regressão PC × Android
  - **Status:** PC_VALIDATED_PENDING_ANDROID_LIVE (`2026-12-23` — **Bloco 1 PC aprovado ao vivo pelo usuário** em `I:\MuGlok-Dev\run-pc-test\Main.exe` `33cfca71...` com zero regressão desktop; `CombatEnginePerfTests`: **`0.170 µs/frame`** vs orçamento `500 µs/frame`; `24/24` suítes `3.089/3.089 PASS`; falta sessão Android ao vivo 30 min e `/tmp/openmu-live.log`).
  - **Prioridade:** P0
- [ ] `TASK-189` — Etapa F: Build final APK completo (`-WithClientData`), assinatura v2 e validação limpa
  - **Status:** COMPILED_PENDING_LIVE_VALIDATION (`2026-12-23` — `GRADLE_EXIT=0` `417.6s`, `I:\MuGlok-Dev\releases\MuGlok-android-full-combat-engine-arm64-v8a-debug.apk`, `1.330.803.136B`, `SHA-256 04f02a202cae0078d703a0ba4c0e072c992d07810ff5fecd1b0966b0a400bae7`, `apksigner` v2 OK; pendente instalação/teste ao vivo e release opcional).
  - **Prioridade:** P1
- [ ] `TASK-193` — Android: Correção de toque no inventário, equipamentos (equipar/desequipar armadura) e HUDs abertos
  - **Status:** COMPILED_PENDING_PHONE_VALIDATION (`2026-12-23` — refresh de `m_iPointedSlot`/`m_iPointedSquareIndex` em `CNewUIMyInventory::UpdateMouseEvent()`, bloqueio de drop acidental dentro do inventário, double-tap em `cItemMove::RightClickMoveItem()`, remoção de hover-gate em `RadioProcess()`/`Process()`, expansão de `right_panel_open` em `ZzzScene.cpp` para `24` janelas e dock topo-esquerdo de `MENU`/`CHAT` em `MobileHudLayout.cpp`; `24/24` suítes `3.091/3.091 PASS`, `MSBUILD_EXIT=0` `424571fc...`, APK full `v0.1.0-alpha.30` `bf968642...`, `apksigner` v2 OK).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/{NewUIMyInventory.cpp,ItemMove.cpp,NewUIButton.cpp,ZzzScene.cpp}`, `client-crossplatform/source/Platform/MobileControls/MobileHudLayout.cpp`, `client-crossplatform/test/mobile-controls/MobileHudLayoutTests.cpp`.
- [ ] `TASK-194` — Rota LAN Windows → WSL2 (`44405`/`45901`) + flag `-ServerHost` no build Android + Release `v0.1.0-alpha.30`
  - **Status:** PARTIAL_SERVER_LIST_OK (`2026-12-23` — usuário confirmou no celular físico que o APK abre e exibe o servidor para conectar via Wi-Fi local; falta login/entrada em jogo após `TASK-195`/`TASK-196`).
  - **Prioridade:** P0
  - **Arquivos:** `tools/setup-lan-mobile-forward.ps1`, `tools/build-android-apk-safe.ps1`.
- [ ] `TASK-195` — Android: Teclado virtual IME via `MuNativeActivity` (`EditText` sentinela + ponte JNI thread-safe)
  - **Status:** COMPILED_PENDING_PHONE_VALIDATION (`2026-12-23` — `MuNativeActivity.java`, `AndroidManifest.xml`, fila JNI thread-safe em `android_bootstrap.cpp` e `NotifyAndroidSoftKeyboard(true)` em `CUITextInputBox::GiveFocus`; `classes.dex`+`classes2.dex` verificados no APK `v0.1.0-alpha.31`).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/android/app/src/main/java/com/roxgaming/mu/MuNativeActivity.java`, `client-crossplatform/android/app/src/main/AndroidManifest.xml`, `client-crossplatform/android/app/src/main/cpp/android_bootstrap.cpp`, `client-crossplatform/source/Platform/LegacyAndroidUiCompat.cpp`.
- [ ] `TASK-196` — Android: Tela de Login responsiva e tocável (`340×216`, `y=34` acima do teclado)
  - **Status:** SUPERSEDED_BY_TASK_198 (`2026-12-24` — substituída pelo redesign Obsidian & Antique Gold `348×264` em `y=20` em `TASK-198`).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/LoginWin.cpp`, `client-crossplatform/source/UIControls.cpp`, `client-crossplatform/source/Platform/MobileControls/MobileHudOverlay.cpp`.
- [ ] `TASK-197` — Android: Correção definitiva do teclado IME (letras + números + símbolos + backspace via `System.loadLibrary` + `RegisterNatives` + full-text sync)
  - **Status:** PARTIAL_LOGIN_OK_PENDING_FULL_VALIDATION (`2026-12-24` — usuário confirmou ao vivo em `v0.1.0-alpha.34` que o login está funcionando; falta confirmar Enter fechando teclado em `TASK-199` e digitação em chat/criação de personagem).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/AndroidImeTextFilter.h`, `client-crossplatform/source/Platform/LegacyAndroidUiCompat.{h,cpp}`, `client-crossplatform/android/app/src/main/java/com/roxgaming/mu/MuNativeActivity.java`, `client-crossplatform/android/app/src/main/cpp/android_bootstrap.cpp`.
- [ ] `TASK-198` — Android: Redesign profissional Obsidian & Antique Gold + botões táteis grandes nas 7 telas pré-jogo
  - **Status:** PARTIAL_LOGIN_OK_PENDING_FULL_VALIDATION (`2026-12-24` — usuário confirmou ao vivo em `v0.1.0-alpha.34` visual e login OK; falta validar todas as abas/modais secundários em jogo).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/MobilePreGame{Layout,Ui}.{h,cpp}`, `client-crossplatform/source/{LoginWin,ServerSelWin,LoginMainWin,CharSelMainWin,CharMakeWin,SysMenuWin,MsgWin}.{h,cpp}`, `client-crossplatform/source/{UIControls,ZzzScene}.cpp`, `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt`, `client-crossplatform/test/mobile-controls/MobilePreGameLayoutTests.cpp`.
- [ ] `TASK-199` — Android: Fechar teclado virtual ao pressionar Enter/Done (revelar botão de login/ação)
  - **Status:** COMPILED_PENDING_PHONE_VALIDATION (`2026-12-24` — `IME_ACTION_DONE` + `hideSoftKeyboard()` em `onEditorAction`/`KEYCODE_ENTER` em `MuNativeActivity.java` e `BlurAndroidTextInputBox()` + `NotifyAndroidSoftKeyboard(false)` em `android_bootstrap.cpp` sem auto-submit no login/personagem; incluído em `v0.1.0-alpha.35`).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/android/app/src/main/java/com/roxgaming/mu/MuNativeActivity.java`, `client-crossplatform/android/app/src/main/cpp/android_bootstrap.cpp`.
- [ ] `TASK-200` — Android: Corrigir interação por toque em NPCs no mundo (`MoveHero` stale `SelectedNpc` + fallback 2D `34pt`)
  - **Status:** COMPILED_PENDING_PHONE_VALIDATION (`2026-12-24` — causa-raiz: `MoveHero()` rodava e consumia `MouseLButtonPush` antes de `CreateScreenVector`/`SelectObjects()` atualizarem `SelectedNpc` para o toque atual; criado `MobileNpcTapPicker.h` + `PickNearestNpcForMobileTap` + refresh imediato sob `#if defined(__ANDROID__)` em `ZzzInterface.cpp`; `MobileNpcTapPickerTests` `12/12 PASS`, `MSBUILD_EXIT=0` `0cd2f3d7...`, APK full `v0.1.0-alpha.35` `1f254f18...`, `apksigner` v2 OK).
  - **Prioridade:** P0
  - **Arquivos:** `client-crossplatform/source/Platform/MobileControls/MobileNpcTapPicker.h`, `client-crossplatform/source/ZzzInterface.cpp`, `client-crossplatform/test/mobile-controls/MobileNpcTapPickerTests.cpp`.
- [ ] `TASK-190`–`TASK-192` — **Opcionais / Servidor (fora do caminho crítico):** duração real de buffs no pacote `0x07`, sync opcional `MuHelper` (`0xBF 0x51`/`0xAE`), auditoria de rate-limit servidor (`TODO`).
- [ ] `TASK-216` — **Android: Correção definitiva de Drag-and-Drop no Inventário, Baú e Equipamentos** (`IN_PROGRESS_PENDING_APK_RELEASE`)
  - **Prioridade:** P0 | **Arquivos:** `MobileInventoryTouchPolicy.h`, `NewUIInventoryCtrl.cpp`, `MobileHudLayout.{h,cpp}`, `android_bootstrap.cpp`, `NewUIMyInventory.cpp`, `MobileInventoryTouchPolicyTests.cpp`.
- [ ] `TASK-217` — **Android: Zoom Global de UI (`MobileUiZoom` `100%–135%`) para ampliar itens, skills, joias e HUD**
  - **Prioridade:** P0 | **Arquivos:** `MobilePreferencesStore.{h,cpp}`, `MobileHudLayout.{h,cpp}`, `MobileControlsBridge.{h,cpp}`, `AndroidGameInit.cpp`, `android_bootstrap.cpp`, `ZzzScene.cpp`.
- [ ] `TASK-218` — **Android: Corrigir giro no próprio corpo ao virar para esquerda e colisão com construções no Joystick**
  - **Prioridade:** P0 | **Arquivos:** `MobileVirtualJoystick.{h,cpp}`, `ZzzInterface.cpp`, `ZzzAI.cpp`, `MobileVirtualJoystickTests.cpp`.
- [ ] `TASK-219` — **PC + Android: Desempenho Cliente–Servidor (`TCP_NODELAY`, drenagem de recv no Android e sincronia de ataque/posição de monstros)**
  - **Prioridade:** P1 | **Arquivos:** `WSctlc.cpp`, `AndroidNetworkPollCompat.cpp`, `WSclient.cpp`.
- [ ] `TASK-220` — **Android: Corrigir Menu Options (gráficos, volume, auto attack, whisper, ajuda) no estilo Obsidian & Antique Gold**
  - **Prioridade:** P0 | **Arquivos:** `NewUIOptionWindow.{h,cpp}`.
- [ ] `TASK-221` — **Android: Corrigir botão OK na tela "Desconectado do Servidor" (encerramento limpo da Activity)**
  - **Prioridade:** P0 | **Arquivos:** `AndroidWin32Compat.{h,cpp}`, `android_bootstrap.cpp`.
- [ ] `TASK-222` — **PC + Android: Opção "Lembrar login e senha" (salvar/limpar credenciais localmente sem commitar)**
  - **Prioridade:** P1 | **Arquivos:** `LoginWin.{h,cpp}`, `MobilePreGameLayout.{h,cpp}`, `MobilePreGameUi.{h,cpp}`, `MobilePreferencesStore.{h,cpp}`, `MobileControlsBridge.{h,cpp}`, `MuNativeActivity.java`, `android_bootstrap.cpp`.
- [ ] `TASK-223` — **Android: Habilitar todas as 16 classes na Criação de Personagem (paridade com Windows)**
  - **Prioridade:** P0 | **Arquivos:** `Defined_Global.h`, `CharMakeWin.cpp`, `CMakeLists.txt`.
- [ ] `TASK-224` — **Android: Regra Global de Tamanho de Fonte (`MobileHudFontScale`) + Identidade Visual Unificada (estilo Login HUD)**
  - **Prioridade:** P0 | **Arquivos:** `MobileHudOverlay.{h,cpp}`, `NewUIMoveCommandWindow.cpp`, `NewUIOptionWindow.cpp`, `NewUICommandWindow.cpp`, `NewUIChatInputBox.cpp`, `NewUIStorageInventory.cpp`, `NewUIMyInventory.cpp`.
- [ ] `TASK-225` — **Android: Auto Loot Personalizado (configurável por categoria: Zen, Joias, Excelentes, Ancient, Poções, Equipamentos, Livros/Scrolls, Evento/Quest, Tudo)**
  - **Prioridade:** P1 | **Arquivos:** `Platform/MobileControls/MobileAutoLoot.{h,cpp}`, `MobilePreferencesStore.{h,cpp}`, `MobileHudLayout.{h,cpp}`, `MobileHudOverlay.cpp`, `MobileControlsBridge.{h,cpp}`, `ZzzInterface.cpp`, `CMakeLists.txt`, `test/mobile-controls/MobileAutoLootTests.cpp`.
- [ ] `TASK-226` — **PC + Android: Corrigir Chat Local, Chat de Guild, Party e Whisper (mensagem direta)**
  - **Prioridade:** P0 | **Arquivos:** `NewUIChatInputBox.{h,cpp}`, `Platform/LegacyAndroidUiCompat.cpp`.
- [ ] `TASK-227` — **Android: Integrar modo PvP ao Auto Attack (atacar jogadores e monstros quando PvP + Auto Attack ativos fora de safezone)**
  - **Prioridade:** P1 | **Arquivos:** `MobileCombatCluster.{h,cpp}`, `ZzzInterface.cpp`, `MobileCombatClusterTests.cpp`.
- [ ] `TASK-228` — **PC + Android: Corrigir janela CMD (Trade, Buy, Party, Whisper, Guild, Follow, Duel) — alinhamento de botões + execução por toque**
  - **Prioridade:** P0 | **Arquivos:** `NewUICommandWindow.{h,cpp}`, `ZzzInterface.cpp`.
- [ ] `TASK-229` — **Windows PC: HUD discreto e configurável de Auto Attack + Auto Loot (com filtro por nome de item independente do nível +0..+15, Auto HP/MP e modo PvP)**
  - **Prioridade:** P0 | **Arquivos:** `Platform/MobileControls/MobileAutoLoot.h`, `Platform/Win32AutoHelperConfig.h`, `Platform/Win32AutoHelperUi.{h,cpp}`, `Main.vcxproj`, `Winmain.cpp`, `ZzzScene.cpp`, `ZzzInterface.cpp`, `test/client-config/Win32AutoHelperConfigTests.cpp`.
- [ ] `ENH-002`–`ENH-020` — **MU Season 6 Enhanced v1 (`M0`–`M5`: Profiler, Config/Options, HUD *Obsidian & Antique Gold*, Atmosfera Leve, FX Equipamentos, Piloto Lorencia)** (`COMPILED_PENDING_LIVE_VALIDATION`, `v0.1.0-alpha.41`)
  - **Prioridade:** P0 | **Arquivos:** `docs/remaster/*`, `Platform/Enhanced/{EnhancedConfig,EnhancedFrameProfiler,EnhancedUiStyle,EnhancedAtmosphere,EnhancedEquipmentFx}.{h,cpp}`, `NewUIOptionWindow.{h,cpp}`, `NewUIMainFrameWindow.cpp`, `NewUIMyInventory.cpp`, `NewUIInventoryCtrl.cpp`, `NewUIButton.cpp`, `NewUICharacterInfoWindow.cpp`, `NewUIStorageInventory.cpp`, `NewUITrade.cpp`, `ZzzInventory.cpp`, `ZzzAI.cpp`, `ZzzScene.cpp`, `ZzzOpenglUtil.cpp`, `ZzzObject.cpp`, `MobilePreferencesStore.{h,cpp}`, `MobileControlsBridge.cpp`, `Main.vcxproj`, `CMakeLists.txt`, `test/enhanced/*.cpp`.
  - **Verificação (`2026-12-28`):** C++17 `-Wall -Wextra -Werror`: **`6/6` suítes (`162/162 PASS, 0 failures`)**; Windows `Main.exe`: **`MSBUILD_EXIT=0` (`14.7s`, `7.609.344` B, `+26.6 KB`, SHA-256 `97a0641a6ffc01ce82debebc5ea94cad1dcbfd383dc4a695dcd5fb8b0169eb6c`)**; Android Full APK `arm64-v8a`: **`GRADLE_EXIT=0` (`765.4s`, `APKSIGNER_EXIT=0` v2, `1.335.389.276` B, `+39.584` B / `+38.6 KB` < 2 MB, SHA-256 `c0923c31a539a4ffc81c591b59be2afb28ebf7c324202d3794b3fe2c5fef2000`)**.
- [ ] `ENH-001` / `ENH-021` / `ENH-022` — **Baseline M0 (`Remaster=OFF` + `FPS Debug=ON`) e Comparação A/B Lorencia (`Remaster=ON`)** (`PENDING_USER_LIVE_BENCHMARK`)
- [ ] `TASK-230` — **Windows PC: Mover `AUTO ON` / `CFG` do topo-esquerdo (que cobria o mapa) para `ESC → Opções → aba Auto`** (`COMPILED_PENDING_LIVE_VALIDATION`, `v0.1.0-alpha.42`)
  - **Prioridade:** P0 | **Arquivos:** `Platform/Win32AutoHelperUi.{h,cpp}`, `NewUIOptionWindow.cpp`.
- [ ] `LT-001`–`LT-011` — **Árvore do Legado (*Legacy of Power*) V1 (`OpenMU` + PC Tecla `T` + Android `LEG`)** (`COMPILED_PENDING_LIVE_VALIDATION`, `v0.1.0-alpha.42`)
  - **Prioridade:** P0 | **Arquivos:** `docs/legacy-tree/*`, `docs/PROTOCOL_GATE_OPENMU.md`, `server-openmu/src/DataModel/Entities/Character.cs`, `server-openmu/src/GameLogic/LegacyTree/*`, `GameLogic/Attributes/LegacyTreePowerUps.cs`, `GameLogic/PlugIns/LegacyBossRewardPlugIn.cs`, `GameLogic/Views/Character/ILegacyTreeViewPlugIn.cs`, `GameServer/RemoteView/Character/{LegacyTreePacketExtensions,LegacyTreeViewPlugIn}.cs`, `GameServer/MessageHandler/Character/LegacyTree*PacketHandlerPlugIn.cs`, `tests/MUnique.OpenMU.Tests/LegacyTreeTests.cs`, `client-crossplatform/source/Platform/LegacyTree/*`, `NewUILegacyTreeWindow.{h,cpp}`, `NewUISystem.{h,cpp}`, `_enum.h`, `NewUIHotKey.cpp`, `WSclient.cpp`, `wsclientinline.h`, `MobileHudLayout.{h,cpp}`, `MobileControlsBridge.cpp`, `ZzzInterface.cpp`, `ZzzScene.cpp`, `Main.vcxproj`, `CMakeLists.txt`, `test/legacy-tree/LegacyTreeTests.cpp`.
  - **Verificação (`2026-12-28`):** C++17 **`9/9` suítes (`12.396/12.396 PASS, 0 failures`)**; OpenMU **`LegacyTreeTests 5/5 PASS`** e `Startup.csproj` Release **`0 Error(s)`**; PC `Main.exe` **`MSBUILD_EXIT=0` (`7.830.528` B, SHA-256 `1dfb5ae10f6e62016a956953cf6450fbd7956389b418908037e2510ad2ff96f1`)**; Android Full APK **`GRADLE_EXIT=0` (`753.8s`, `APKSIGNER_EXIT=0` v2, `1.335.409.275` B, `+19.5 KB`, SHA-256 `c9c935bebeb817a9210db2842892ecbb94e3972b93aafcfc14a1bfd940fcbb5d`)**.

## Em andamento
Nenhuma.

## Bloqueadas
Nenhuma.

## Implementadas, aguardando validação
- `TASK-159`–`TASK-163` — **Etapa A Fundação Mobile (`PARTIAL_PENDING_PHONE_VALIDATION`)**: ocultação do cursor validada no MuMu; gestos multi-touch, `MouseRButton`, skills sem hover e inventário touch pendentes de teste no celular físico.
- `TASK-164` — `MobileVirtualJoystick` + `MobileControlsBridge` (offline `33/33 PASS`; aguardando gate Android).
- `TASK-165` — `MobileHudLayout` + `MobileHudOverlay` OpenGL ES (offline `528/528 PASS`, zero sobreposição em `4:3`–`21:9`; aguardando gate Android).
- `TASK-166` — `MobileCombatCluster` + ações `ATK`/`TGT`/`LOOT`/`S1..S4`/`Q..R` (offline `50/50 PASS`; aguardando gate Android).
- `TASK-167` — Barra retrátil 11 atalhos + `CHAT`/IME + menu contextual de jogador (offline `2188/2188`→`2304/2304 PASS`; compilada/assinada no gate `TASK-169`).
- `TASK-170`–`TASK-175` — **Etapa C Competitive Combat Engine (`COMPILED_PENDING_LIVE_VALIDATION`)**: `TargetManager`, `SkillController`, `SkillQueue`, `ComboAssistant`, `CombatProfileStore` e `CombatHudIndicators` integrados ao HUD Android (`14/14` suítes `2.760/2.760 PASS`; PC `MSBuild exit 0` `3ed63564...`; APK dev `4a1c15be...`, `.so` `14.243.024B` `CRC 0x55f97f81`, `apksigner` v2 OK; pendente validação ao vivo).
- `TASK-199`–`TASK-200` — **Fechar Teclado no Enter + Fix Toque em NPCs (`v0.1.0-alpha.35`, `COMPILED_PENDING_PHONE_VALIDATION`)**: `1f254f18...` (`1.335.307.369B`, `classes.dex`+`classes2.dex`, `apksigner` v2 OK); PC `0cd2f3d7...`.
- `TASK-201` — **Fix Joystick Virtual (`v0.1.0-alpha.36`, `COMPILED_PENDING_PHONE_VALIDATION`)**: corrigida projeção inversa `R_z(-CameraAngle[2])` (antes rotacionada 90°), adicionada parada imediata ao soltar/voltar à deadzone (`ConsumePendingStop()`), atualização de `TargetX`/`TargetY`, preservação de `floating_anchor` e renderização circular (`virtual_radius * min(g_fScreenRate_x, g_fScreenRate_y)`). Offline `44/44 PASS`; PC `7bc26a27...`; APK `152359f6...` (`apksigner` v2 OK).
- `TASK-202` — **Personalização de Cores e Tamanho do HUD (`v0.1.0-alpha.36`, `COMPILED_PENDING_PHONE_VALIDATION`)**: criado `MobileHudStyle.h` (6 paletas: Ouro, Rubi, Azul, Verde, Roxo, Cinza), `MobileHudColorTheme` em `MobilePreferencesStore`, botão `HUD` no menu expansível e painel **PERSONALIZAR HUD** (`tamanho 75%–130%`, `opacidade 30%–100%`, 6 cores, `JOY: FIXO/FLUT`, `PADRAO`, `OK`) persistido em `internalDataPath/mobile_hud_prefs.ini`. Offline `37/37` + `9848/9848 PASS`; PC `7bc26a27...`; APK `152359f6...` (`apksigner` v2 OK).
- `TASK-203` — **Margem Direita + Botões Maiores + Tela Cheia Imersiva (`v0.1.0-alpha.37`, `COMPILED_PENDING_PHONE_VALIDATION`)**: `MuNativeActivity.java` ativa modo imersivo sticky (`statusBars`+`navigationBars` ocultas); `MobileHudLayout.cpp` aplica `safe_right>=44`/`safe_left>=28` em widescreen e amplia botões (`ATK 60`, `TGT/LOOT 38`, `S1..S4 34`, `Q..R 32`, `MENU/CHAT 52×30`, atalhos `38×26`). Offline `9848/9848 PASS`; PC `2d0642a3...`; APK `bcc9b50c...`.
- `TASK-204` — **Fix Tela Preta ao Trocar de App (`v0.1.0-alpha.37`, `COMPILED_PENDING_PHONE_VALIDATION`)**: `AndroidEglWindow.{h,cpp}` (`SuspendSurface`/`ResumeSurface`/`HasPreservedContext`) + `android_bootstrap.cpp` preservam `EGLContext`, texturas, shaders e rede durante `APP_CMD_TERM_WINDOW`/`APP_CMD_INIT_WINDOW`.
- `TASK-205` — **Fix Ícones Originais da Barra Inferior (`v0.1.0-alpha.37`, `COMPILED_PENDING_PHONE_VALIDATION`)**: `NewUIMainFrameWindow.cpp` (`#if defined(__ANDROID__)`) mantém `m_BtnChaInfo`/`m_BtnMyInven`/`m_BtnGuild`/`m_BtnParty` sincronizados com `GetCenterX(640)` e dispara toggle imediato no toque (`51pt` altura), pulando o bloco baseado em release para evitar duplo-toggle.
- `TASK-206` — **Persistência Dupla Fail-Safe de Preferências HUD (`v0.1.0-alpha.38`, `COMPILED_PENDING_PHONE_VALIDATION`)**: `AndroidManifest.xml` (`allowBackup="true"`), fallback `fopen/fwrite` em `MobilePreferencesStore.cpp`, callbacks externos em `MobileControlsBridge.{h,cpp}` + flush no `CustomizerClose`, e `SharedPreferences` síncrono (`.commit()`) via JNI em `MuNativeActivity.java` + `android_bootstrap.cpp`. Offline `41/41 PASS`; PC `MSBUILD_EXIT=0`; APK `1dadbca6...` (`apksigner` v2 OK).
- `TASK-207` — **Janela Move Command (`M`/`MAP`) Ampliada e Paginada 1-Toque (`v0.1.0-alpha.38`, `COMPILED_PENDING_PHONE_VALIDATION`)**: modal centralizado Obsidian & Antique Gold em `NewUIMoveCommandWindow.cpp` (`#if defined(__ANDROID__)`, `300–380×376`, `10` linhas/página, `row_h=26`, `< ANT`, `PROX >`, `X`, `FECHAR`), warp imediato com 1 toque (`SendRequestMoveMap`) e consumo de toques no backdrop. PC `MSBUILD_EXIT=0`; APK `1dadbca6...`.
- `TASK-208` — **Botão Universal `FECHAR` + `X FECHAR` no MiniMap (`v0.1.0-alpha.38`, `COMPILED_PENDING_PHONE_VALIDATION`)**: `CloseActivePanel` (`FECHAR` carmesim/dourado) no topo-esquerdo de `MobileHudLayout`/`MobileHudOverlay` quando `right_panel_open` (agora incluindo `INTERFACE_MINI_MAP` e `INTERFACE_MASTER_LEVEL` em `ZzzScene.cpp`), fecha `MiniMap`/`MoveMap`/`HideAll()` em `ZzzInterface.cpp`, e botão **`X FECHAR`** (`78×32`) em `NewUIMiniMap.cpp` (`#if defined(__ANDROID__)`). Offline `9849/9849 PASS`; PC `MSBUILD_EXIT=0`; APK `1dadbca6...`.
- `TASK-209` — **Barra de Chat Android com `ENVIAR` e `X` (`v0.1.0-alpha.39`, `COMPILED_PENDING_LIVE_VALIDATION`)**: `SubmitChatMessage()` extraído em `NewUIChatInputBox.{h,cpp}` + barra centralizada Obsidian & Antique Gold (`ENVIAR`, `X`, placeholder) e `modal_or_chat_open` checando `INTERFACE_CHATINPUTBOX` (`ZzzScene.cpp`).
- `TASK-210` — **Controle Persistente de Fonte dos Botões do HUD (`v0.1.0-alpha.39`, `COMPILED_PENDING_LIVE_VALIDATION`)**: `MobileHudFontScale` (`0.70–1.60`) em `MobilePreferencesStore.{h,cpp}`, linha `FONTE` em `MobileHudLayout.{h,cpp}` (`panel_h=176`), `MobileControlsBridge.cpp` e fonte escalada em cache em `MobileHudOverlay.cpp`. Offline `45/45` + `10857/10857 PASS`.
- `TASK-211` — **Auto Attack Automático no Android (`v0.1.0-alpha.39`, `COMPILED_PENDING_LIVE_VALIDATION`)**: `AutoAttackContext`/`EvaluateAutoAttack` em `MobileCombatCluster.{h,cpp}` (adquire alvo em 8 tiles, mantém até 9, cede ao joystick/toque, para em safezone/morto/stun), integrado em `ZzzInterface.cpp` + pílula `AUTO ON` (`MobileHudOverlay.cpp`). Offline `64/64 PASS`.
- `TASK-212` — **`ALT` no Android (`v0.1.0-alpha.39`, `COMPILED_PENDING_LIVE_VALIDATION`)**: `GetAndroidAsyncKeyState(VK_MENU)` reflete `IsMobileAltModifierActive()` (`AndroidWin32Compat.cpp`) e `NewUINameWindow.cpp` exibe nomes de itens no chão + monstros quando `ALT` está ativo.
- `TASK-213` — **Nome, Nível e Barra de HP Real de Monstros (OpenMU + PC + Android, `v0.1.0-alpha.39`, `COMPILED_PENDING_LIVE_VALIDATION`)**: pacote `0xC1 18 0xF3 0xE2` (`MonsterHealthPacketExtensions.cs` em `NewNpcsInScopePlugIn.cs` e `ShowHitPlugIn.cs`), store `Platform/MonsterHealthBarStore.{h,cpp}` (`WSclient.cpp` limpa no join map / remove no die), HUD topo + barra flutuante em `NewUINameWindow.cpp`, documentado em `docs/PROTOCOL_GATE_OPENMU.md`. Offline `23/23 PASS`; OpenMU `0 Warning(s), 0 Error(s)` e `5/5 PASS`.
- `TASK-214` — **Abertura do Baú (Vault Keeper `240`) ao Toque no Android (`v0.1.0-alpha.39`, `COMPILED_PENDING_LIVE_VALIDATION`)**: `PickNearestNpcForMobileTap` (`ZzzInterface.cpp`) com Z offsets `{15, 40, 75, 110}`, sem bloqueio de `HeroTile` para NPC `240`/curta distância e raio `44pt`.
- `TASK-215` — **Inventário e Baú Touch / Transferência e Equipagem (`v0.1.0-alpha.39`, `COMPILED_PENDING_LIVE_VALIDATION`)**: `MobileInventoryTouchPolicy.h` (`slop=8px` + fast-tap 1-frame), `m_dwAndroidSelectedKey` em `NewUIInventoryCtrl.{h,cpp}`, refresh do grid + drop release/press + duplo-toque + botões **`PEGAR`/`EQUIPAR`/`MOVER`** (`NewUIStorageInventory.{h,cpp}`) e **`GUARDAR`/`EQUIPAR`/`USAR`/`MOVER`** (`NewUIMyInventory.cpp`). Offline `17/17 PASS`. sincroniza posições com `GetCenterX(640)` e dispara toggle imediato no toque (`51pt` altura) pulando checagem de release para evitar duplo-toggle.
- Ver itens marcados `IMPLEMENTED_PENDING_VALIDATION` acima (`TASK-016`, `TASK-018`–`TASK-020`, `TASK-022`, `TASK-028`–`TASK-030`, `TASK-107`).

## Concluídas
- [x] `TASK-101` — Correção do `/move` intermitente + reativação da tecla `M` + alinhamento de `movereq*.bmd` (`Eng`/`Por`/`Spn`) e casamento por token exato (`MapNameTokenMatch.h`, `v0.1.0-alpha.28`, `9071c50a`), validada ao vivo em `2026-12-21`.
- [x] `TASK-158` — Persistência da opção "Ataque Automático" (`SaveOptions()` no toggle + default `AUTOATTACK_ON` no servidor, `v0.1.0-alpha.27`, `6807b742`), validada ao vivo em `2026-12-21`.
- [x] `TASK-103` — Fase 1 de mapas: `7` mapas nativos do staging (`Uruk_Coast`, `Acheron_Sanctuary`, `Event_Square`, `Acheron`, `Debenter`, `Ferea`, `Custom_Arena`) + `4` warps Season 6 (`LorenDeep`, `Crywolf`, `Loren_Market`, `Barracks`) (`v0.1.0-alpha.26`, `3f4c7079`), validada ao vivo em `2026-12-21`.
- [x] `TASK-034` — Mapa piloto pós-Season 6 **Swamp of Darkness (`Map 83` / `World84`)** e sincronização completa de portais (`v0.1.0-alpha.24`/`alpha.25`), validada ao vivo em `2026-12-18`.
- [x] `TASK-100` — Restauração das cores de títulos e atributos nos tooltips de itens (`RenderTipTextList` / `RenderTextList`, `v0.1.0-alpha.23`), validada ao vivo em `2026-12-17`.
- [x] `TASK-083` — Enquadramento de classes novas no `CharMakeWin` (`Crusader`, `Mage_Lemuria` e `#8`–`#16`), pacotes `LevelUp`/`AddPoint` (HUD `C`) e colisão da arena em Lorencia (`World1`) (`v0.1.0-alpha.22`), validada ao vivo em `2026-12-17`.
- [x] `TASK-026` — Rebranding visual All Seasons (launcher + cliente título/loading/backdrop), validada ao vivo em `2026-12-17` (melhorias visuais futuras como logo prata do login ficam para etapa posterior).
- [x] `TASK-008` — Launcher PC (`mu-launcher.exe` + `MuGlokLauncher.cmd`) integrado ao cliente PC com patcher `http://127.0.0.1:8088` e abertura do `Main.exe`, validado ao vivo em `2026-12-17`.
- [x] `TASK-017` — Configuração de resolução/modo janela do `Main.exe` via launcher (`client_runtime.ini`), validada ao vivo em `2026-12-17`.
- [x] `TASK-082` — Correção cirúrgica do loop infinito das 9 skills de Rage Fighter (`260`–`268`) + suporte cliente a `Phoenix Shot` (`270`) (`v0.1.0-alpha.21`), validada ao vivo em `2026-12-17`.
- [x] `TASK-044` / `TASK-045` / `TASK-046` / `TASK-047` — Decodificador Season 6 Ep3 88B para `Skill_eng.bmd`, teto de velocidade de animação (`kMaxAnimSpeed = 300`), bypass de `Charisma` em `CheckSkillDelay` fora do Dark Lord e entrega `v0.1.0-alpha.20`, validados ao vivo em `2026-12-17`.
- [x] `TASK-043` — Correção completa de animações, disparos, projéteis, VFX e requisitos de skills para as classes `#8`–`#16` (`v0.1.0-alpha.19`), validada ao vivo em `2026-12-17`.
- [x] `TASK-042` — Skills completas para todas as 9 classes estendidas (`#8`–`#16`) em `SkillsInitializer.cs`, `Orbs.cs`, `Scrolls.cs`, `Weapons.cs`, `RealMuClassReq.tsv` (`269` entradas) e `DispatchExtendedClassSkill()` (`v0.1.0-alpha.18`), equipagem/aprendizado validada ao vivo em `2026-12-15` ("esta tudo correto estão todas sendo equipadas").
- [x] `TASK-040` — NPC "Skill Master" (Thompson `231`) em Lorencia `(124,136)` com loja `8×15` corrigida + fix `MODEL_ETC+30..36` para pergaminhos RF visíveis (`v0.1.0-alpha.17`), validada ao vivo em `2026-12-15`.
- [x] `TASK-041` — Ativação completa das 16 classes (`#10`–`#16` `Slayer`..`Crusader`) + contas vitrine `herois`/`herois2` (`v0.1.0-alpha.16`), validada ao vivo em `2026-12-15` (restando ajustes de skills em `TASK-042`).
- [x] `TASK-039` — Infraestrutura 16 classes (`0..15`, `Number 0..63`) + Piloto Classe #9 **Rune Wizard / Grand Rune Master** (`v0.1.0-alpha.15`), validada ao vivo em `2026-12-15` (ajustes de skills movidos para `TASK-042`).
- [x] `TASK-037` — Classe piloto #8 **Grow Lancer / Mirage Lancer** (`Class08`, `Number 28/29`, `MAX_CLASS=8` / `MAX_BMD_CLASS=7`, `RealMuClassReq.tsv`, 13 itens exclusivos + `lancer` em `eusou`, `v0.1.0-alpha.14`), validada ao vivo em `2026-12-14`.
- [x] `TASK-036` — Correção do hijack `TradeX` ("Extended exchange system") no protocolo OpenMU + layout/texturas do `CNewUITrade` (`v0.1.0-alpha.13`), validado ao vivo em `2026-12-14`.
- [x] `TASK-033` — Pipeline automatizado RealMu → cliente + OpenMU (`Platform/RealMuModelRegistry` + `tools/import_realmu_items.py`) + piloto de 9 itens (Bloodangel Knight `#98` + 4 espadas) em `test0Full` (`v0.1.0-alpha.12`), validado ao vivo em `2026-12-14`.
- [x] `TASK-032` — Suporte nativo BMD v15 (LEA-256 ECB) + fix de modelos de inventário RF (`v0.1.0-alpha.11`), validado ao vivo na conta `eusou` (`mama`) em `2026-12-14`.
- [x] `TASK-001` — Auditoria inicial, persistência de `AGENTS.md` + 4 skills MU e documentação baseline (`docs/BASELINE.md`, `BUILD_ENVIRONMENT.md`, `ARCHITECTURE.md`, `DOMAIN_MAP.md`, `PROTOCOL_GATE_OPENMU.md`, `ROADMAP.md`) — concluída em `2026-12-07`.
- [x] `TASK-002` — Fase 4 (`launcher-pc`): domínios `patcher/` (`13/13` testes) e `server-directory/` (`6/6` testes), `preload.ts` com `contextIsolation: true`, UI `ServerNewsPanel`/`RepairButton`, `lint`/`package`/`make` `exit 0` em `C:\dev\mu-launcher` (`cd7893f`) — concluída em `2026-12-07` (validação GUI registrada separadamente em `TASK-008`).
- [x] `TASK-003` — Monorepo `muGlok.git` (`af35d9f`, `9e588ae`), sanitização de `client_runtime.ini`, remoção de caches upstream (~606 MB), suíte C++ `client-network` (`5/5` WSL) e criação do workflow `.github/workflows/android-apk-release.yml` — concluída em `2026-12-07`.
- [x] `TASK-004` — Build local Windows `arm64-v8a` (`MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk`, `4.605.091` bytes, `apksigner` OK, SHA-256 `1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`) + GitHub Release `v0.1.0-alpha.1` — concluída em `2026-12-07`.
- [x] `TASK-005` — Fase 3 (Marco 1): `.NET 10.0.404 SDK` + `MUnique/OpenMU` local, implementação real `CSimpleModulus` (`source/Platform/SimpleModulusPortable.cpp`), `8/8` testes C++ e E2E TCP real aprovado (`ConnectServer` `44405`→`45901`, `Login 0xC3` `Okay`, `CharacterList` `144B`) — concluída em `2026-12-07`.
- [x] `TASK-009` — Fase 3 (Marco 2): módulo compartilhado `ProtocolProfile` (`roxgaming52`/`openmu_s6`) integrado em PC (`Main.vcxproj`, `StreamPacketEngine.h`, `PacketManager.cpp`) e Android (`CMakeLists.txt`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.*`), `10/10` testes offline C++, `tools/run-openmu.sh` e E2E bidirecional aprovado até `EnterGame` (`0xC3 0xF3 0x03`, `MapId=0 X=140 Y=118`) — concluída em `2026-12-07`.
- [x] `TASK-006` — Fase 0/Build PC: VS 2022 Build Tools instalado em `I:\MuGlok-Dev\VS2022BuildTools`, correções Win32 em `Main.vcxproj`/`source/`, build `Main.exe` (`MSBUILD_EXIT=0`, `7.252.480` bytes), `tools/gen_client_configs.cpp` e staging isolado `I:\MuGlok-Dev\run-pc-test\` com `I:\MuExemploComData\Data` — concluída em `2026-12-07`.

## Canceladas
Nenhuma.

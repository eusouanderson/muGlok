# Backlog Persistente — MuGlok

> IDs estáveis (`TASK-XXX`). Não apagar tarefas concluídas ou canceladas silenciosamente.

## P0 — Crítico
Nenhuma pendência P0 aberta fora das tarefas P1 listadas abaixo (segredos e caches upstream já sanitizados em `af35d9f`).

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

- [ ] `TASK-007` — Fase 1: Validar APK em dispositivo/emulador Android real com assets `Data/` licenciados
  - **Status:** BLOCKED
  - **Prioridade:** P1
  - **Descrição:** Empacotar APK com assets `Data/` (usando `I:\MuExemploComData\Data` como base licenciada) e testar boot, renderização OpenGL ES, UI inicial, teclado/IME e rede em aparelho/emulador Android real.
  - **Critérios de aceite:** App inicia em `NativeActivity` sem crash, carrega `client_runtime.ini` e exibe UI inicial sem artefatos críticos.
  - **Dependências:** `TASK-004` e dispositivo/emulador em `adb devices`.
  - **Bloqueios:** `0` dispositivos em `adb devices`.
  - **Próxima ação:** APK completo via `TASK-024` (build com `Data/`) e instalação/teste no **MuMu emulator** do host via `adb` (processo `MuMuNxMain` presente no PC; confirmar `adb devices`). Atenção rede: o `client_runtime.ini` dos assets aponta `127.0.0.1:44405` — no emulador isso costuma ser o próprio guest; usar IP/gateway do host conforme o MuMu para alcançar o OpenMU local e ajustar só o runtime do aparelho de teste, sem mudar o asset padrão sem decisão.

- [x] `TASK-017` — Resolução do cliente configurável no launcher (`client_runtime.ini`)
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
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

- [ ] `TASK-025` — Visual bugado no APK Android: taxas `SEASON3B::g_fScreenRate` nunca sincronizadas + taxa não-uniforme
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P0
  - **Descrição:** APK alpha.3 abre no aparelho, mas tudo visualmente bugado. Causas prováveis no código Android: (1) `Season3BNamespaceCompat.cpp` define `SEASON3B::g_fScreenRate_x/y` como floats separados inicializados em `1.0` e **nenhum** ponto de escrita os atualiza — toda a NewUI (namespace SEASON3B) lê taxa 1.0 enquanto o resto usa a taxa real; (2) `AndroidGameInit.cpp` usa taxas por eixo diferentes (`largura/640` × `altura/480`), esticando a imagem, em vez da taxa uniforme `altura/480` do PC (`ApplyResolutionMetrics`/`GWidescreen`). Correção: helper `SyncSeason3BScreenRates()` (decl. em `LegacyClientRuntime.h`, def. no Compat Android) chamado nos 3 pontos de escrita das taxas globais (`LegacyClientRuntime::ApplyLegacyClientRuntimeConfig`, `AndroidGameInit::InitializeOriginalGameClient` — já com taxa uniforme — e `LegacyCharacterUiRuntime` save/apply/restore).
  - **Critérios de aceite:** novo APK completo compila (script seguro), boot no aparelho/emulador sem distorção de UI/escala (validação visual do utilizador ou screenshot via adb quando houver device).
  - **Área/arquivos:** `source/Platform/Season3BNamespaceCompat.cpp`, `LegacyClientRuntime.h/.cpp`, `AndroidGameInit.cpp`, `LegacyCharacterUiRuntime.cpp`.
  - **Implementado (2026-12-14, aguardando validação visual):** helper `platform::SyncSeason3BScreenRates()` chamado nos 3 pontos de escrita das taxas globais + taxa uniforme `altura/480` em `AndroidGameInit` (antes `largura/640` × `altura/480`). APK completo reconstruído (`BUILD SUCCESSFUL in 4m 23s`, script seguro `-NativeJobs 1`): `MuGlok-android-full-arm64-v8a-debug.apk` `1.303.562.879` bytes SHA-256 `eca2eb605df631c2a654dd94afc035c913fe65146a1bacc3913568f561835d7d`, apksigner exit 0. **Falta:** utilizador confirmar o visual no aparelho (se persistir distorção/textura, pedir screenshot p/ diagnosticar a próxima causa — ex. backend GLES). Build publicado sob a nova regra permanente da skill `mu-wsl-windows-build` (toda build verificada → Release) como **prerelease `v0.1.0-alpha.4`** em 2026-12-14, assets conferidos via `gh release view`.

- [ ] `TASK-026` — Rebranding visual All Seasons: imagens `image/` no launcher e no cliente (loading + título)
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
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

- [ ] `TASK-034` — Mapas além do Season 6 (piloto: 1 mapa novo completo)
  - **Status:** TODO
  - **Prioridade:** P2
  - **Descrição:** Escolher 1 mundo do RealMu ausente aqui (ex.: 92/94/95+) e fazê-lo jogável: enum/cena no cliente (`WD_*` + `LoadWorld`), terrain/modelos (via TASK-032 se v15), definição no OpenMU (gates, spawns, NPCs, safezone) e warp de entrada.
  - **Critérios de aceite:** entrar no mapa via `/move`, andar/renderizar sem travar, sair pelo gate — validado em jogo.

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

- [ ] `TASK-038` — Ajustar compatibilidade de sets e equipamentos aceitos pela Grow Lancer / Mirage Lancer
  - **Status:** TODO
  - **Prioridade:** P2
  - **Descrição:** Revisar no OpenMU (`Armors.cs`, `Weapons.cs`, `RealMuImportedArmors.g.cs`) e no cliente (`Data\Local\RealMuClassReq.tsv` / `tools/import_realmu_items.py`) os sets clássicos e equipamentos extras do RealMu que a **Grow Lancer / Mirage Lancer** deve aceitar equipar (ex.: sets femininos/compartilhados, escudos adicionais, lanças restantes).
  - **Critérios de aceite:** Lista definida de sets/armas/escudos equipável normalmente em cliente e servidor sem desincronização de `RequireClass`.

- [ ] `TASK-042` — Revisão e ajuste completo de todas as skills das classes #8–#16 (etapa final)
  - **Status:** TODO
  - **Prioridade:** P2
  - **Descrição:** Após a inclusão e validação visual de todas as 16 classes, revisar de ponta a ponta todas as magias/skills nativas e específicas das classes `#8` (`Grow Lancer`) até `#16` (`Crusader`) no OpenMU (`SkillsInitializer.cs`, `Scrolls.cs`, `SkillList`, Master Skill Tree) e no cliente C++ (animações, efeitos, requerimentos e uso em combate).
  - **Critérios de aceite:** Todas as classes `#8`–`#16` aprendendo, exibindo e executando suas skills próprias sem erros ou regressões.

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

- [ ] `TASK-040` — NPC "Skill Master" em Lorencia (perto do bar) vendendo todas as skills do jogo
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Nova_loja em Lorencia junto ao bar (Lumen/Julia ~139–145,130–145): reaproveitada a definição 231 (Thompson, sem spawn em nenhum mapa S6) como "Skill Master" com `MerchantStore` gerado de **todos os itens que ensinam skill** (`Items.Where(Skill != null)` — orbs, livros/pergaminhos e armas-livro), spawn #28 em (143,142) no `Lorencia.cs` S6. Sem restart da sessão atual do utilizador até o build ficar pronto; restart derruba a sessão demo (contas recriadas pelos initializers, `eusou` mantida).
  - **Critérios de aceite:** servidor recompila (0 erros) e sobe limpo; NPC visível perto do bar em Lorencia; loja lista os itens de skill e comprar/aprender funciona em jogo (validação do utilizador).
  - **Implementado (2026-12-15, aguardando validação no jogo):** def 231 (Thompson, sem spawn em nenhum mapa S6) reaproveitada como "Skill Master" com `CreateAllSkillsStore` em `MerchantStores.cs` (1 item de cada definição com `Skill != null`, slots sequenciais); spawn #28 em Lorencia (143,142) ao lado do bar (Lumen/Julia). Build Release `-p:ci=true` exit 0; servidor reiniciado limpo (PID 12378, bootstrap admin OK, portas ativas); jogo aberto p/ o utilizador logar `eusou` e conferir o NPC/loja.
  - **Posição corrigida (2026-12-15):** utilizador não encontrou o NPC em (143,142) (geometria do bar) e pediu ao lado da Lumen **dentro** do bar — spawn movido p/ (147,147) ao lado do spawn dela (145,145, wandering). Modelo do 231 no cliente é `MODEL_DEVIAS_TRADER` (existe). Servidor recompilado + reiniciado limpo (PID 20833); aguarda confirmação visual/loja do utilizador.
  - **Ajuste loja/posição (2026-12-15):** spawn movido p/ (146,145) colado na Lumen dentro do bar; loja empacotada em grade 8-colunas first-fit (maior→menor) — grade do comerciante é 8×15=120 células, restam de fora só 4 armas-livro grandes (Bill of Balrog, Brova, Dragon Spear, Great Scythe; skills seguem disponíveis via orbs/livros). Servidor recompilado + reiniciado limpo (PID 26103).
  - **Posição final (2026-12-15):** utilizador não encontrou o NPC dentro do bar em (143,142) nem (146,145) — tiles enterrados na geometria do balcão (o cliente spawna o 231, modelo `MODEL_DEVIAS_TRADER` existe, sem erro no log). Spawn movido p/ **(141,151), na praça em frente à porta do bar** — visível ao sair/entrar no bar. Servidor recompilado + reiniciado limpo (PID 32423); aguarda confirmação do utilizador.
  - **Causa raiz encontrada (2026-12-15):** a Lumen é a definição **255** (`LumenTheBarmaid` em Version075), spawn #14 de Lorencia S6 em **(123,135)** — as posições anteriores foram derivadas do spawn do Sebastian (240 @147,145) e do Martin wandering (248 @6,145), não dela. Spawn #28 movido p/ **(124,136)**, 1 tile diagonal ao lado dela dentro do bar, mesma direção (SouthWest).
  - **Fix visual pergaminhos Rage Fighter (`2026-12-15`, `fcddb45c`, `v0.1.0-alpha.17`):** os 7 pergaminhos RF (`15:30`–`15:36`) ficavam invisíveis na loja/inventário/chão porque `ZzzOpenData::OpenItemTextures()` carregava as texturas de `MODEL_ETC+30..36`, mas `ZzzOpenData::OpenItems()` não chamava `AccessModel(..., "Data\\Item\\", "rollofpaper")`. Adicionado loop `_nRollIndex = 0..6` em `ZzzOpenData.cpp`; recompilado via `MSBuild Release|x86` (`/m:1`) com `MSBUILD_EXIT=0` (`Main.exe` `7.524.864` bytes, SHA-256 `7F8F58A9AFA7159556878C61CB6FBFDB944E461F4DF0C1C5A3179E3815BFBB30`) e publicado em `v0.1.0-alpha.17`. Deploy no staging `I:\MuGlok-Dev\run-pc-test\Main.exe` aguardando usuário fechar a instância aberta (`PID 4344`).

## P2 — Média
- [x] `TASK-006` — Fase 0/Build PC: Instalar VS 2022 Build Tools em `I:\MuGlok-Dev\`, compilar cliente C++ Windows (`Main.sln`) e montar staging
  - **Status:** DONE
  - **Prioridade:** P2
  - **Descrição:** Instalado VS 2022 Build Tools (`I:\MuGlok-Dev\VS2022BuildTools`, `MSBuild 17.14.60.43110`, MSVC `14.44.35207` Win32/x86, ATL/MFC, Windows SDK `10.0.26100.0`), corrigidas regressões Win32 (`stdafx.h`, `ZzzCharacter.cpp`, `ZzzInfomation.cpp`, `Main.vcxproj` PCH `NotUsing`, `PacketManager.h`, `Protect.h`, `GameBootstrapTexture.cpp`, `GameConnectServerBootstrap.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.cpp`, `OpenGLESRenderBackend.cpp`), compilado `Main.exe` (`Release|x86` → `Global Release|Win32`, `$env:CL="/MP2"`, `/m:1`), criada ferramenta `tools/gen_client_configs.cpp` e montado staging `I:\MuGlok-Dev\run-pc-test\` sobre `I:\MuExemploComData\Data`.
  - **Critérios de aceite:** Build MSBuild `exit 0` gerando `Main.exe` real (`7.252.480` bytes, SHA-256 `D4DCAF361BE73306AC82A8C58EEB175D4151B15EDD10A98D9A5FFB7B1B0DFA58`) e staging pronto sem modificar `I:\MuExemploComData`.

- [ ] `TASK-008` — Fase 4 (integração completa): Integrar `mu-launcher.exe` ao cliente PC com catálogo HTTP real e patcher SHA-256
  - **Status:** IMPLEMENTED_PENDING_VALIDATION
  - **Prioridade:** P1
  - **Descrição:** Corrigida descoberta portátil de `launcher.config.json` (ao lado de `mu-launcher.exe` com resolução relativa de `clientDirectory`/`clientExecutablePath`), corrigida detecção de processo `Main.exe` em `GameClient.ts` (evitando falso positivo de `mu-launcher.exe` na busca `"MU"`), criado servidor HTTP local de catálogo e patcher SHA-256 (`tools/patch-server.js`, 497 arquivos / 43,6 MB em `http://127.0.0.1:8088`), empacotado `mu-launcher.exe` no Windows (`npm test` 19/19, `npm run lint` 0 erros, `npm run package` exit 0) e integrado em `I:\MuGlok-Dev\run-pc-test\launcher\` + atalho `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd`.
  - **Critérios de aceite:** Usuário abrir `MuGlokLauncher.cmd` (ou `launcher\mu-launcher.exe`), confirmar painel de servidor/notícias, clicar em **Play** (ou **Repair Client**) e entrar no jogo via `Main.exe`.
  - **Dependências:** `TASK-002`, `TASK-010`, `TASK-013`.
  - **Área/arquivos:** `launcher-pc/`, `tools/patch-server.js`, `I:\MuGlok-Dev\run-pc-test\launcher\`.

## Em andamento
- `TASK-008` — Integração portátil do `mu-launcher.exe` junto ao cliente PC com servidor HTTP de atualizações (catálogo + manifesto SHA-256).

## Bloqueadas
- `TASK-007` (aguardando dispositivo/emulador em `adb devices`)

## Implementadas, aguardando validação
- `TASK-040` — NPC "Skill Master" (Thompson `231`) em Lorencia `(124,136)` com loja `8×15` corrigida + fix `MODEL_ETC+30..36` para pergaminhos RF visíveis (`v0.1.0-alpha.17`, `MSBUILD_EXIT=0`; deploy em `run-pc-test\` aguardando fechar `Main.exe` aberto `PID 4344`).
- `TASK-017` — Resolução do cliente pelo launcher via `client_runtime.ini` (testes/builds verdes; falta validação GUI ao vivo em `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd`).
- `TASK-008` — `mu-launcher.exe` empacotado e integrado em `I:\MuGlok-Dev\run-pc-test\launcher\` (atalho `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd`) com servidor HTTP de atualizações ativo em `http://127.0.0.1:8088` (497 arquivos SHA-256 validados via E2E). Aguardando validação GUI ao vivo pelo usuário.

## Concluídas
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

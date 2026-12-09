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

- [ ] `TASK-010` — Fase 3 (Validação GUI PC): Executar `I:\MuGlok-Dev\run-pc-test\Main.exe` conectado ao OpenMU local e validar entrada em jogo, HUD, inventário e NPCs
  - **Status:** IN_PROGRESS
  - **Prioridade:** P1
  - **Descrição:** Subir `./tools/run-openmu.sh` e validar `I:\MuGlok-Dev\run-pc-test\Main.exe` (sobre `I:\Cliente ME - Medium\Data` via 130 junctions + `Data\Configs\*` + `Enc1.dat`/`Dec2.dat` + `client_runtime.ini` `ProtocolProfile=openmu_s6`). Login, seleção de servidor (`World74`), seleção de personagem (`World75`), entrada em Lorencia, textos sem fundo branco (`2a55632`), HUD clássico Season 6 (`a8cc2a2`), itens 3D no inventário (`BeginModelPreviewViewport` em `9ad6bc1`) e nomes de NPCs (`Npcname(eng).txt` em `9ad6bc1`) já implementados e compilados; restam validar ao vivo abertura de Baú/lojas de poção e magias e tecla `ESC` (com diagnóstico `[NPC]`/`[NET]`/`[UI]` em `MuError.log`).
  - **Critérios de aceite:** `Main.exe` autentica `test0`, entra em Lorencia com HUD/inventário/itens 3D/nomes de NPCs corretos, abre Baú e lojas sem erro, abre menu de sistema/opções com `ESC` sem fechar o jogo e mantém OpenMU estável.
  - **Dependências:** `TASK-006` e `TASK-009` concluídas.
  - **Próxima ação:** Validar build `9ad6bc1` (`I:\MuGlok-Dev\run-pc-test\Main.exe`) e inspecionar `MuError.log` caso Baú/lojas ou `ESC` ainda falhem.

- [ ] `TASK-007` — Fase 1: Validar APK em dispositivo/emulador Android real com assets `Data/` licenciados
  - **Status:** BLOCKED
  - **Prioridade:** P1
  - **Descrição:** Empacotar APK com assets `Data/` (usando `I:\MuExemploComData\Data` como base licenciada) e testar boot, renderização OpenGL ES, UI inicial, teclado/IME e rede em aparelho/emulador Android real.
  - **Critérios de aceite:** App inicia em `NativeActivity` sem crash, carrega `client_runtime.ini` e exibe UI inicial sem artefatos críticos.
  - **Dependências:** `TASK-004` e dispositivo/emulador em `adb devices`.
  - **Bloqueios:** `0` dispositivos em `adb devices`.
  - **Próxima ação:** Conectar dispositivo/emulador Android e recompilar APK com `Data/` + checagem das últimas correções `ZzzCharacter`/`ZzzInfomation`.

## P2 — Média
- [x] `TASK-006` — Fase 0/Build PC: Instalar VS 2022 Build Tools em `I:\MuGlok-Dev\`, compilar cliente C++ Windows (`Main.sln`) e montar staging
  - **Status:** DONE
  - **Prioridade:** P2
  - **Descrição:** Instalado VS 2022 Build Tools (`I:\MuGlok-Dev\VS2022BuildTools`, `MSBuild 17.14.60.43110`, MSVC `14.44.35207` Win32/x86, ATL/MFC, Windows SDK `10.0.26100.0`), corrigidas regressões Win32 (`stdafx.h`, `ZzzCharacter.cpp`, `ZzzInfomation.cpp`, `Main.vcxproj` PCH `NotUsing`, `PacketManager.h`, `Protect.h`, `GameBootstrapTexture.cpp`, `GameConnectServerBootstrap.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.cpp`, `OpenGLESRenderBackend.cpp`), compilado `Main.exe` (`Release|x86` → `Global Release|Win32`, `$env:CL="/MP2"`, `/m:1`), criada ferramenta `tools/gen_client_configs.cpp` e montado staging `I:\MuGlok-Dev\run-pc-test\` sobre `I:\MuExemploComData\Data`.
  - **Critérios de aceite:** Build MSBuild `exit 0` gerando `Main.exe` real (`7.252.480` bytes, SHA-256 `D4DCAF361BE73306AC82A8C58EEB175D4151B15EDD10A98D9A5FFB7B1B0DFA58`) e staging pronto sem modificar `I:\MuExemploComData`.

- [ ] `TASK-008` — Fase 4 (fechamento): Teste visual manual de `mu-launcher.exe` no Windows e catálogo HTTP real
  - **Status:** TODO
  - **Prioridade:** P2
  - **Descrição:** Executar `I:\MuGlok-Dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` em sessão gráfica Windows, verificar `ServerNewsPanel`, `RepairButton`, opções e integrar com manifesto HTTPS da Fase 6.
  - **Critérios de aceite:** GUI abre sem erros de `preload.js`/IPC, patcher e diretório funcionam contra servidor HTTP local de teste.
  - **Dependências:** `TASK-002` concluída.
  - **Área/arquivos:** `launcher-pc/`.
  - **Próxima ação:** Agendar após `TASK-004`/`TASK-005`.

## Em andamento
- `TASK-010` — Validação ao vivo da build `9ad6bc1` (`I:\MuGlok-Dev\run-pc-test\Main.exe`, SHA-256 `A37EC3A9CD8E2A13366901BFC208A1D4D2EB071C00ADA4DED4103450E15891BC`) contra OpenMU local (`44405`/`45901`/`5080`): confirmar itens 3D no inventário, nomes de NPCs, abertura de Baú/lojas e comportamento do `ESC`.

## Bloqueadas
- `TASK-007` (aguardando dispositivo/emulador em `adb devices`)

## Implementadas, aguardando validação
- `Main.exe` (`9ad6bc1` compilado e atualizado em `I:\MuGlok-Dev\run-pc-test\Main.exe` — aguardando validação visual/interação ao vivo em `TASK-010`).
- `mu-launcher.exe` (`TASK-002` compilado e empacotado — aguardando validação GUI em `TASK-008`).

## Concluídas
- [x] `TASK-001` — Auditoria inicial, persistência de `AGENTS.md` + 4 skills MU e documentação baseline (`docs/BASELINE.md`, `BUILD_ENVIRONMENT.md`, `ARCHITECTURE.md`, `DOMAIN_MAP.md`, `PROTOCOL_GATE_OPENMU.md`, `ROADMAP.md`) — concluída em `2026-12-07`.
- [x] `TASK-002` — Fase 4 (`launcher-pc`): domínios `patcher/` (`13/13` testes) e `server-directory/` (`6/6` testes), `preload.ts` com `contextIsolation: true`, UI `ServerNewsPanel`/`RepairButton`, `lint`/`package`/`make` `exit 0` em `C:\dev\mu-launcher` (`cd7893f`) — concluída em `2026-12-07` (validação GUI registrada separadamente em `TASK-008`).
- [x] `TASK-003` — Monorepo `muGlok.git` (`af35d9f`, `9e588ae`), sanitização de `client_runtime.ini`, remoção de caches upstream (~606 MB), suíte C++ `client-network` (`5/5` WSL) e criação do workflow `.github/workflows/android-apk-release.yml` — concluída em `2026-12-07`.
- [x] `TASK-004` — Build local Windows `arm64-v8a` (`MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk`, `4.605.091` bytes, `apksigner` OK, SHA-256 `1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`) + GitHub Release `v0.1.0-alpha.1` — concluída em `2026-12-07`.
- [x] `TASK-005` — Fase 3 (Marco 1): `.NET 10.0.404 SDK` + `MUnique/OpenMU` local, implementação real `CSimpleModulus` (`source/Platform/SimpleModulusPortable.cpp`), `8/8` testes C++ e E2E TCP real aprovado (`ConnectServer` `44405`→`45901`, `Login 0xC3` `Okay`, `CharacterList` `144B`) — concluída em `2026-12-07`.
- [x] `TASK-009` — Fase 3 (Marco 2): módulo compartilhado `ProtocolProfile` (`roxgaming52`/`openmu_s6`) integrado em PC (`Main.vcxproj`, `StreamPacketEngine.h`, `PacketManager.cpp`) e Android (`CMakeLists.txt`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.*`), `10/10` testes offline C++, `tools/run-openmu.sh` e E2E bidirecional aprovado até `EnterGame` (`0xC3 0xF3 0x03`, `MapId=0 X=140 Y=118`) — concluída em `2026-12-07`.
- [x] `TASK-006` — Fase 0/Build PC: VS 2022 Build Tools instalado em `I:\MuGlok-Dev\VS2022BuildTools`, correções Win32 em `Main.vcxproj`/`source/`, build `Main.exe` (`MSBUILD_EXIT=0`, `7.252.480` bytes), `tools/gen_client_configs.cpp` e staging isolado `I:\MuGlok-Dev\run-pc-test\` com `I:\MuExemploComData\Data` — concluída em `2026-12-07`.

## Canceladas
Nenhuma.

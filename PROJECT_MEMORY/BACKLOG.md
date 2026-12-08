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

- [ ] `TASK-007` — Fase 1: Validar APK em dispositivo/emulador Android real com assets `Data/` licenciados
  - **Status:** BLOCKED
  - **Prioridade:** P1
  - **Descrição:** Empacotar APK com assets `Data/` licenciados e testar boot, renderização OpenGL ES, UI inicial, teclado/IME e rede em aparelho/emulador Android real.
  - **Critérios de aceite:** App inicia em `NativeActivity` sem crash, carrega `client_runtime.ini` e exibe UI inicial sem artefatos críticos.
  - **Dependências:** `TASK-004`, fornecimento de `Data/` licenciado e dispositivo/emulador em `adb devices`.
  - **Bloqueios:** Sem pasta `Data/` local e `0` dispositivos em `adb devices`.
  - **Próxima ação:** Aguardar assets `Data/` licenciados e aparelho/emulador.

## P2 — Média
- [ ] `TASK-006` — Fase 0/Build PC: Compilar cliente C++ Windows (`Main.sln`)
  - **Status:** BLOCKED
  - **Prioridade:** P2
  - **Descrição:** Compilar o cliente PC Windows (`PlatformToolset v143`, `Win32`).
  - **Critérios de aceite:** Build MSBuild `exit 0` gerando executável funcional sem quebrar `Main.sln`.
  - **Dependências:** Visual Studio 2022 (`v143` x86), bibliotecas externas configuradas e `Data/` licenciado.
  - **Bloqueios:** Visual Studio / MSBuild ausente no host Windows.
  - **Próxima ação:** Aguardar instalação do Visual Studio 2022 C++ (`v143`).

- [ ] `TASK-008` — Fase 4 (fechamento): Teste visual manual de `mu-launcher.exe` no Windows e catálogo HTTP real
  - **Status:** TODO
  - **Prioridade:** P2
  - **Descrição:** Executar `I:\MuGlok-Dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` em sessão gráfica Windows, verificar `ServerNewsPanel`, `RepairButton`, opções e integrar com manifesto HTTPS da Fase 6.
  - **Critérios de aceite:** GUI abre sem erros de `preload.js`/IPC, patcher e diretório funcionam contra servidor HTTP local de teste.
  - **Dependências:** `TASK-002` concluída.
  - **Área/arquivos:** `launcher-pc/`.
  - **Próxima ação:** Agendar após `TASK-004`/`TASK-005`.

## Em andamento
Nenhuma (aguardando decisão sobre instalação do VS 2022 Build Tools `v143` para `TASK-006` ou próxima frente).

## Bloqueadas
- `TASK-006`, `TASK-007`

## Implementadas, aguardando validação
- Nenhuma neste catálogo além da pendência de GUI registrada em `TASK-008` (`TASK-002` já teve `19/19` testes + `lint` + `package` + `make` validados).

## Concluídas
- [x] `TASK-001` — Auditoria inicial, persistência de `AGENTS.md` + 4 skills MU e documentação baseline (`docs/BASELINE.md`, `BUILD_ENVIRONMENT.md`, `ARCHITECTURE.md`, `DOMAIN_MAP.md`, `PROTOCOL_GATE_OPENMU.md`, `ROADMAP.md`) — concluída em `2026-12-07`.
- [x] `TASK-002` — Fase 4 (`launcher-pc`): domínios `patcher/` (`13/13` testes) e `server-directory/` (`6/6` testes), `preload.ts` com `contextIsolation: true`, UI `ServerNewsPanel`/`RepairButton`, `lint`/`package`/`make` `exit 0` em `C:\dev\mu-launcher` (`cd7893f`) — concluída em `2026-12-07` (validação GUI registrada separadamente em `TASK-008`).
- [x] `TASK-003` — Monorepo `muGlok.git` (`af35d9f`, `9e588ae`), sanitização de `client_runtime.ini`, remoção de caches upstream (~606 MB), suíte C++ `client-network` (`5/5` WSL) e criação do workflow `.github/workflows/android-apk-release.yml` — concluída em `2026-12-07`.
- [x] `TASK-004` — Build local Windows `arm64-v8a` (`MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk`, `4.605.091` bytes, `apksigner` OK, SHA-256 `1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`) + GitHub Release `v0.1.0-alpha.1` — concluída em `2026-12-07`.
- [x] `TASK-005` — Fase 3 (Marco 1): `.NET 10.0.404 SDK` + `MUnique/OpenMU` local, implementação real `CSimpleModulus` (`source/Platform/SimpleModulusPortable.cpp`), `8/8` testes C++ e E2E TCP real aprovado (`ConnectServer` `44405`→`45901`, `Login 0xC3` `Okay`, `CharacterList` `144B`) — concluída em `2026-12-07`.
- [x] `TASK-009` — Fase 3 (Marco 2): módulo compartilhado `ProtocolProfile` (`roxgaming52`/`openmu_s6`) integrado em PC (`Main.vcxproj`, `StreamPacketEngine.h`, `PacketManager.cpp`) e Android (`CMakeLists.txt`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.*`), `10/10` testes offline C++, `tools/run-openmu.sh` e E2E bidirecional aprovado até `EnterGame` (`0xC3 0xF3 0x03`, `MapId=0 X=140 Y=118`) — concluída em `2026-12-07`.

## Canceladas
Nenhuma.

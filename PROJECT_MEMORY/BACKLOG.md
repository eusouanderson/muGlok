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

- [ ] `TASK-005` — Fase 3: Decisão de servidor (OpenMU), instalação de `.NET SDK` e integração de protocolo
  - **Status:** TODO
  - **Prioridade:** P1
  - **Descrição:** Confirmar adoção do OpenMU (`docs/PROTOCOL_GATE_OPENMU.md`), preparar ambiente `.NET SDK`, substituir o stub `CSimpleModulus` no Android delegando para `CPacketManager` e validar conexão/login local E2E PC + Android.
  - **Critérios de aceite:** `.NET SDK` funcional; OpenMU local subindo em porta configurável; login `0xF1 0x01` + `0xF4` validado com criptografia real sem stubs `memcpy`.
  - **Dependências:** Autorização do usuário para `.NET SDK` e OpenMU.
  - **Área/arquivos:** `docs/PROTOCOL_GATE_OPENMU.md`, `client-crossplatform/source/Platform/LegacyClientRuntime.cpp`, servidor OpenMU.
  - **Validação:** Testes unitários C++ + teste de conexão local contra ConnectServer/GameServer OpenMU.
  - **Próxima ação:** Confirmar início após concluir `TASK-004`.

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
  - **Descrição:** Executar `C:\dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` em sessão gráfica Windows, verificar `ServerNewsPanel`, `RepairButton`, opções e integrar com manifesto HTTPS da Fase 6.
  - **Critérios de aceite:** GUI abre sem erros de `preload.js`/IPC, patcher e diretório funcionam contra servidor HTTP local de teste.
  - **Dependências:** `TASK-002` concluída.
  - **Área/arquivos:** `launcher-pc/`.
  - **Próxima ação:** Agendar após `TASK-004`/`TASK-005`.

## Em andamento
Nenhuma (aguardando autorização para iniciar `TASK-005`).

## Bloqueadas
- `TASK-006`, `TASK-007`

## Implementadas, aguardando validação
- Nenhuma neste catálogo além da pendência de GUI registrada em `TASK-008` (`TASK-002` já teve `19/19` testes + `lint` + `package` + `make` validados).

## Concluídas
- [x] `TASK-001` — Auditoria inicial, persistência de `AGENTS.md` + 4 skills MU e documentação baseline (`docs/BASELINE.md`, `BUILD_ENVIRONMENT.md`, `ARCHITECTURE.md`, `DOMAIN_MAP.md`, `PROTOCOL_GATE_OPENMU.md`, `ROADMAP.md`) — concluída em `2026-12-07`.
- [x] `TASK-002` — Fase 4 (`launcher-pc`): domínios `patcher/` (`13/13` testes) e `server-directory/` (`6/6` testes), `preload.ts` com `contextIsolation: true`, UI `ServerNewsPanel`/`RepairButton`, `lint`/`package`/`make` `exit 0` em `C:\dev\mu-launcher` (`cd7893f`) — concluída em `2026-12-07` (validação GUI registrada separadamente em `TASK-008`).
- [x] `TASK-003` — Monorepo `muGlok.git` (`af35d9f`, `9e588ae`), sanitização de `client_runtime.ini`, remoção de caches upstream (~606 MB), suíte C++ `client-network` (`5/5` WSL) e criação do workflow `.github/workflows/android-apk-release.yml` — concluída em `2026-12-07`.
- [x] `TASK-004` — Build local Windows `arm64-v8a` (`MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk`, `4.605.091` bytes, `apksigner` OK, SHA-256 `1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`) + GitHub Release `v0.1.0-alpha.1` — concluída em `2026-12-07`.

## Canceladas
Nenhuma.

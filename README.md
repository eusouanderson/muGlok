# MuGlok

Projeto multiplataforma independente de MU Online (PC + Android + Launcher + Servidor compartilhado), estruturado em ambiente híbrido WSL + Windows.

> **Aviso de Independência:** o MuGlok é um projeto independente e não possui afiliação oficial, patrocínio ou endosso de Webzen / MU Online ou do projeto OpenMU.

## Estrutura do Repositório

- [`client-crossplatform/`](./client-crossplatform/) — Cliente C++ cross-platform (PC Windows / Android OpenGL ES + NDK), implementação portável `CSimpleModulus` e suítes em `test/client-network/`.
- [`launcher-pc/`](./launcher-pc/) — Launcher Electron/TypeScript com domínios `patcher/`, `server-directory/` e `client-settings/` (resolução/modo gravados em `client_runtime.ini`, ver [`docs/CLIENT_RESOLUTION.md`](./docs/CLIENT_RESOLUTION.md)), `preload.ts` com `contextIsolation: true` e suíte automatizada (`npm test`).
- [`docs/`](./docs/) — Baseline técnico, mapa de domínios, arquitetura, ambiente de build, gate de protocolo OpenMU e roadmap por fases.
- [`MAGIAS_E_MAPAS.md`](./MAGIAS_E_MAPAS.md) — Relação completa de magias/master skills e mapas (servidor Season 6 × cliente).
- [`INCLUSAO_PERSONAGENS.md`](./INCLUSAO_PERSONAGENS.md) — Como as classes base foram habilitadas na criação de personagem e receita para adicionar novas classes.
- [`AUDITORIA_REALMU.md`](./AUDITORIA_REALMU.md) — Auditoria completa do cliente exemplo `I:\RealMu` vs MuGlok (inventário, compatibilidade BMD v15/OZJ/item.bmd, plano em fases TASK-031..035).
- [`PROJECT_MEMORY/`](./PROJECT_MEMORY/) — Memória operacional persistente (`PROJECT.md`, `STATUS.md`, `BACKLOG.md`, `DECISIONS.md`, `CHANGELOG.md`, `SESSION_HANDOFF.md`).
- [`.github/workflows/android-apk-release.yml`](./.github/workflows/android-apk-release.yml) — Pipeline CI/CD para testar o domínio `client-network`, compilar o APK Android (via Gradle + NDK + CMake `3.22.1`) e anexar o APK + `.sha256` em Releases do GitHub.
- [`tools/run-openmu.sh`](./tools/run-openmu.sh) — Script para iniciar o servidor OpenMU local no WSL (`127.0.0.1:44405` / `45901`, Admin Panel `http://127.0.0.1:5080`).
- [`AGENTS.md`](./AGENTS.md) — Guardrails obrigatórios de engenharia, isolamento WSL/Windows (`I:\MuGlok-Dev\`), arquitetura e segurança.

## Build Android APK e Releases

O workflow [`.github/workflows/android-apk-release.yml`](./.github/workflows/android-apk-release.yml) executa em `ubuntu-latest` (ou localmente no Windows em `I:\MuGlok-Dev\mu-glok` quando o GitHub Actions não estiver disponível na conta):

1. Compila e executa os testes C++ do domínio `client-network` (`g++ -std=c++17`).
2. Configura JDK 21, Android SDK (`android-34`), `cmake;3.22.1` e `ndk;27.0.12077973`.
3. Executa `assembleDebug -PmuAutoSyncClientData=false` (compilação sem assets proprietários `Data/`).
4. Valida a presença de `AndroidManifest.xml`, `.so` nativo e gera o checksum `.sha256`.

> **Nota sobre `Data/`:** assets proprietários de cliente (`Data/`, `config.ini`) **não** são versionados no repositório e **não** são embutidos no APK gerado pelo CI ou no alpha local. Consulte [`docs/BUILD_ENVIRONMENT.md`](./docs/BUILD_ENVIRONMENT.md).

## Testes Locais Rápidos

- **Domínio `client-network` (WSL / Linux — 10 casos):**
  ```bash
  cd client-crossplatform
  mkdir -p test/client-network/build
  g++ -std=c++17 -Wall -Wextra -Isource \
    test/client-network/PacketAndProtectTests.cpp \
    source/PacketManager.cpp \
    source/Platform/ProtocolProfile.cpp \
    source/Platform/SimpleModulusPortable.cpp \
    source/Protect.cpp \
    source/CCRC32.cpp \
    -o test/client-network/build/network_tests \
    && ./test/client-network/build/network_tests
  ```
- **Launcher Electron (Windows PowerShell em `I:\MuGlok-Dev\mu-launcher` — 31 casos):**
  ```powershell
  $env:npm_config_cache = "I:\MuGlok-Dev\caches\npm"
  npm test
  npm run lint
  ```

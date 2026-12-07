# MuGlok

Projeto multiplataforma independente de MU Online (PC + Android + Launcher + Servidor compartilhado), estruturado em ambiente híbrido WSL + Windows.

> **Aviso de Independência:** o MuGlok é um projeto independente e não possui afiliação oficial, patrocínio ou endosso de Webzen / MU Online ou do projeto OpenMU.

## Estrutura do Repositório

- [client-crossplatform/](file:///home/bob/MuGlok/client-crossplatform) — Cliente C++ cross-platform (PC Windows / Android OpenGL ES + NDK) e suítes de teste em `test/client-network/`.
- [launcher-pc/](file:///home/bob/MuGlok/launcher-pc) — Launcher Electron/TypeScript com domínios `patcher/` e `server-directory/`, `preload.ts` com `contextIsolation: true` e suíte automatizada (`npm test`).
- [docs/](file:///home/bob/MuGlok/docs) — Baseline técnico, mapa de domínios, arquitetura, gate de protocolo OpenMU e roadmap por fases.
- [.github/workflows/android-apk-release.yml](file:///home/bob/MuGlok/.github/workflows/android-apk-release.yml) — Pipeline CI/CD para testar o domínio `client-network`, compilar o APK Android (via Gradle + NDK + CMake `3.22.1`) e anexar o APK + `.sha256` em Releases do GitHub.
- [AGENTS.md](file:///home/bob/MuGlok/AGENTS.md) — Guardrails obrigatórios de engenharia, isolamento WSL/Windows, arquitetura e segurança.

## Build Android APK e Releases

O workflow [.github/workflows/android-apk-release.yml](file:///home/bob/MuGlok/.github/workflows/android-apk-release.yml) executa em `ubuntu-latest`:

1. Compila e executa os testes C++ do domínio `client-network` (`g++ -std=c++17`).
2. Configura JDK 21, Android SDK (`android-34`), `cmake;3.22.1` e `ndk;27.0.12077973`.
3. Executa `./gradlew --no-daemon assembleDebug -PmuAutoSyncClientData=false` (compilação sem assets proprietários `Data/`).
4. Valida a presença de `AndroidManifest.xml`, `lib/arm64-v8a/libmu_android_bootstrap.so` e `lib/armeabi-v7a/libmu_android_bootstrap.so` dentro do APK e gera o checksum `.sha256`.
5. Publica o artefato `muglok-android-apk` no workflow e, quando acionado por **GitHub Release publicada** ou **tag `v*`**, anexa o APK e o `.sha256` automaticamente na Release.

> **Nota sobre `Data/`:** assets proprietários de cliente (`Data/`, `config.ini`) **não** são versionados no repositório e **não** são embutidos no APK gerado pelo CI. Para gerar um APK completo com dados do cliente localmente no Windows/Android Studio, consulte [docs/BUILD_ENVIRONMENT.md](file:///home/bob/MuGlok/docs/BUILD_ENVIRONMENT.md).

## Testes Locais Rápidos

- **Domínio `client-network` (WSL / Linux):**
  ```bash
  cd client-crossplatform
  mkdir -p test/client-network/build
  g++ -std=c++17 -Wall -Wextra -Isource \
    test/client-network/PacketAndProtectTests.cpp \
    source/PacketManager.cpp \
    source/Protect.cpp \
    source/CCRC32.cpp \
    -o test/client-network/build/network_tests \
    && ./test/client-network/build/network_tests
  ```
- **Launcher Electron (Windows PowerShell em `C:\dev\mu-launcher`):**
  ```powershell
  npm test
  npm run lint
  ```

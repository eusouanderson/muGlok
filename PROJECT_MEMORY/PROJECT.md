# Project Overview — MuGlok

> Fatos confirmados do repositório e ambiente em `2026-12-07`.

## Objetivo
- Desenvolver um projeto multiplataforma **independente** de MU Online com:
  - Cliente PC Windows (C++) e Cliente Android (C++17 + OpenGL ES 2.0 + NativeActivity)
  - Launcher PC (Electron + TypeScript + React + MobX)
  - Servidor compartilhado (avaliação na Fase 3: OpenMU / backend compartilhado para PC e Android)
- **Independência:** sem afiliação oficial, patrocínio ou endosso de Webzen / MU Online ou OpenMU.

## Escopo / Requisitos Centrais
- Contas e personagens compartilhados entre PC e Android no mesmo servidor.
- Paridade de protocolo e criptografia (`SimpleModulus`, `BuxConvert`, `0xF4`, `0xF1 0x01`, `Configs.xtm`).
- Organização por domínios funcionais com testes co-localizados e arquitetura limpa/POO/SOLID pragmático.
- Isolamento estrito entre WSL (`/home/bob/MuGlok`, Git/edição/testes Linux) e checkouts/SDK/caches Windows no disco dedicado **`I:\MuGlok-Dev\`** (`/mnt/i/MuGlok-Dev`: `mu-launcher`, `mu-glok`, `Android\Sdk`, `caches\gradle`, `caches\npm`).
- Nunca versionar `.apk`, `.exe`, keystores, segredos, credenciais ou assets proprietários `Data/`.

## Stack e Versões Verificadas
- **WSL2 (Debian 13 trixie):** `git 2.47.3`, `g++ 14.2.0`, `GNU Make 4.4.1`, `Python 3.13.5`, `node v26.13.0`, `gh` CLI autenticado (`eusouanderson`), **`.NET 10.0.404 SDK`** user-local em `/home/bob/.dotnet` + `server-openmu/` (`MUnique/OpenMU` @ `e9662579f`, gitignored).
- **Windows 10 (`NT 10.0.19045.0`):**
  - `node v20.11.1` / `npm 10.2.4` / `git 2.52.0.windows.1`
  - Android Studio JBR `OpenJDK 21.0.10` (`C:\Program Files\Android\Android Studio\jbr`)
  - Android SDK (`I:\MuGlok-Dev\Android\Sdk`, com junction NTFS em `C:\Users\Administrador\AppData\Local\Android\Sdk`): `platforms/android-34`, `android-36.1`, `build-tools/34.0.0`, `35.0.0`, `36.0.0`, `cmdline-tools/latest`, `cmake/3.22.1`, `ndk/27.0.12077973`
  - Caches Windows: `I:\MuGlok-Dev\caches\gradle` (junction em `C:\Users\Administrador\.gradle`) e `I:\MuGlok-Dev\caches\npm`
  - `client-crossplatform/android/`: AGP `8.13.2`, Gradle `9.0-milestone-1`, `compileSdk 34`, `minSdk 24`, `targetSdk 34`, ABIs `arm64-v8a` e `armeabi-v7a`
  - `launcher-pc/`: Electron `^14.0.0`, Electron Forge `6.0.0-beta.50`, TypeScript `3.9.10`, Webpack `4.46.0`
- **Ausentes localmente (bloqueios conhecidos):** Visual Studio 2022 (`v143` Win32), `.NET SDK` no Windows (`dotnet --list-sdks` vazio no host Windows, mas `.NET 10.0.404 SDK` ativo no WSL), pasta `Data/` do cliente, `MainOLD/`, dispositivo/emulador ADB conectado.

## Como Executar e Testar
- **Testes C++ `client-network` (WSL):**
  ```bash
  cd /home/bob/MuGlok/client-crossplatform
  mkdir -p test/client-network/build
  g++ -std=c++17 -Wall -Wextra -Isource \
    test/client-network/PacketAndProtectTests.cpp \
    source/PacketManager.cpp source/Platform/ProtocolProfile.cpp \
    source/Platform/SimpleModulusPortable.cpp \
    source/Protect.cpp source/CCRC32.cpp \
    -o test/client-network/build/network_tests && ./test/client-network/build/network_tests
  ```
- **Servidor OpenMU local (`127.0.0.1` no WSL):** `./tools/run-openmu.sh` (`44405` / `45901`, Admin Panel `http://127.0.0.1:5080`)
- **Launcher PC (Windows PowerShell em `I:\MuGlok-Dev\mu-launcher`):**
  ```powershell
  $env:npm_config_cache = "I:\MuGlok-Dev\caches\npm"
  npm test
  npm run lint
  $env:NODE_INSTALLER = "npm"; $env:NODE_OPTIONS = "--openssl-legacy-provider"; npm run package
  ```
- **Build APK Android sem `Data/` (Windows PowerShell em `I:\MuGlok-Dev\mu-glok\client-crossplatform\android`):**
  ```powershell
  $env:JAVA_HOME = "C:\Program Files\Android\Android Studio\jbr"
  $env:ANDROID_HOME = "I:\MuGlok-Dev\Android\Sdk"
  $env:ANDROID_SDK_ROOT = $env:ANDROID_HOME
  $env:GRADLE_USER_HOME = "I:\MuGlok-Dev\caches\gradle"
  $env:CMAKE_BUILD_PARALLEL_LEVEL = "2"
  .\gradlew.bat --no-daemon --console=plain --max-workers=1 assembleDebug "-PmuAutoSyncClientData=false" "-Pandroid.injected.build.abi=arm64-v8a"
  ```

## Links e Referências
- Repositório remoto: `https://github.com/eusouanderson/muGlok.git`
- Documentação técnica: [docs/BASELINE.md](../docs/BASELINE.md), [docs/BUILD_ENVIRONMENT.md](../docs/BUILD_ENVIRONMENT.md), [docs/ARCHITECTURE.md](../docs/ARCHITECTURE.md), [docs/DOMAIN_MAP.md](../docs/DOMAIN_MAP.md), [docs/PROTOCOL_GATE_OPENMU.md](../docs/PROTOCOL_GATE_OPENMU.md), [docs/ROADMAP.md](../docs/ROADMAP.md)
- Pipeline CI: [.github/workflows/android-apk-release.yml](../.github/workflows/android-apk-release.yml)

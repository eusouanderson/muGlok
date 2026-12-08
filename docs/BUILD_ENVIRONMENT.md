# Ambiente de Build e Descoberta (Fase A — Híbrido WSL + Windows)

Auditoria executada em `2026-12-07` no workspace `/home/bob/MuGlok` (`\\wsl.localhost\Debian\home\bob\MuGlok`) sem instalar ferramentas nem alterar `PATH` global.

---

## 1. Sistema Operacional e Hardware

| Camada | Valor observado |
| :--- | :--- |
| **WSL2 Distro** | Debian GNU/Linux 13 (`trixie`), kernel `6.6.87.2-microsoft-standard-WSL2` (`x86_64`) |
| **Recursos WSL2** | 4 vCPUs, `3.8 GiB` RAM (`2.0 GiB` swap), `923G` livres em `/` |
| **Windows Host** | Microsoft Windows 10 (`NT 10.0.19045.0`) |
| **Hardware Host** | Intel Core i7-9700 @ `3.00 GHz`, `15.93 GB` RAM |
| **Interop WSL → Windows** | `powershell.exe` `5.1.19041.5912`, `cmd.exe`, `/mnt/c` e `wslpath` ativos (`pwsh.exe` ausente) |

---

## 2. Inventário de Ferramentas Instaladas (WSL vs. Windows)

| Ferramenta | WSL (Linux) | Windows (Host) | Observação |
| :--- | :--- | :--- | :--- |
| **Git** | `/home/bob/bin/git` (`2.47.3`) | `C:\Program Files\Git\cmd\git.exe` (`2.52.0.windows.1`) | Manter 1 único ambiente Git por checkout. |
| **Node.js / npm** | `node v26.13.0`, `npm 12.2.2` (`/home/bob/.local/bin/`) | `node v20.11.1`, `npm 10.2.4` (`C:\Users\Administrador\AppData\Local\node-v20\`) | Windows `node v20.11.1` é mais próximo ao `launcher-pc` (Node 16 / Electron 14); `yarn` não verificado como instalado. |
| **C/C++ (Linux)** | `gcc` / `g++ 14.2.0`, `GNU Make 4.4.1` | — | Usado para testes unitários isolados de rede (`client-crossplatform/test/client-network/`); não atende `Main.sln` (Win32) nem Android NDK. |
| **Visual Studio / MSBuild / `cl.exe`** | Ausente | **VS 2022 Build Tools instalado em `I:\MuGlok-Dev\VS2022BuildTools`** (`MSBuild 17.14.60.43110`, MSVC `14.44.35207` Win32/x86, ATL/MFC, Windows SDK `10.0.26100.0`; shared em `I:\MuGlok-Dev\VS2022Shared`) | Compila `Main.sln` (`Release\|x86` → `Global Release\|Win32`) com limite térmico `$env:CL="/MP2"` e `/m:1`. |
| **CMake / Ninja** | Ausentes | **Instalado (`cmake/3.22.1` + Ninja no Android SDK em `I:\MuGlok-Dev\Android\Sdk`)** | Instalado via `android.exe` em `I:\MuGlok-Dev\Android\Sdk\cmake\3.22.1` (com junction de compatibilidade em `C:\Users\Administrador\AppData\Local\Android\Sdk`). |
| **Java / JDK** | Ausentes | Oracle Java `26.0.2` (`javapath`) + **Android Studio JBR `OpenJDK 21.0.10`** (`C:\Program Files\Android\Android Studio\jbr\bin\java.exe`) | Preferir o JBR `21.0.10` via `JAVA_HOME` local; Java 26 global tende a ser novo demais para Gradle/AGP `8.13.2`. |
| **Android Studio / SDK** | Ausentes | `C:\Program Files\Android\Android Studio` + SDK migrado para **`I:\MuGlok-Dev\Android\Sdk`** (`platforms`: `android-34`, `android-36.1`; `build-tools`: `34.0.0`, `35.0.0`, `36.0.0`; `platform-tools`; `cmdline-tools/latest`; `cmake/3.22.1`; `ndk/27.0.12077973`; `emulator/`) | Migrado de `C:\` para `I:\MuGlok-Dev\Android\Sdk` (liberando espaço em `C:\`), mantendo **junction NTFS** em `C:\Users\Administrador\AppData\Local\Android\Sdk` e `.gradle` → `I:\MuGlok-Dev\caches\gradle`. `0` dispositivos em `adb devices`. |
| **`.NET`** | **`.NET 10.0.404 SDK` user-local em `/home/bob/.dotnet`** | `C:\Program Files\dotnet\dotnet.exe` presente, mas **`dotnet --list-sdks` vazio** | OpenMU (`server-openmu/`, gitignored) compilado no WSL (`0` erros) com `PATH="/home/bob/.dotnet:$PATH"`, `npm_config_yes=true`, `-c Release -m:2 /p:BuildInParallel=false`. |
| **Python / curl** | `Python 3.13.5`, `curl` | — | Úteis para scripts auxiliares no WSL. |
| **Docker / winget** | `docker` ausente | `docker` e `winget` ausentes | — |

---

## 3. Confronto: Requisitos dos Repositórios × Ambiente Atual

| Componente | Requisitos observados no código | Status atual | Ação necessária |
| :--- | :--- | :--- | :--- |
| **`client-crossplatform` (Windows)** | `Main.sln` (`Release\|x86` → `Global Release\|Win32`), `Main.vcxproj` (`PlatformToolset v143`, `Win32`/x86, Windows SDK `10.0.26100.0`, libs em `Dependencies/lib`), + assets `Data/` externos. | **Compilado (`MSBUILD_EXIT=0`) + staging montado** | VS 2022 Build Tools em `I:\MuGlok-Dev\VS2022BuildTools`; `Main.exe` (`7.252.480` bytes) compilado com `$env:CL="/MP2"`, `/m:1`, `/p:BuildInParallel=false`, `/p:MultiProcessorCompilation=false`. Staging isolado em `I:\MuGlok-Dev\run-pc-test\` usando `I:\MuExemploComData\Data` via junctions + `Configs.xtm`/`CustomJewel.xtm` (`tools/gen_client_configs.cpp`). Falta abrir GUI ao vivo contra OpenMU. |
| **`client-crossplatform` (Android)** | AGP `8.13.2`, Gradle `9.0-milestone-1`, `compileSdk 34`, `minSdk 24`, `targetSdk 34`, `CMake 3.22.1`, NDK (`27.0.12077973`, `native_app_glue` + C++17 para `arm64-v8a` e `armeabi-v7a`), além de `Data/` ou `-PmuAutoSyncClientData=false`. | **APK Debug `arm64-v8a` compilado (`exit 0`) sem `Data/`** | Compilado e migrado para `I:\MuGlok-Dev\mu-glok` (`local.properties` → `I:\MuGlok-Dev\Android\Sdk`, `--max-workers=1`, `CMAKE_BUILD_PARALLEL_LEVEL=2`). Faltam: teste em aparelho/emulador real, `Data/` licenciado e `armeabi-v7a` opcional. |
| **`launcher-pc` (Windows)** | Electron `^14.0.0`, Electron Forge `6.0.0-beta.50` (`maker-squirrel`), TypeScript `^3.7.0`, `winreg`, `yarn.lock`. CI usa Node `16.x` + `yarn`. | **Validado na Fase B (Windows)** | Checkout migrado para **`I:\MuGlok-Dev\mu-launcher`** (validado `npm test` `19/19` em `I:\` com `$env:npm_config_cache='I:\MuGlok-Dev\caches\npm'`, `NODE_INSTALLER=npm`, `NODE_OPTIONS=--openssl-legacy-provider`). |
| **Servidor (OpenMU)** | `MUnique/OpenMU` (`net10.0`, `src/Startup/MUnique.OpenMU.Startup.csproj`). | **Validado no WSL (`-demo` + E2E TCP)** | Compilado e executado em `127.0.0.1` (`-demo -autostart -version:season6 -resolveIP:127.0.0.1`) com `.NET 10.0.404 SDK` em `/home/bob/.dotnet` (fora do `PATH` global). |

---

## 4. Armadilhas Comprovadas neste Ambiente

1. **PowerShell interop travando em stdin:** chamadas `powershell.exe` a partir do WSL sem `-NonInteractive -NoProfile` e `< /dev/null` podem aguardar entrada indefinidamente. Usar sempre:
   ```bash
   powershell.exe -NonInteractive -NoProfile -Command '...' < /dev/null
   ```
2. **`cmd.exe` / `npm.cmd` rejeita caminho UNC (`\\wsl.localhost\...`):** comprovado na execução de `npm --version` com CWD em `\\wsl.localhost\Debian\home\bob\MuGlok` (`CMD.EXE` padronizou para a pasta do Windows). Builds Windows de `launcher-pc` e `client-crossplatform` devem rodar em diretório com letra de unidade no Windows (ex.: `C:\dev\MuGlok\...`).
3. **Conflito de Java no Windows:** `java` no `PATH` é `26.0.2`, enquanto o JBR embutido do Android Studio é `OpenJDK 21.0.10`. Ao rodar Gradle no Windows, definir `JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'` na sessão.
4. **Arquivos locais macOS comitados no cliente:** `android/local.properties` traz `sdk.dir=/Users/bramante/Library/Android/sdk` e `android/.cxx/`, `android/.gradle/`, `android/.idea/` e `android/.tmp/` estão presentes no clone. Não misturar caches nem sobrescrever arquivos sem branch/backup.
5. **Electron Forge 6 (`launcher-pc`) com `yarn.lock` no Node 20 sem `yarn` instalado:**
   - `@electron-forge/cli@6.0.0-beta.50` detecta `yarn.lock` e falha com `spawn yarn ENOENT` a menos que `NODE_INSTALLER=npm` seja definido na sessão.
   - Webpack `4.46.0` no Node `v20.11.1` requer `NODE_OPTIONS=--openssl-legacy-provider`.
   - `npm install` requer `--legacy-peer-deps` devido às peer dependencies antigas do ecossistema Electron 14 / React 16.

6. **Limite de paralelismo Ninja/CMake no Windows (i7-9700 / `15,93 GB` RAM):**
   - Compilar ~494 arquivos C++17 com o paralelismo padrão do Ninja (`10` jobs simultâneos) junto com `vmmem` (WSL2), Chrome e VS Code causou desligamentos súbitos do Windows (`EventLog 6008` sem tela azul).
   - **Regra operacional:** limitar sempre a compilação nativa no Windows com `$env:CMAKE_BUILD_PARALLEL_LEVEL = "2"` e `--max-workers=1` (e preferir uma ABI por vez via `"-Pandroid.injected.build.abi=arm64-v8a"`). Nota: quando `-Pandroid.injected.build.abi` é usado, o AGP `8.13.2` grava o APK em `app\build\intermediates\apk\debug\app-debug.apk`.
   - Em PowerShell invocando `.bat` (`gradlew.bat`), sempre colocar flags com ponto entre aspas (`"-Pandroid.injected.build.abi=arm64-v8a"`) para evitar que o parser do PowerShell divida o argumento.

---

## 5. Recomendação de Onde Compilar Cada Componente

- **Edição, auditoria Git, scripts e documentação:** WSL (`/home/bob/MuGlok`) com `git 2.47.3` (`/home/bob/MuGlok/launcher-pc` permanece como fonte principal no WSL).
- **Política de disco Windows (`I:\MuGlok-Dev\` — `452,77 GB` livres vs `11,64 GB` livres em `C:\` após VS 2022):** todos os checkouts, SDKs, VS Build Tools e caches Windows ficam em `I:\MuGlok-Dev\` (`/mnt/i/MuGlok-Dev` no WSL) para não saturar `C:\` (`111,68 GB`).
- **`launcher-pc` (Windows):** Windows (`node v20.11.1` + `npm 10.2.4`) no checkout Windows dedicado **`I:\MuGlok-Dev\mu-launcher`** (sincronizado via `I:\MuGlok-Dev\_bundles`), com `npm_config_cache=I:\MuGlok-Dev\caches\npm`, `NODE_INSTALLER=npm` e `NODE_OPTIONS=--openssl-legacy-provider`. Jamais rodar `npm.cmd` dentro de `\\wsl.localhost\...`.
- **`client-crossplatform` (Windows):** Windows em **`I:\MuGlok-Dev\mu-glok`** com **`I:\MuGlok-Dev\VS2022BuildTools\MSBuild\Current\Bin\MSBuild.exe`**, sempre limitando compilação C++ para proteção térmica (`$env:CL="/MP2"`, `/m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false`) e configuração `/p:Configuration=Release /p:Platform=x86` na `Main.sln`. Staging isolado de teste em `I:\MuGlok-Dev\run-pc-test\` (com `Data/` de `I:\MuExemploComData` preservado intacto).
- **`client-crossplatform` (Android):** Windows em **`I:\MuGlok-Dev\mu-glok`** com Android Studio JBR `21.0.10`, SDK `I:\MuGlok-Dev\Android\Sdk` (`ANDROID_HOME`), `GRADLE_USER_HOME=I:\MuGlok-Dev\caches\gradle`, `CMAKE_BUILD_PARALLEL_LEVEL=2` e `--max-workers=1`.

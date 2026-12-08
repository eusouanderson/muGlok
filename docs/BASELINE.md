# Baseline Técnico do Projeto MuGlok (Fase 0)

Data da auditoria: `2026-12-07`. Nenhum código-fonte dos repositórios foi modificado e nenhum build foi declarado concluído sem execução real.

---

## 1. Estado Real do Monorepo e Origens

- **Monorepo unificado:** consolidado em `https://github.com/eusouanderson/muGlok.git` (branch `main`, commit inicial `af35d9f`), removendo `.git` aninhados (com backups completos em `.bundle` preservados em scratch), removendo caches upstream macOS/locais (~606 MB em `client-crossplatform/android/`) e sanitizando `client_runtime.ini` para `127.0.0.1` com credenciais vazias.

| Pasta local | Repositório origem (histórico preservado) | Branch / HEAD original | Upstream original | Status Git pré-monorepo | Licença encontrada |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `client-crossplatform/` | `https://github.com/eusouanderson/Mu-Online-CrossPlataform.git` | `feat/phase3-network-tests` (`4ccf124`) | `bhrama-br/Mu-Online-CrossPlataform` `main` (`401674e6d293e194c2783e9265b3208a858dd761`) | Limpo, integrado ao monorepo `muGlok` | **Nenhum arquivo `LICENSE*` encontrado no repo** |
| `launcher-pc/` | `https://github.com/eusouanderson/mu-launcher.git` | `feat/phase4-patcher-domain` (`cd7893f`) | `Profesor08/mu-launcher` `master` (`2443639498e469c22495f361547b3ed0aa9efda1`) | Limpo, integrado ao monorepo `muGlok` (checkout Windows migrado para `I:\MuGlok-Dev\mu-launcher`) | `MIT` declarada em `package.json` |

---

## 2. Inventário Verificado: `client-crossplatform/`

Base: cliente C++ MU Online (RoxGaming 5.2) com port Android em andamento.

### O que existe no checkout
- **Build Windows:** `Main.sln` (Visual Studio 17 `17.10.35122.118`, configurações `Debug|x86` -> `NewDebug|Win32` e `Release|x86` -> `Global Release|Win32`), `Main.vcxproj` (`PlatformToolset v143`, `TargetMachine MachineX86`, `WindowsTargetPlatformVersion 10.0`), `Main.vcxproj.filters`, `Main.vcxproj.user`.
- **Build Android:** `android/build.gradle` (AGP `8.13.2`), `android/gradle/wrapper/gradle-wrapper.properties` (Gradle `9.0-milestone-1`), `android/app/build.gradle` (`com.roxgaming.mu`, `compileSdk 34`, `minSdk 24`, `targetSdk 34`, CMake `3.22.1`, ABIs `arm64-v8a` e `armeabi-v7a`), `android/app/src/main/AndroidManifest.xml` (`NativeActivity`, `INTERNET`, `glEsVersion 0x00020000`, `landscape`), `android/app/src/main/cpp/CMakeLists.txt` (617 linhas), `android/app/src/main/cpp/android_bootstrap.cpp` (~230 KB), `android/run_adb_debug.sh`.
- **Código-fonte e camada multiplataforma:**
  - `source/` (fontes legados + engine + `OpenGL3/`, `GameShop/`, `Math/`, `Time/`, `Utilities/`, `ExternalObject/`)
  - `source/Platform/` (camada de portabilidade Android: EGL window, OpenGLES backend, Win32/Winsock compat, poll socket IO, asset path, bootstrap de config/crypto/connect/game server, text renderer com `stb_truetype`, audio stubs, touch/mouse input).
- **Dependências vendorizadas:** `Dependencies/` (`include/`, `lib/`, `jpeg-9e-src/`, `lua-5.1.5-src/`).
- **Documentação interna do repo:** `README.md`, `ANDROID_PORT_README.md`, `MOBILE_PORT_ASSESSMENT.md`, `AGENTS.md`, `CLAUDE.md`, `android/README.md`.
- **Artefatos de ambiente do autor versionados no repo:** `android/local.properties` (`/Users/bramante/Library/Android/sdk`), `android/.gradle/`, `android/app/.cxx/`, `android/.idea/`, `android/.tmp/` (inclui screenshots e `.ini` de teste), `.DS_Store`.

### O que NÃO existe (ou está ausente)
- **`MainOLD/`:** **ausente** no checkout (listado em `.gitignore` como `MainOld`). Não há pasta `MainOLD/` disponível para comparação neste clone.
- **`Data/` (assets do cliente):** **ausente** tanto na raiz quanto em `android/app/src/main/assets/Data/` e em `../../../Client/Data`. Apenas `android/app/src/main/assets/client_runtime.ini` e `README.txt` estão presentes.
- **Testes automatizados:** `10` testes unitários C++ offline no domínio de rede (`client-crossplatform/test/client-network/PacketAndProtectTests.cpp`, `10/10` passando via `g++ 14.2.0` no WSL com `-Wall -Wextra`), cobrindo `CPacketManager`, `CProtect`, `Login`, `CSimpleModulus` (`source/Platform/SimpleModulusPortable.cpp`) e `ProtocolProfile` compartilhado PC/Android (`source/Platform/ProtocolProfile.*` integrado em `StreamPacketEngine.h`, `PacketManager.cpp`, `GameServerBootstrap.cpp`, `GameClientRuntimeConfig.*`, `Main.vcxproj` e `CMakeLists.txt`). Além disso, `OpenMuE2EProbe.cpp` valida em C++ TCP real ConnectServer (`44405`), Welcome (`0xF1 0x00`), Login cifrado `0xC3` (`0xF1 0x01`), `CharacterList` (`0xF3 0x00`) e `SelectCharacter`/`CharacterInformation` (`0xF3 0x03` decifrado S→C) contra OpenMU local.
- **Auditoria de protocolo:** detalhamento byte-a-byte e checklist de desbloqueio em [PROTOCOL_GATE_OPENMU.md](./PROTOCOL_GATE_OPENMU.md).
- **Segurança/config no monorepo:** `android/app/src/main/assets/client_runtime.ini` originalmente trazia IP/credenciais de debug do autor upstream (sanitizado para `127.0.0.1` e credenciais vazias antes do push inicial para `muGlok.git`).

---

## 3. Inventário Verificado: `launcher-pc/`

Base: launcher open source Electron Forge com React + MobX + TypeScript.

### O que existe no checkout
- **Configuração e build:** `package.json` (`electron ^14.0.0`, `@electron-forge/cli 6.0.0-beta.50`, `maker-squirrel`, `maker-zip`, `maker-deb`, `maker-rpm`, `plugin-webpack`, `typescript ^3.7.0`, `tslint ^6.1.1`), `forge.config.js`, `webpack.main.config.js`, `webpack.renderer.config.js`, `webpack.rules.js`, `webpack.plugins.js`, `tsconfig.json`, `tslint.json`, `yarn.lock`, `.github/workflows/make.yml`.
- **Main process (`src/main/`):** `main.ts`, `config.ts`, `index.d.ts`, `app/Window.ts`, `app/GameClient.ts`, `app/utils.ts`.
- **Renderer (`src/renderer/`):** `renderer.tsx`, `store.ts`, `components/` (App, botões, `config-panel/`, `form/`, `icons/`, `modal/`, `progress-bar/`, `Sparks`), `utils/` (`math.ts`, `sound.ts`, `updater.ts`), `assets/` (imagens, fontes, som, vídeo).

### O que NÃO existe / limitações confirmadas
- **Patcher real ausente (resolvido na branch `feat/phase4-patcher-domain`):** `src/renderer/utils/updater.ts` foi migrado do mock `fakeUpdate` para IPC real (`run-patch` / `patch-progress`) conectado ao domínio `patcher/`.
- **Acoplamento forte com Windows (desacoplado na branch `feat/phase4-patcher-domain`):** `src/main/config.ts` substituiu o caminho fixo `E:\Games\Mu\main.exe` por `resolveLauncherRuntimeConfig()` (`MUGLOK_*` env / `launcher.config.json` / fallback local); opções de cliente no Registro (`winreg`) continuam acopladas ao Windows.
- **Segurança Electron endurecida (na branch `feat/phase4-patcher-domain`):** `src/main/preload.ts` expõe `window.muLauncher` via `contextBridge`; `Window.ts` usa `contextIsolation: true` e `nodeIntegration: false`; `0` imports de `"electron"` permanecem em `src/renderer/`.
- **Testes automatizados:** `19` testes reais (`13` em `patcher/test/` + `6` em `server-directory/test/`) executados via `npm test` (`tsc -p tsconfig.test.json` + ambos os runners).

---

## 4. Matriz de Prontidão de Builds (Fase 0 / Ambiente Fase B)

| Alvo de build | Executado? | Resultado / Bloqueio atual |
| :--- | :--- | :--- |
| **Cliente C++ Windows (`Main.sln`)** | **Sim (Windows)** | **`Main.exe` (`Release\|x86` → `Global Release\|Win32`) compilado (`MSBUILD_EXIT=0`).** Artefato em `I:\MuGlok-Dev\mu-glok\client-crossplatform\Global Release\Main.exe` (`7.252.480` bytes, SHA-256 `D4DCAF361BE73306AC82A8C58EEB175D4151B15EDD10A98D9A5FFB7B1B0DFA58`; dependência externa `wzAudio.dll` → `vorbisfile.dll` → `ogg.dll`). Staging isolado montado em `I:\MuGlok-Dev\run-pc-test\` apontando via junctions para `I:\MuExemploComData\Data` (com `Enc1.dat`/`Dec2.dat` idênticos ao perfil `OpenMuSeason6`) + `Configs.xtm`/`CustomJewel.xtm` (`tools/gen_client_configs.cpp`) + `client_runtime.ini` (`ProtocolProfile=openmu_s6`). **Execução GUI/login ao vivo ainda não testada.** |
| **Cliente C++ Android (`assembleDebug`)** | **Sim (Windows)** | **APK `arm64-v8a` compilado (`exit 0`, sem `Data/`) e verificado.** Gerado originalmente em `C:\dev\mu-glok` (`4.605.091` bytes, SHA-256 `1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9`, `apksigner verify` OK) com `-PmuAutoSyncClientData=false -Pandroid.injected.build.abi=arm64-v8a`, e checkout/SDK migrados para `I:\MuGlok-Dev\mu-glok` e `I:\MuGlok-Dev\Android\Sdk`. Publicado na GitHub Release `v0.1.0-alpha.1` via `gh` CLI porque o GitHub Actions segue desabilitado na conta `eusouanderson` (`HTTP 422`). **Ainda não executado em aparelho/emulador real; ABI `armeabi-v7a` e assets `Data/` pendentes.** |
| **Launcher PC (`launcher-pc`)** | **Sim (Windows)** | **Sucesso (`exit 0`):** `19/19` testes (`test`), `lint`, `package` e `make` validados (`feat/phase4-patcher-domain` @ `cd7893f`), checkout migrado para **`I:\MuGlok-Dev\mu-launcher`** com `npm test` `19/19` re-validado no disco `I:\`. **Ainda não executado em GUI.** |
| **Servidor (OpenMU)** | **Sim (WSL)** | **Sucesso (`exit 0`):** `MUnique/OpenMU` (`e9662579f`) compilado com `.NET 10.0.404 SDK` (`/home/bob/.dotnet`), launcher operacional em `tools/run-openmu.sh` e validado em E2E TCP (`OpenMuE2EProbe`) no ConnectServer (`44405`→`45901`), Welcome, Login cifrado `CSimpleModulus` (`0xF1 0x01` → `Okay`), `CharacterList` (`144B` = `8 + 4*34`) e `SelectCharacter`/`CharacterInformation` (`0xC3 0xF3 0x03` decifrado `71B`, `MapId=0 X=140 Y=118`). |

---

## 5. Evidências Reais de Build e Testes: `launcher-pc` (`feat/phase4-patcher-domain`)

- **Ambiente:** Windows 10 (`NT 10.0.19045.0`) via `powershell.exe -NonInteractive -NoProfile` a partir do WSL, no checkout Windows dedicado `C:\dev\mu-launcher` (`HEAD cd7893f`, sincronizado via `git bundle` da branch `feat/phase4-patcher-domain`).
- **Ferramentas:** `git version 2.52.0.windows.1`, `node v20.11.1`, `npm 10.2.4`, TypeScript `3.9.10`.
- **Comandos executados e resultados (após última edição `cd7893f`):**
  1. `npm test` (`tsc -p tsconfig.test.json && node .tmp-test-dist/patcher/test/run-tests.js && node .tmp-test-dist/server-directory/test/run-tests.js`) → **exit code `0`** (`13/13` em `patcher/test/` + `6/6` em `server-directory/test/` = `19/19` passando, sem internet).
  2. `npm run lint` (`tslint -p tsconfig.json`) → **exit code `0`**.
  3. `$env:NODE_INSTALLER = "npm"; $env:NODE_OPTIONS = "--openssl-legacy-provider"; npm run package` → **exit code `0`** (`preload.js` gerado com `12.927` bytes; `LEAKED_TEST_FILES: 0`).
  4. Limpando `C:\dev\mu-launcher\out` e pré-criando `out\make\squirrel.windows\x64` + `$env:NODE_INSTALLER = "npm"; $env:NODE_OPTIONS = "--openssl-legacy-provider"; npm run make` → **exit code `0`** (nota: rodar `npm run make` diretamente sobre `out\` já populado causou falha intermitente no `Squirrel.exe`, resolvida ao limpar `out\` antes).
- **Artefatos reais produzidos:**
  - `C:\dev\mu-launcher\out\mu-launcher-win32-x64\mu-launcher.exe` (`137.068.544` bytes)
  - `C:\dev\mu-launcher\out\mu-launcher-win32-x64\resources\app\.webpack\renderer\main_window\preload.js` (`12.927` bytes)
  - `C:\dev\mu-launcher\out\make\squirrel.windows\x64\mu-launcher-1.0.0 Setup.exe` (`86.577.152` bytes)
  - `C:\dev\mu-launcher\out\make\squirrel.windows\x64\mu_launcher-1.0.0-full.nupkg` (`85.937.364` bytes)
  - `C:\dev\mu-launcher\out\make\squirrel.windows\x64\RELEASES` (`81` bytes)
- **Status de validação:** compilado, testado (`19/19`), lintado e empacotado (`package` + `make` Squirrel `win32/x64` com `preload.js` e sem vazar arquivos `test/`); execução visual da interface Electron e abertura manual do `.exe` ainda não testadas.

---

## 6. Evidências Reais de Build: Cliente Android (`v0.1.0-alpha.1`)

- **Ambiente Windows:** `C:\dev\mu-glok\client-crossplatform\android`, OpenJDK `21.0.10` (`Android Studio\jbr`), `cmake/3.22.1`, `ndk/27.0.12077973`, `build-tools/35.0.0`, `platforms/android-34`.
- **Comando executado:**
  `.\gradlew.bat --no-daemon --console=plain --max-workers=1 assembleDebug "-PmuAutoSyncClientData=false" "-Pandroid.injected.build.abi=arm64-v8a"` (com `CMAKE_BUILD_PARALLEL_LEVEL=2`) → **exit code `0`** (`BUILD SUCCESSFUL in 12s`, reaproveitando `libmu_android_bootstrap.so` já linkada).
- **Artefato gerado e copiado para `dist/release/` (gitignored):**
  - `MuGlok-android-v0.1.0-alpha.1-arm64-v8a-debug.apk` (`4.605.091` bytes)
  - SHA-256: `1a7ddde6e86136c4eaecfa91e0569f9d211ca083f94aa0600365c98c3d495ce9` (`sha256sum -c`: `OK`)
  - Conteúdo verificado via `zipfile`: `7` entradas — `AndroidManifest.xml` (`3.056` bytes), `classes.dex` (`1.068` bytes), `lib/arm64-v8a/libmu_android_bootstrap.so` (`14.031.840` bytes stripped), `assets/client_runtime.ini` (`284` bytes com `127.0.0.1` e credenciais vazias); `0` arquivos em `assets/Data/`.
  - Assinatura verificada via `apksigner.bat verify --print-certs`: `CN=Android Debug`, SHA-256 `205d3acca33019500ac64ecab113e6bfb6bb1554cc3e3e1d78a4e2ffd0f4e9f5`.
- **Limitação explícita:** build de debug `arm64-v8a` sem assets proprietários `Data/` e **ainda não testado em aparelho/emulador Android real**.

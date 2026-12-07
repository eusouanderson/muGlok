# Mapa de Domínios e Estratégia Inicial de Testes

Auditoria inicial realizada sem mover arquivos nem alterar código dos repositórios clonados.

---

## 1. Mapeamento Atual → Domínios Funcionais

| Domínio conceitual | Localização real atual | Stack | Observações e acoplamentos atuais |
| :--- | :--- | :--- | :--- |
| **`client-core`** | `client-crossplatform/source/` (lógica global, `Protect`, `LoadData`, `Time/`, `Math/`) | C++ | Altamente acoplado a globais legados e pré-compilado `stdafx.h`. |
| **`client-rendering`** | `client-crossplatform/source/ZzzOpenglUtil*`, `ZzzBMD*`, `ZzzLodTerrain*`, `ZzzTexture*`, `OpenGL3/`, `Platform/OpenGLESRenderBackend*`, `Platform/AndroidTextRenderer*` | C++ / OpenGL / GLES2 | Windows usa pipeline fixo GL; Android usa tradutor GLES2 + `stb_truetype`. |
| **`client-platform`** | `client-crossplatform/source/Platform/` (`AndroidWin32Compat*`, `GameAssetPath*`, `GameMouseInput*`, `AudioAndroidStub`, `LegacyClientRuntime*`) | C++ | 38 arquivos na camada de plataforma; áudio ainda é stub no Android. |
| **`client-network`** | `client-crossplatform/source/WSclient*`, `WSctlc*`, `PacketManager*`, `SimpleModulus.h`, `Platform/WinsockAndroidCompat.h`, `Platform/AndroidNetworkPollCompat*`, `Platform/GamePacketCryptoBootstrap*`, `Platform/GameConnectServerBootstrap*`, `Platform/GameServerBootstrap*` + `test/client-network/` | C++ | **Risco crítico:** `CSimpleModulus` é stub pass-through no Android e `.lib` pré-compilada no Windows; `CPacketManager` e `CProtect` já cobertos por `5` testes C++ em `test/client-network/`. |
| **`client-ui` & `client-gameplay`** | `client-crossplatform/source/UIMng*`, `Login*`, `Char*`, `ServerSelWin*`, `NewUI*`, `ZzzScene*`, `ZzzCharacter*`, `ZzzInventory*`, `ZzzAI*`, `GameShop/` | C++ | UI original sendo religada no Android (`ANDROID_PORT_README.md`). |
| **`android-app`** | `client-crossplatform/android/` (`app/build.gradle`, `AndroidManifest.xml`, `cpp/android_bootstrap.cpp`, `cpp/CMakeLists.txt`) | Gradle / CMake / C++ | `android_bootstrap.cpp` (~230 KB) concentra shell + bootstrap; futuro candidato a modularização incremental. |
| **`launcher` (UI / shell / registry)** | `launcher-pc/src/main/` + `launcher-pc/src/renderer/` | Electron 14 / TS / React / MobX | `preload.ts` com `contextBridge` (`contextIsolation: true`, `nodeIntegration: false`), `config.ts` desacoplado via `resolveLauncherRuntimeConfig()`, UI de servidor/notícias (`ServerNewsPanel`) e botão `RepairButton`; `winreg` permanece no main process. |
| **`launcher/patcher`** | `launcher-pc/patcher/{src,test}/` (`feat/phase4-patcher-domain`) | TypeScript 3.9 / Node 16+ | Domínio estruturado com `Patcher.types.ts`, `PatchManifestValidator`, `PatchPlanBuilder` (inclui `forceRepair`), `ApplyPatchUseCase` (SHA-256 + staging + rollback), `Sha256Verifier`, `LocalFileSystem`, `HttpFileDownloader` e `13` testes em `patcher/test/`. |
| **`launcher/server-directory`** | `launcher-pc/server-directory/{src,test}/` (`feat/phase4-patcher-domain`) | TypeScript 3.9 / Node 16+ | Domínio estruturado com `ServerDirectory.types.ts`, `ServerCatalogValidator`, `HttpCatalogClient`, `TcpServerStatusProbe`, `LoadLauncherFeedUseCase` (com fallback local) e `6` testes em `server-directory/test/`. |
| **`patch-service` / `server` / `web-portal`** | *Não existem ainda no workspace* | A definir | Serão criados apenas quando as respectivas fases começarem (não criar pastas vazias). |

---

## 2. Inventário Real de Testes Existentes

| Repositório | Testes automatizados encontrados | Observação |
| :--- | :--- | :--- |
| **`client-crossplatform/`** | **`5` testes C++ (`5/5` passando)** em `test/client-network/` (`feat/phase3-network-tests`) | Compilados e executados no WSL com `g++ 14.2.0` (`PacketManager.cpp`, `Protect.cpp`, `CCRC32.cpp`) usando apenas chaves sintéticas. Sem testes para `WSclient`, rendering, OpenGL ES, Android lifecycle ou E2E OpenMU. |
| **`launcher-pc/`** | **`19` testes (`13` em `patcher/test/` + `6` em `server-directory/test/`) — `19/19` passando** | `npm test` executa `tsconfig.test.json` + ambos os runners sem internet e sem embutir testes em `out/`. UI React/Electron e `winreg` ainda sem testes automatizados. |

---

## 3. Riscos de Reorganização e Estratégia Incremental

1. **Preservar builds upstream:**
   - No `client-crossplatform/`, `Main.vcxproj` (1.230 linhas) e `android/app/src/main/cpp/CMakeLists.txt` (617 linhas) listam os fontes manualmente por caminho relativo (`source/...`). Mover arquivos em massa quebraria ambos os builds imediatamente.
   - No `launcher-pc/`, `forge.config.js` e `webpack.*.config.js` apontam para `./src/main/main.ts` e `./src/renderer/renderer.tsx`.
2. **Regra para novos domínios e refatorações:**
   - **Código novo (ex.: `patcher/`, `patch-service/`, utilitários desacoplados do launcher, novos módulos C++):** já nascer estruturado por domínio com `types/` próprio e pasta `test/` local (`unit/`, `integration/`, `contract/`, `fixtures/`), sem incluir `test/` nos binários finais.
   - **Código legado existente:** refatorar **um domínio por vez** somente após o build baseline correspondente estar reproduzível (Fase B) e passando pelo gate de 8 pontos da skill `mu-domain-organization-testing`.
3. **Alvos prioritários para primeiros testes reais (quando as builds estiverem ativas):**
   - `launcher-pc`: extrair lógica pura de versão/manifesto/SHA-256 fora do Electron/WinReg e cobri-la com testes unitários em `test/unit/`.
   - `client-network`: testes de contrato/regressão de serialização, criptografia (`PacketManager` + `SimpleModulus`) e compatibilidade Windows × Android.

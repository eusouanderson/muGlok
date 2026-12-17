# Estado Atual do Projeto

- **Última atualização:** `2026-12-17`
- **Resumo:** Implementadas e compiladas correções para 4 bugs no cliente PC (`TASK-083`, `v0.1.0-alpha.22`: `CharMakeWin` para `Crusader`, `Mage_Lemuria` e aproximação das classes `#8`–`#16`; decodificação `WORD` LE de `ReceiveLevelUp`/`ReceiveAddPoint` para o HUD `C` no OpenMU; isolamento de `Data\World1` no staging sem anel central conflitante) e correções de boot/extração/viewport no APK Android (`TASK-025`/`TASK-007`: fallback `Npcname(<lang>).txt`, `mu_android_fopen` case-insensitive, manifesto persistente em `android_bootstrap.cpp` e APK instalado via ADB no MuMu `127.0.0.1:16384`).
- **Tarefa ativa:** Aguardando validação ao vivo do usuário para `TASK-083` (`v0.1.0-alpha.22` PC) e reabertura do emulador MuMu para validação visual de `TASK-025`/`TASK-007` (APK Android já instalado).
- **Último ponto de retomada:**
  - `Main.exe` (`7.528.960` bytes, SHA-256 `7f155f96f3d266d35675a0ada67782265c74f513363c7a7a4be4370959983ce7`, release `v0.1.0-alpha.22`) implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - APK completo (`I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk`, `1.325.401.195` bytes, SHA-256 `26ad2fa297667b21bbab8b2ae20cd8ab84a45e0fa8298c9cad5c12335b9f80e0`, assinado v2) instalado no MuMu Player (`127.0.0.1:16384`) com `adb reverse tcp:44405` / `tcp:45901`; emulador offline antes da captura de screenshot.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.053.838` bytes, manifesto com SHA-256 `7f155f96...`).
- **Bloqueios:**
  - **Validação visual Android (`TASK-007`/`TASK-025`):** emulador MuMu (`127.0.0.1:16384`) desconectado antes do print pós-instalação.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Validar ao vivo `TASK-083` no cliente PC (`Crusader`/`Mage_Lemuria` e câmera em `CharMakeWin`, `LevelUp` no HUD `C`, Lorencia sem teleport) e reabrir o MuMu para testar o novo APK já instalado (`adb reverse tcp:44405/45901`); em seguida escolher entre `TASK-038` (sets Grow Lancer), `TASK-034` (mapa piloto pós-S6), `TASK-035` (skills pós-S6) ou `TASK-048` (auditoria MU ALL SEASONS).

## Última Validação
- **Build Win32, Decoder/Bootstrap Tests & `MuError.log` (`MSBuild Main.vcxproj Global Release|Win32`, `/m:1`, `2026-12-17`):**
  - `SkillScriptDecoderTests.cpp`: `22 passed, 0 failed`.
  - `LanguageAssetBootstrapTests.cpp`: `ALL PASSED (failures=0)` (`8/8`).
  - `MSBuild Main.vcxproj Global Release|Win32`: `MSBUILD_EXIT=0` (18s), `Main.exe` `7.528.960` bytes (`SHA-256 7f155f96f3d266d35675a0ada67782265c74f513363c7a7a4be4370959983ce7`, `v0.1.0-alpha.22`).
  - Patcher `8088` atualizado (`515` arquivos / `46.053.838` bytes, `/manifest.json` com `7f155f96...`), staging `Data\World1` verificado em Python (`STAGING_WORLD1: stride=2 all_diffs=249 center_ring_diffs=0`, `CLIENTE_ME_UNTOUCHED: stride=1 center_ring_diffs=173`), e `MuError.log` confirmando carga completa + conexão `127.0.0.1:44405` (`> First Load Files OK.`, `OpenSkillScript ... 600/650`, `> Loading ok.`, `> Login Scene init success.`, `Success Receive Server List.`).
- **Build Android Full APK (`build-android-apk-safe.ps1 -GradleWorkers 1`, `2026-12-17`):**
  - `BUILD SUCCESSFUL in 8m 10s`, `apksigner.bat verify --verbose`: `Verified using v2 scheme (APK Signature Scheme v2): true`, SHA-256 `26ad2fa297667b21bbab8b2ae20cd8ab84a45e0fa8298c9cad5c12335b9f80e0`, `adb install -r`: `Success: streamed 1325401195 bytes` no MuMu (`127.0.0.1:16384`).
- **C++ Unit Tests (`2026-12-17`, `-std=c++17 -Wall -Wextra`):** `SkillScriptDecoderTests.cpp` — **`22/22 PASS, 0 Failed`** (detecção sintética 88B vs 80B + decodificação real de `I:\MuGlok-Dev\run-pc-test\Data\Local\eng\Skill_eng.bmd` para IDs `1, 6, 9, 17, 39, 41, 42, 43, 65, 215, 232, 236, 260, 264, 265, 330, 385`).
- **Build Win32 & Smoke test 30s (`MSBuild Main.vcxproj Global Release|Win32`, `/m:1`, `2026-12-17`):** **`MSBUILD_EXIT=0`** (50s incremental), `Main.exe` `7.526.912` bytes (`SHA-256 459cb02503aa9bf331d67aeda7d0c51be3e85148e76e88632a63fb845a899faa`, `v0.1.0-alpha.20`), patcher `8088` atualizado (`515` arquivos / `46.051.790` bytes), `SMOKE_ALIVE_30S=True`, `MuError.log`: `> OpenSkillScript: Data\Local\Eng\Skill_Eng.bmd loaded 600/650 skills (record=88B, struct=80B)` e `> Main Scene init success.`.
- **OpenMU NUnit (`2026-12-15`, single-worker `-m:1`, `MaxCpuCount=1`):**
  - `ExtendedClassesSkillsDataTest` + `SkillMasterStoreDataTest`: `Passed! - Failed: 0, Passed: 3, Skipped: 0, Total: 3`.
  - `SkillListTest.LeadershipRequirementSkippedForNonLordClassesAsync`: `Passed! - Failed: 0, Passed: 1, Skipped: 0, Total: 1`.
- **OpenMU Startup Release (`2026-12-15`, single-worker `-m:1`):** `0 Warning(s), 0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS`.
- **Build Win32 & Smoke test 12s (`MSBuild Main.vcxproj Global Release|Win32`, `/m:1`, `2026-12-15`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.526.400` bytes (`SHA-256 35521a00d1e8a9d4d3e3fc58a2b74c5e083f7bbe73a1264d64bd15ae2dff61ae`, `v0.1.0-alpha.19`), patcher `8088` recarregado (`515` arquivos / `46.051.278` bytes), `SMOKE_ALIVE_12S=True`.
- **OpenMU NUnit (`2026-12-15`, single-worker `-m:1`):** `SkillMasterStoreDataTest` (`1/1 PASS`, `0 Failed`, `--filter "FullyQualifiedName~SkillMasterStoreDataTest"`).
- **OpenMU Startup Release (`2026-12-15`, single-worker `-m:1`):** `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS` e `SKILL_MASTER_ZERO_OVERFLOW`.
- **C++ Unit Tests (`2026-12-15`, `-Wall -Wextra -Werror`):** `Class16ProtocolTests.cpp` (`12/12 PASS`, `-std=c++14`), `RealMuModelRegistryTests.cpp` (`13/13 PASS`, `-std=c++17`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`, `-std=c++17`) — total `34/34`.

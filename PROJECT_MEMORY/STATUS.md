# Estado Atual do Projeto

- **Última atualização:** `2026-12-17`
- **Resumo:** **`TASK-083` (`v0.1.0-alpha.22`, PC)** e **`TASK-100` (`v0.1.0-alpha.23`, PC)** validadas ao vivo e **`DONE`**. No Android (`TASK-007`/`TASK-025`), diagnóstico do `logcat` (`pid 2239`) revelou crash `SIGSEGV 0x3b8` em `CCharSelMainWin::Create()` (`CharactersClient == NULL`) e gate `IsBootstrapReadyForOriginalGameClient()` bloqueado por exigir `config.ini`; ambos foram corrigidos (`CharSelMainWin.cpp`, `LegacyLoginUiRuntime.cpp`, `android_bootstrap.cpp`, `AndroidGameInit.cpp`) e recompilados no novo APK completo (`1.298.576.927` bytes, SHA-256 `c9851a99dc379d14cb5d62881cc88d3edff3cb78e4b81ad0e581a014d8b52dff`, `apksigner` v2 OK).
- **Tarefa ativa:** `TASK-007` + `TASK-025` (`IMPLEMENTED_PENDING_VALIDATION` — aguardando usuário iniciar a instância Android do MuMu Player em `127.0.0.1:16384` para `adb install -r` e validação ao vivo).
- **Último ponto de retomada:**
  - `Main.exe` (`7.527.936` bytes, SHA-256 `52da8e6f22b708a562de9c34e0f3d39b7dcee59d21d56f8583a045e9969c5f4f`, release `v0.1.0-alpha.23`) implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - APK completo novo (`I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk`, `1.298.576.927` bytes, SHA-256 `c9851a99dc379d14cb5d62881cc88d3edff3cb78e4b81ad0e581a014d8b52dff`, assinatura v2 verificada) pronto no host; `127.0.0.1:16384` recusou conexão ADB porque `MuMuNxMain` está aberto sem a VM Android ligada.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.052.814` bytes, manifesto com SHA-256 `52da8e6f...`).
- **Bloqueios:**
  - **Instalação/teste Android (`TASK-007`/`TASK-025`):** porta ADB `127.0.0.1:16384` offline (VM Android do MuMu desligada).
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Após o usuário iniciar a instância Android no MuMu, executar `adb connect 127.0.0.1:16384`, `adb reverse tcp:44405/45901`, `adb install -r` do novo APK e validar `logcat` + screenshot; em seguida escolher entre `TASK-038`, `TASK-034`, `TASK-035`, `TASK-084` ou `TASK-048`.

## Última Validação
- **Build Win32 & Testes Offline C++ (`MSBuild Main.vcxproj Global Release|Win32`, `/m:1`, `2026-12-17`):**
  - `TipTextColorTests.cpp`: `ALL PASSED (checks=17, failures=0)`.
  - `SkillScriptDecoderTests.cpp`: `22 passed, 0 failed`.
  - `LanguageAssetBootstrapTests.cpp`: `ALL PASSED (failures=0)` (`8/8`).
  - `MSBuild Main.vcxproj Global Release|Win32`: `MSBUILD_EXIT=0` (`6.42s`, `0 Erro(s)`), `Main.exe` `7.527.936` bytes (`SHA-256 52da8e6f22b708a562de9c34e0f3d39b7dcee59d21d56f8583a045e9969c5f4f`, `v0.1.0-alpha.23`).
  - Patcher `8088` reiniciado e validado (`/manifest.json`: `515` arquivos / `46.052.814` bytes, `Main.exe` `sha256=52da8e6f...`).
- **Build Android Full APK (`assembleDebug -NativeJobs 1 -GradleWorkers 1`, `2026-12-17`):**
  - `BUILD SUCCESSFUL in 6m 41s`, `apksigner.bat verify --verbose`: `Verified using v2 scheme (APK Signature Scheme v2): true`, `1.298.576.927` bytes, SHA-256 `c9851a99dc379d14cb5d62881cc88d3edff3cb78e4b81ad0e581a014d8b52dff` em `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk`.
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

# Estado Atual do Projeto

- **Última atualização:** `2026-12-18`
- **Resumo:** **`TASK-038`** (`DONE`, validada ao vivo pelo usuário em `2026-12-18`): alinhada a compatibilidade clássica (`Rapier`, 5 escudos compartilhados, `Small Wings of Satan`, correção do `Horn of Fenrir` para classes `7..15`), importador `tools/import_realmu_items.py` corrigido para emissão aditiva e importação de **58 novos equipamentos da Grow Lancer / Mirage Lancer** do `I:\RealMu` (`8` sets completos, `10` lanças e `8` escudos). As 3 correções pendentes do Android (`w_PetProcess.cpp`, `android_bootstrap.cpp`, `tools/build-android-apk-safe.ps1`) também foram salvas no commit `7058169a`.
- **Tarefa ativa:** `TASK-007` + `TASK-025` (`IMPLEMENTED_PENDING_VALIDATION` — aguardando recompilar APK com fix `w_PetProcess.cpp` / `android_bootstrap.cpp` e testar no emulador quando desejado) ou próxima tarefa do backlog (`TASK-042` validação ao vivo, `TASK-034`, `TASK-035`, `TASK-084`, `TASK-048`).
- **Último ponto de retomada:**
  - OpenMU recompilado em `Release` (`0 Error(s)`) e ativo via `tools/run-openmu.sh` (`44405` / `45901` / `5080`, zero erros no log).
  - Staging PC (`I:\MuGlok-Dev\run-pc-test`) atualizado com `Item_Eng.bmd` (`CRC=0x090CC0E9`), `RealMuModels.tsv` (`181` entradas), `RealMuClassReq.tsv` (`343` entradas) e patcher HTTP `127.0.0.1:8088` recarregado (`515` arquivos / `46.092.219` bytes, manifesto SHA-256 conferido).
  - `Main.exe` (`7.527.936` bytes, SHA-256 `52da8e6f22b708a562de9c34e0f3d39b7dcee59d21d56f8583a045e9969c5f4f`, `v0.1.0-alpha.23`) inalterado e em uso no staging (`TASK-038` usa tabelas dinâmicas em `Data\Local`).
  - Host Windows com `6,92 GB` de RAM livre após o usuário fechar o MuMu Player.
- **Bloqueios:**
  - **Validação Android (`TASK-007`/`TASK-025`):** emulador MuMu fechado no momento (sem bloqueio de RAM para recompilar o APK de dev/full quando o usuário quiser retomar).
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário escolher entre retomar Android (`TASK-007`/`TASK-025`, compilando o APK com `7058169a` aproveitando os `6,92 GB` livres no host) ou seguir no PC (`TASK-042` validação ao vivo das skills `#8`–`#16`, `TASK-034` piloto de mapa novo, `TASK-035` skills além do S6, `TASK-084` interface ou `TASK-048`).

## Última Validação
- **Auditoria & Testes OpenMU (`2026-12-18`, `TASK-038`):**
  - Verificação cruzada Python (`86` itens OpenMU de Grow Lancer × `Item_Eng.bmd` × `RealMuClassReq.tsv`): `Client/Server desyncs: []` (`100%` sincronizado).
  - `dotnet test ...Persistence.Initialization.Tests.csproj -m:1 -p:ci=true --filter "FullyQualifiedName~ExtendedClassesSkillsDataTest|FullyQualifiedName~SkillMasterStoreDataTest" -- RunConfiguration.MaxCpuCount=1`: **`Passed! - Failed: 0, Passed: 4, Skipped: 0, Total: 4`** (`15s`, seguido de `dotnet build-server shutdown`).
  - `dotnet build ...Startup.csproj -c Release -m:1 -p:ci=true`: **`0 Error(s)`** (`1m 33s` incremental após `CommonEnums.cs` restaurado, seguido de `dotnet build-server shutdown`).
  - OpenMU ativo (`44405`, `45901`, `5080`, `pid=91589`, zero erros de dados/itens; apenas 1 race isolada do `CastleSiegePlugIn` em memória no boot) e patcher `127.0.0.1:8088` verificado (`HTTP 200`, `515` arquivos / `46.092.219` bytes, hashes de `Item_Eng.bmd`, `RealMuModels.tsv` e `RealMuClassReq.tsv` batendo com o staging).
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

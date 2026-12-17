# Estado Atual do Projeto

- **Última atualização:** `2026-12-17`
- **Resumo:** **`TASK-044` / `TASK-045` / `TASK-046` / `TASK-047` (decodificador 88B de `Skill_eng.bmd`, correção do Agility Bug `PlaySpeed`, `CheckSkillDelay` Charisma apenas para Dark Lord, `v0.1.0-alpha.20`)** implementadas, testadas (`SkillScriptDecoderTests` `22/22 PASS`, `MSBUILD_EXIT=0`, smoke test 30s com `OpenSkillScript: Data\Local\Eng\Skill_Eng.bmd loaded 600/650 skills (record=88B, struct=80B)` e `Main Scene init success`) e publicadas, **aguardando validação de combate ao vivo pelo usuário** nas contas `eusou` (`lancer`, `runewiz`, `mama`), `herois` e `herois2`. `TASK-042` marcada `DONE` após validação de equipagem pelo usuário.
- **Tarefa ativa:** `TASK-044`..`TASK-047` + `TASK-043` (`IMPLEMENTED_PENDING_VALIDATION`). Próximas evoluções após validação: `TASK-038` (sets extras da Grow Lancer), `TASK-034` (mapa piloto pós-S6) ou validação GUI do launcher (`TASK-008` / `TASK-017`).
- **Último ponto de retomada:**
  - `Main.exe` (`7.526.912` bytes, SHA-256 `459cb02503aa9bf331d67aeda7d0c51be3e85148e76e88632a63fb845a899faa`, release `v0.1.0-alpha.20`) implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`, `OPENMU_ZERO_ERRORS`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.051.790` bytes, manifesto atualizado).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário testar ao vivo ataques, animações, projéteis, dano nos monstros e `Electric Spike` nas contas `eusou` (`lancer`, `runewiz`, `mama`), `herois` e `herois2`; após aprovação, encerrar `TASK-043`..`TASK-047` e seguir para `TASK-038` ou `TASK-034`.

## Última Validação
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

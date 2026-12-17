# Estado Atual do Projeto

- **Última atualização:** `2026-12-17`
- **Resumo:** **`TASK-082` (correção do loop infinito nas 9 skills de Rage Fighter `260`–`268` + suporte cliente a `Phoenix Shot` `270`, `v0.1.0-alpha.21`)** implementada, verificada (`SkillScriptDecoderTests` `22/22 PASS`, `MSBUILD_EXIT=0`, smoke test 30s `SMOKE_ALIVE_30S=True` com `OpenSkillScript: Data\Local\Eng\Skill_Eng.bmd loaded 600/650 skills (record=88B, struct=80B)`, `> Loading ok.` e `Success Receive Server List.`), implantada no staging/patcher `8088` e publicada em `v0.1.0-alpha.21`, **aguardando validação ao vivo pelo usuário** das 10 skills (`Killing Blow`, `Beast Uppercut`, `Chain Drive`, `Dark Side`, `Dragon Roar`, `Dragon Slasher`, `Ignore Defense`, `Increase Health`, `Increase Block` e `Phoenix Shot`).
- **Tarefa ativa:** `TASK-082` (`IMPLEMENTED_PENDING_VALIDATION`, junto com validação final de `TASK-043`–`TASK-047`). Próximas evoluções após validação: `TASK-038` (sets extras da Grow Lancer), `TASK-034` (mapa piloto pós-S6) ou validação GUI do launcher (`TASK-008` / `TASK-017`).
- **Último ponto de retomada:**
  - `Main.exe` (`7.527.424` bytes, SHA-256 `9b2603fa4ff17a4f1c6b59920b7112031ca3ba74c586d74295c1720af2d37f6e`, release `v0.1.0-alpha.21`) implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.052.302` bytes, manifesto com SHA-256 `9b2603fa...`).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário testar ao vivo as 9 skills de Rage Fighter corrigidas e `Phoenix Shot` (`270`), confirmando disparo único/sem loop infinito, dano nos monstros e ausência de regressão nas demais skills; após aprovação, encerrar `TASK-082` e `TASK-043`–`TASK-047`.

## Última Validação
- **Build Win32, Decoder Tests & Smoke test 30s (`MSBuild Main.vcxproj Global Release|Win32`, `/m:1`, `2026-12-17`):** `SkillScriptDecoderTests.cpp` **`22/22 PASS, 0 Failed`**, **`MSBUILD_EXIT=0`** (17s incremental), `Main.exe` `7.527.424` bytes (`SHA-256 9b2603fa4ff17a4f1c6b59920b7112031ca3ba74c586d74295c1720af2d37f6e`, `v0.1.0-alpha.21`), patcher `8088` atualizado (`515` arquivos / `46.052.302` bytes, manifesto verificado), `SMOKE_ALIVE_30S=True` (`PID=8508`), `MuError.log`: `> OpenSkillScript: Data\Local\Eng\Skill_Eng.bmd loaded 600/650 skills (record=88B, struct=80B)`, `> Loading ok.`, `> Login Scene init success.`, `Success Receive Server List.`.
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

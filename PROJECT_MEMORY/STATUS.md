# Estado Atual do Projeto

- **Última atualização:** `2026-12-15`
- **Resumo:** **`TASK-043` (animações, disparos, projéteis, VFX e requisitos de skills para as classes `#8`–`#16`, `v0.1.0-alpha.19`)** implementada, compilada, testada (`3/3` + `1/1` NUnit + OpenMU `0` erros + MSBuild + smoke test 12s) e publicada, **aguardando validação de combate ao vivo pelo usuário** nas contas `eusou` (`lancer`, `runewiz`), `herois` e `herois2`. `TASK-042` marcada `DONE` após validação ao vivo do usuário.
- **Tarefa ativa:** `TASK-043` (`IMPLEMENTED_PENDING_VALIDATION`). Próximas evoluções após validação: `TASK-038` (sets extras da Grow Lancer), `TASK-034` (mapa piloto pós-S6) ou validação GUI do launcher (`TASK-008` / `TASK-017`).
- **Último ponto de retomada:**
  - `Main.exe` (`7.526.400` bytes, SHA-256 `35521A00D1E8A9D4D3E3FC58A2B74C5E083F7BBE73A1264D64BD15AE2DFF61AE`, release `v0.1.0-alpha.19`) implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`, `OPENMU_ZERO_ERRORS`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.051.278` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário testar ao vivo ataques, animações, projéteis e VFX das skills nas classes `#8`–`#16` (`eusou`, `herois`, `herois2`) seguindo o checklist por classe; após aprovação, seguir para `TASK-038` ou `TASK-034`.
- **Diagnóstico registrado (2026-12-15):** causa raiz de nenhuma skill atacar/animar/dar dano = `Skill_eng.bmd` S6 (88B/registro, 57.204B conferido) lido como 80B — nova **`TASK-044` (P0)**, mais **`TASK-045`** (Agility Bug 32767 AGI/`PlaySpeed`) e **`TASK-046`** (Charisma em `CheckSkillDelay` fora do Dark Lord), com teste/build/deploy/release **`TASK-047`** (`v0.1.0-alpha.20`). Validação de combate da `TASK-042`/`TASK-043` fica bloqueada pela `TASK-044`.

## Última Validação
- **OpenMU NUnit (`2026-12-15`, single-worker `-m:1`, `MaxCpuCount=1`):**
  - `ExtendedClassesSkillsDataTest` + `SkillMasterStoreDataTest`: `Passed! - Failed: 0, Passed: 3, Skipped: 0, Total: 3`.
  - `SkillListTest.LeadershipRequirementSkippedForNonLordClassesAsync`: `Passed! - Failed: 0, Passed: 1, Skipped: 0, Total: 1`.
- **OpenMU Startup Release (`2026-12-15`, single-worker `-m:1`):** `0 Warning(s), 0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS`.
- **Build Win32 & Smoke test 12s (`MSBuild Main.vcxproj Global Release|Win32`, `/m:1`, `2026-12-15`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.526.400` bytes (`SHA-256 35521a00d1e8a9d4d3e3fc58a2b74c5e083f7bbe73a1264d64bd15ae2dff61ae`, `v0.1.0-alpha.19`), patcher `8088` recarregado (`515` arquivos / `46.051.278` bytes), `SMOKE_ALIVE_12S=True`.
- **OpenMU NUnit (`2026-12-15`, single-worker `-m:1`):** `SkillMasterStoreDataTest` (`1/1 PASS`, `0 Failed`, `--filter "FullyQualifiedName~SkillMasterStoreDataTest"`).
- **OpenMU Startup Release (`2026-12-15`, single-worker `-m:1`):** `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS` e `SKILL_MASTER_ZERO_OVERFLOW`.
- **C++ Unit Tests (`2026-12-15`, `-Wall -Wextra -Werror`):** `Class16ProtocolTests.cpp` (`12/12 PASS`, `-std=c++14`), `RealMuModelRegistryTests.cpp` (`13/13 PASS`, `-std=c++17`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`, `-std=c++17`) — total `34/34`.

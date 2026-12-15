# Estado Atual do Projeto

- **Última atualização:** `2026-12-15`
- **Resumo:** **`TASK-042` (skills completas + despacho de conjuração no cliente para todas as classes `#8`–`#16`, `v0.1.0-alpha.18`)** implementada, compilada, testada (`2/2` NUnit + OpenMU + MSBuild + smoke test 12s) e publicada, **aguardando validação visual/combate ao vivo pelo usuário** nas contas `eusou` (`lancer`, `runewiz`), `herois` e `herois2`.
- **Tarefa ativa:** `TASK-042` (`IMPLEMENTED_PENDING_VALIDATION`). Próximas evoluções após validação: `TASK-038` (sets extras da Grow Lancer), `TASK-034` (mapa piloto pós-S6) ou validação GUI do launcher (`TASK-008` / `TASK-017`).
- **Último ponto de retomada:**
  - `Main.exe` (`a77c585b`, `7.525.376` bytes, SHA-256 `5014DD6D2FC80FA6334E508A3C447095025365D5A69AE98A908A5092F119D0E9`, release `v0.1.0-alpha.18`) implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup `Main.exe.pre-alpha18.bak`) junto com `Data\Local\RealMuClassReq.tsv` (`269` entradas).
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`, `OPENMU_ZERO_ERRORS`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.050.254` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário testar ao vivo as skills nos personagens de **`herois`/`herois`**, **`herois2`/`herois2`** e **`eusou`** (`lancer`, `runewiz`) — tanto as skills iniciais quanto a compra/uso de orbs e scrolls novos no **Thompson (`231`)**; após aprovação, seguir para `TASK-038` ou `TASK-034`.

## Última Validação
- **OpenMU NUnit (`2026-12-15`, single-worker `-m:1`, `MaxCpuCount=1`):** `ExtendedClassesSkillsDataTest` + `SkillMasterStoreDataTest` (`Passed! - Failed: 0, Passed: 2, Skipped: 0, Total: 2`).
- **OpenMU Startup Release (`2026-12-15`, single-worker `-m:1`):** `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS` e `SKILL_MASTER_ZERO_OVERFLOW`.
- **Build Win32 & Smoke test 12s (`MSBuild Main.sln Release|x86`, `/m:1`, `2026-12-15`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.525.376` bytes (`a77c585b`, `v0.1.0-alpha.18`), patcher `8088` recarregado (`515` arquivos / `46.050.254` bytes), `SMOKE_ALIVE_12S=True`, `> First Load Files OK.`, `> Loading ok.`, `Success Receive Server List.`.
- **OpenMU NUnit (`2026-12-15`, single-worker `-m:1`):** `SkillMasterStoreDataTest` (`1/1 PASS`, `0 Failed`, `--filter "FullyQualifiedName~SkillMasterStoreDataTest"`).
- **OpenMU Startup Release (`2026-12-15`, single-worker `-m:1`):** `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS` e `SKILL_MASTER_ZERO_OVERFLOW`.
- **C++ Unit Tests (`2026-12-15`, `-Wall -Wextra -Werror`):** `Class16ProtocolTests.cpp` (`12/12 PASS`, `-std=c++14`), `RealMuModelRegistryTests.cpp` (`13/13 PASS`, `-std=c++17`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`, `-std=c++17`) — total `34/34`.

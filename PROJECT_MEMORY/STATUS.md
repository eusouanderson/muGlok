# Estado Atual do Projeto

- **Última atualização:** `2026-12-15`
- **Resumo:** **`TASK-041` (`16` classes completas, `v0.1.0-alpha.16`) validada ao vivo pelo usuário (`DONE`)**; corrigida a loja do NPC **Thompson / Skill Master (`231`)** em Lorencia `(124,136)` (`TASK-040`) para vender todas as skills aprendíveis do jogo na grade `8×15` sem armas/escudos bloqueando o espaço, e documentados os limites de hardware/anti-travamento do PC em `AGENTS.md` e nas skills do projeto.
- **Tarefa ativa:** `TASK-040` (`IMPLEMENTED_PENDING_VALIDATION`). Próximas evoluções após validação da loja: `TASK-042` (revisão completa de skills `#8`–`#16`), `TASK-038` (sets extras da Grow Lancer), `TASK-035`/`TASK-034` ou validação GUI do launcher (`TASK-008` / `TASK-017`).
- **Último ponto de retomada:**
  - `Main.exe` (`fcddb45c`, `7.524.864` bytes, SHA-256 `7F8F58A9AFA7159556878C61CB6FBFDB944E461F4DF0C1C5A3179E3815BFBB30`, release `v0.1.0-alpha.17`, fix `MODEL_ETC+30..36`) implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup `Main.exe.pre-alpha17.bak`) e validado via smoke test de 12s.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`, recompilado com fix do Skill Master) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.048.301` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário abrir o jogo (`I:\MuGlok-Dev\run-pc-test\Main.exe` ou `MuGlokLauncher.cmd`), falar com **Thompson / Skill Master (`231`)** em Lorencia `(124,136)` e confirmar todas as skills + pergaminhos RF visíveis; após aprovação, seguir para `TASK-042` (skills `#8`–`#16`).

## Última Validação
- **Build Win32 & Smoke test 12s (`MSBuild Main.sln Release|x86`, `/m:1`, `2026-12-15`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.524.864` bytes (`fcddb45c`, `v0.1.0-alpha.17`), patcher `8088` recarregado (`515` arquivos / `46.048.301` bytes), `SMOKE_ALIVE_12S=True`, `> First Load Files OK.`, `> Loading ok.`, `Success Receive Server List.`, zero erros de `rollofpaper`.
- **OpenMU NUnit (`2026-12-15`, single-worker `-m:1`):** `SkillMasterStoreDataTest` (`1/1 PASS`, `0 Failed`, `--filter "FullyQualifiedName~SkillMasterStoreDataTest"`).
- **OpenMU Startup Release (`2026-12-15`, single-worker `-m:1`):** `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS` e `SKILL_MASTER_ZERO_OVERFLOW`.
- **C++ Unit Tests (`2026-12-15`, `-Wall -Wextra -Werror`):** `Class16ProtocolTests.cpp` (`12/12 PASS`, `-std=c++14`), `RealMuModelRegistryTests.cpp` (`13/13 PASS`, `-std=c++17`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`, `-std=c++17`) — total `34/34`.

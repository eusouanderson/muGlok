# Estado Atual do Projeto

- **Última atualização:** `2026-12-15`
- **Resumo:** **Todas as 16 classes ativas (`MUGLOK_ACTIVE_CLASS_COUNT = 16`, #10 `Slayer` .. #16 `Crusader`)** (`TASK-041`, `v0.1.0-alpha.16`) + NPC **Skill Master** em Lorencia (`TASK-040`, `(124,136)` ao lado da Lumen) compilados, verificados em testes offline, OpenMU e smoke test, **aguardando validação visual ao vivo do usuário** nas contas `herois`/`herois` e `herois2`/`herois2`. `TASK-039` (Rune Wizard) concluída (`DONE`); revisão de skills `#8`–`#16` registrada em `TASK-042`.
- **Tarefa ativa:** `TASK-041` (`IMPLEMENTED_PENDING_VALIDATION`) e `TASK-040` (`IMPLEMENTED_PENDING_VALIDATION`). Próximas evoluções após validação: `TASK-042` (revisão completa de skills `#8`–`#16`), `TASK-038` (sets extras da Grow Lancer), `TASK-035`/`TASK-034` ou validação GUI do launcher (`TASK-008` / `TASK-017`).
- **Último ponto de retomada:**
  - `Main.exe` (`9f41e153`, `7.524.864` bytes, SHA-256 `36D189A3EE9A9E0C80284AC25AF68E038798980A071F91795836E8F880A48D66`, release `v0.1.0-alpha.16`) em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.048.301` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário validar ao vivo as contas vitrine **`herois`/`herois`** (`slayer`, `guncrush`, `whitewiz`, `lemuria`, `illusion`) e **`herois2`/`herois2`** (`alche`, `crusader` + 3 slots livres para criação Lv 1) além do NPC **Skill Master** em Lorencia (`(124,136)` dentro do bar); após aprovação, seguir para `TASK-042` (skills `#8`–`#16`) e `TASK-038`.

## Última Validação
- **C++ Unit Tests (`2026-12-15`, `-Wall -Wextra -Werror`):** `Class16ProtocolTests.cpp` (`12/12 PASS`, `-std=c++14`), `RealMuModelRegistryTests.cpp` (`13/13 PASS`, `-std=c++17`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`, `-std=c++17`) — total `34/34`.
- **OpenMU Startup Release (`2026-12-15`):** `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_ZERO_ERRORS`.
- **Build Win32 (`MSBuild Main.sln Release|x86`, sequencial `/m:1`, `2026-12-15`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.524.864` bytes, patcher `8088` recarregado (`515` arquivos / `46.048.301` bytes).
- **Smoke test `Main.exe` (12s, `2026-12-15`):** `SMOKE_ALIVE_12S=True`, `[ITEM-BMD] Loaded ... Kris=1x2, Bless=1x1`, `> Loading ok.`, `> Login Scene init success.`, `Success Receive Server List.`.

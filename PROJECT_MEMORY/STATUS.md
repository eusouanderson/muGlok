# Estado Atual do Projeto

- **Última atualização:** `2026-12-13`
- **Resumo:** Gameplay PC Season 6 validado ao vivo (`TASK-010`, `TASK-011`, `TASK-012`, `TASK-013`, `TASK-014` todas `DONE`) e servidor OpenMU Season 6 versionado no monorepo (`TASK-015` `DONE`, commit `b26bb1d9`). Launcher Electron (`launcher-pc/`) corrigido (configuração portátil `launcher.config.json` + fix de detecção de processo `Main.exe` em `GameClient.ts`), empacotado no Windows (`npm test` 19/19, `npm run lint` 0 erros, `npm run package` exit 0) e integrado ao cliente em `I:\MuGlok-Dev\run-pc-test\launcher\` com servidor HTTP real de catálogo/patcher SHA-256 (`tools/patch-server.js` em `http://127.0.0.1:8088`).
- **Tarefa ativa:** `TASK-017` — Resolução do MU pelo launcher: implementação completa e builds validados (launcher `30/30` + novo `Main.exe` no staging); falta validação GUI ao vivo (Opções → resolução → Save → Play). `TASK-008` continua pendente da mesma validação GUI.
- **Último ponto de retomada:**
  - `Main.exe` (`3bf2bba`, SHA-256 `37558E506B8F9C86F55DA92D167C5C15625C2BE99D13F782580C67ED79B35C4D`) validado ao vivo em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - `mu-launcher.exe` integrado em `I:\MuGlok-Dev\run-pc-test\launcher\` com `launcher.config.json` e atalho `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd`.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) e servidor HTTP de atualizações (`127.0.0.1:8088`, 497 arquivos / 43,6 MB).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário abrir `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd`, em **Opções** escolher resolução/modo (só cabem as do monitor), **Save**, **Play** e confirmar que o MU abre nesse tamanho; opcionalmente **Repair Client**. Ver `TASK-017`/`DEC-005`/`docs/CLIENT_RESOLUTION.md`.

## Última Validação
- **Resolução (`TASK-017`, 2026-12-13):** C++ `client-config` `6/6` (`g++ -std=c++17`, WSL); launcher `npm test` `30/30` + `lint` 0 erros + `tsc --noEmit` `exit 0` + `npm run package` `exit 0` (Windows, `--openssl-legacy-provider`); `Main.exe` MSBuild `exit 0` (`7.266.304` bytes, SHA-256 `b25c9e434926d367826576fd3d7c98691bf8430bcbf5ea7a98505966dd4c6f5d`) instalado em `I:\MuGlok-Dev\run-pc-test\`. Validação GUI ao vivo pendente.
- **Launcher (`launcher-pc/`):** `npm test` (`13/13` patcher + `6/6` server-directory = `19/19` PASS), `npm run lint` (`0` erros), `npm run package` (`exit 0`, `mu-launcher.exe` `137.068.544` bytes).
- **E2E Patcher & Catálogo HTTP (`http://127.0.0.1:8088` + TCP `44405`):** `LoadLauncherFeedUseCase` (`1` servidor, `2` notícias, `LATENCY_MS=0`) e `ApplyPatchUseCase` (`PATCH_OK=true`, `VERSION=0.2.0-s6`, `SKIPPED=497/497` arquivos verificados por SHA-256).
- **Gameplay PC (`3bf2bba`):** Login, seleção de servidor/personagem, HUD, inventário 3D, NPCs/lojas, Fenrir, `/move`, joias/clique direito, `ESC` e depósito/saque de Zen no Baú confirmados ao vivo pelo usuário.

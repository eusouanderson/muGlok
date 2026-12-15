# Handoff de Sessão — MuGlok

- **Data:** `2026-12-15`
- **Estado geral:** `TASK-041` (`DONE`). Corrigida a loja `8×15` do Thompson (`231`) no servidor e corrigida a invisibilidade dos 7 pergaminhos do Rage Fighter (`MODEL_ETC+30..36`, `fcddb45c`, `v0.1.0-alpha.17`) no cliente (`MSBUILD_EXIT=0`, `7.524.864` bytes, SHA-256 `7F8F58A9...`). Deploy no staging aguarda o fechamento do `Main.exe` aberto (`PID 4344`).
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6: portas `44405` (ConnectServer), `45901` (GameServer), `5080` (Admin Web).
  - Patch & Catalog HTTP Server (`I:\MuGlok-Dev\patch-server.js`): `http://127.0.0.1:8088`.
- **Próximos passos imediatos (escolher com o usuário):**
  1. Usuário fechar o `Main.exe` aberto (`PID 4344`) → copiar `Global Release\Main.exe` (`v0.1.0-alpha.17`) para `I:\MuGlok-Dev\run-pc-test\Main.exe`, recarregar `http://127.0.0.1:8088/reload` e validar os 7 pergaminhos RF visíveis na loja do Thompson (`231`).
  2. **`TASK-042`:** revisão e ajuste completo de todas as skills das classes `#8`–`#16` como etapa final.

# Handoff de Sessão — MuGlok

- **Data:** `2026-12-14`
- **Estado geral:** Suporte nativo a modelos **BMD v15 (`BMD\x0F`)** via **LEA-256 ECB** implementado (`d6f792ca`), compilado (`Main.exe` SHA-256 `7A525C2D...`, `v0.1.0-alpha.10`) e testado com modelos v15 reais (`*Male74.bmd`) no staging `I:\MuGlok-Dev\run-pc-test\` sem travamentos até o login (`TASK-032` aguardando confirmação visual in-game).
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6: portas `44405` (ConnectServer), `45901` (GameServer), `5080` (Admin Web).
  - Patch & Catalog HTTP Server (`tools/patch-server.js`): `http://127.0.0.1:8088` (`512` arquivos, manifesto recarregado com o novo `Main.exe`).
- **Backups desta etapa:**
  - `Main.exe` anterior: `I:\MuGlok-Dev\backups\Main-d6d63411.exe`
  - Modelos `*Male74.bmd` v12 anteriores: `I:\MuGlok-Dev\backups\bmd-v12-player74\`
- **Próximos passos imediatos:**
  1. Confirmar visualmente no cliente que os modelos v15 (`*Male74.bmd` e outros) renderizam corretamente em jogo para fechar `TASK-032` como `DONE`.
  2. Executar `TASK-033`: criar script importador Python em `tools/` para ler registros de 708 bytes (`FC CF AB`) de `I:\RealMu\Data\Local\item.bmd`, gerar entradas compatíveis no OpenMU + `Item_eng.bmd` (84B) e copiar automaticamente os `.bmd`/`.ozj`/`.ozt` para o staging.
  3. Validar GUI do launcher + resolução em `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd` (`TASK-008` / `TASK-017`).

# Handoff de Sessão — MuGlok

- **Data:** `2026-12-14`
- **Estado geral:** Suporte nativo **BMD v15 (LEA-256 ECB)** implementado (`d6f792ca`) e carregamento dos modelos de inventário de Rage Fighter corrigido (`49fbacb0c` — armaduras, garras, capas e `ArmorMale74_inven`). Build `Main.exe` (`v0.1.0-alpha.11`, SHA-256 `6B54E36A...`) no staging `I:\MuGlok-Dev\run-pc-test\Main.exe` e OpenMU reiniciado com `mama` (`eusou`/`eusou2026`) carregando itens v15 no corpo e no inventário.
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6: portas `44405` (ConnectServer), `45901` (GameServer), `5080` (Admin Web).
  - Patch & Catalog HTTP Server (`tools/patch-server.js`): `http://127.0.0.1:8088` (`512` arquivos).
- **Backups desta etapa:**
  - `Main.exe` anteriores: `I:\MuGlok-Dev\backups\Main-d6d63411.exe`, `Main-7a525c2d.exe`
  - Modelos v12: `I:\MuGlok-Dev\backups\bmd-v12-player74\`, `bmd-v12-player62-74inven\`
- **Próximos passos imediatos:**
  1. Usuário validar visualmente na conta `eusou` / `eusou2026` que armadura, garras, capa e sets BMD v15 (`#73` e `#61`) aparecem no personagem e no inventário, encerrando `TASK-032`.
  2. Executar `TASK-033` (script importador Python de `I:\RealMu\Data\Local\item.bmd` 708B → OpenMU + `Item_eng.bmd` 84B + staging) para importar novos sets/itens v15.
  3. Validar GUI do launcher + resolução em `I:\MuGlok-Dev\run-pc-test\MuGlokLauncher.cmd` (`TASK-008` / `TASK-017`).

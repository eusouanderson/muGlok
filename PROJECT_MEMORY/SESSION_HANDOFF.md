# Handoff de Sessão — MuGlok

- **Data:** `2026-12-18`
- **Estado geral:** **`TASK-034`** (**Swamp of Darkness**) concluída como **`DONE`**, e **`TASK-103`** (**Fase 1 de mapas faltantes**: `7` mapas nativos do staging + `4` warps Season 6) implementada e publicada na release **`v0.1.0-alpha.26`**, aguardando validação ao vivo pelo usuário:
  - PC (`I:\MuGlok-Dev\run-pc-test`): `Main.exe` (`7.530.496` bytes, SHA-256 `01f13b7f...`, `v0.1.0-alpha.26`), `Item_Eng.bmd` (`CRC=0x090CC0E9`), `RealMuModels.tsv` (`181` entradas), `RealMuClassReq.tsv` (`343` entradas).
  - Host Windows com ~`7,1 GB` de RAM livre (MuMu Player fechado pelo usuário).
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6 (`tools/run-openmu.sh`, `pid=129930`): portas `44405` (ConnectServer), `45901` (GameServer), `5080` (Admin Panel).
  - Patch & Catalog HTTP Server (`I:\MuGlok-Dev\patch-server.js`): `http://127.0.0.1:8088` (`515` arquivos / `46.058.427` bytes, manifesto sincronizado com `Main.exe` `01f13b7f...`).
- **Próximos passos imediatos (escolher com o usuário):**
  1. **Validar `TASK-103` ao vivo no PC (`v0.1.0-alpha.26`):** testar `/move Uruk_Coast`, `Acheron_Sanctuary`, `Event_Square`, `Acheron`, `Debenter`, `Ferea`, `Custom_Arena`, além de `LorenDeep`, `Crywolf`, `Loren_Market`, `Barracks`.
  2. **Fase 2 de mapas (`TASK-102`):** implementar decifrador `ModulusCryptor` (`ATT\x01`/`MAP\x01`/`OBJ`) para trazer os ~38 mapas Season 7–19 do `I:\RealMu\Data\World92..147`.
  3. **Corrigir `/move` + tecla `M` (`TASK-101`)** ou **Retomar Android (`TASK-007` + `TASK-025`)** com build do APK contendo `7058169a`.

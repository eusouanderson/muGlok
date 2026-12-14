# Handoff de Sessão — MuGlok

- **Data:** `2026-12-14`
- **Estado geral:** `TASK-037` (**Grow Lancer / Mirage Lancer**, `v0.1.0-alpha.14`) validada ao vivo pelo usuário e concluída (**DONE**). Registrada `TASK-038` (`TODO`) para ajustar os sets aceitos pela Grow Lancer futuramente.
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6: portas `44405` (ConnectServer), `45901` (GameServer), `5080` (Admin Web).
  - Patch & Catalog HTTP Server (`tools/patch-server.js`): `http://127.0.0.1:8088` (`515` arquivos / `46.038.606` bytes).
- **Próximos passos imediatos (escolher com o usuário):**
  1. **Nível 2 (Infraestrutura para 16 classes):** estender o protocolo de classe (5 bits → 8 bits em OpenMU + cliente C++), `RequireClass[16]` e layout da tela de criação para comportar as 9 classes restantes (`Rune Wizard`, `Slayer`, `Gun Crusher`, `White Wizard`, `Lemuria`, `Illusion Knight`, `Alchemist`, `Crusader`).
  2. **`TASK-038` / `TASK-033` em lote:** ajustar sets aceitos pela Grow Lancer e importar mais sets/armas do `RealMu`.
  3. **`TASK-035` (Skills pós-S6) / `TASK-034` (Mapa piloto pós-S6)** ou **`TASK-008` / `TASK-017`** (validação GUI do launcher e resolução).

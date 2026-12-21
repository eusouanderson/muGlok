# Handoff de Sessão — MuGlok

- **Data:** `2026-12-21`
- **Estado geral:** **`TASK-101`** (`v0.1.0-alpha.28`), **`TASK-158`** (`v0.1.0-alpha.27`) e **`TASK-103`** (`v0.1.0-alpha.26`) concluídas como **`DONE`** após validação ao vivo do usuário.
  - PC (`I:\MuGlok-Dev\run-pc-test`): `Main.exe` (`7.531.008` bytes, SHA-256 `e53b6f71f6af9a12a3121c81fa82f764fc78bfff5f1dbb3506997ab62a1e7ddc`), backup do `alpha.27` em `I:\MuGlok-Dev\backups\main-exe-20261219\Main.exe.alpha27`; `movereq.bmd`/`movereq_eng.bmd`/`movereq_por.bmd`/`movereq_spn.bmd` todos com `689e05e4...` (originais em `I:\MuGlok-Dev\backups\movereq-20261218\`).
  - Checkout Windows `I:\MuGlok-Dev\mu-glok` sincronizado com as fontes alteradas (`NewUIHotKey.cpp`, `ZzzInterface.cpp`, `Platform/MapNameTokenMatch.h`, teste `MapNameTokenMatchTests.cpp`).
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6 (`44405`/`45901`/`5080`): **parado** após reinício em `2026-12-21` (subir com `tools/run-openmu.sh` quando for testar).
  - Patch & Catalog HTTP Server (`127.0.0.1:8088`): **parado** após reinício em `2026-12-21` (subir com `tools/patch-server.js` quando for testar).
- **Próximos passos imediatos (escolher com o usuário):**
  1. **`TASK-105` (P0):** corrigir bug ao vender item Excellent +15 no NPC (1ª venda funciona, próximas bugam — risco de duplicação/dessincronia).
  2. **`TASK-104` (P1):** diagnosticar os 15 warps cuja cena de destino cai na tela de login (`KanturuRuins1/2/3`, `KanturuRelics`, `Elveland 1/2/3`, `PeaceSwamp`, `Ferea`, `Vulcanus`, `LorenMarket`, `LaCleon`, `Uruk_Coast`, `Acheron_Sanctuary`, `Event_Square`) — bloqueia validação final da `TASK-106`.
  3. **`TASK-157` (P1):** aumentar XP e densificar spawns nos mapas de farm (definir taxa global e multiplicador com o usuário).
  4. **Fase 2 de mapas (`TASK-102`)** ou **Android (`TASK-007` + `TASK-025`)**.

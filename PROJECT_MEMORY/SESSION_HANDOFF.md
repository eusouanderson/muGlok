# Handoff de Sessão — MuGlok

- **Data:** `2026-12-19`
- **Estado geral:** **`TASK-101`** (**`/move` intermitente + tecla `M`**) implementada e publicada em **`v0.1.0-alpha.28`** (`9071c50a`), aguardando validação ao vivo do usuário. `TASK-158` (`Ataque Automático`, `v0.1.0-alpha.27`) e `TASK-103` (`7` mapas nativos + `4` warps S6, `v0.1.0-alpha.26`) também seguem `IMPLEMENTED_PENDING_VALIDATION`.
  - PC (`I:\MuGlok-Dev\run-pc-test`): `Main.exe` (`7.531.008` bytes, SHA-256 `e53b6f71f6af9a12a3121c81fa82f764fc78bfff5f1dbb3506997ab62a1e7ddc`), backup do `alpha.27` em `I:\MuGlok-Dev\backups\main-exe-20261219\Main.exe.alpha27`; `movereq.bmd`/`movereq_eng.bmd`/`movereq_por.bmd`/`movereq_spn.bmd` todos com `689e05e4...` (originais em `I:\MuGlok-Dev\backups\movereq-20261218\`).
  - Checkout Windows `I:\MuGlok-Dev\mu-glok` sincronizado com as fontes alteradas (`NewUIHotKey.cpp`, `ZzzInterface.cpp`, `Platform/MapNameTokenMatch.h`, teste `MapNameTokenMatchTests.cpp`).
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6 (`tools/run-openmu.sh`, `pid=7921` rodando desde `13:10` de `2026-12-19`): portas `44405` (ConnectServer), `45901` (GameServer), `5080` (Admin Panel). Log em `server-openmu/src/Startup/logs/log20261219.txt`.
  - Patch & Catalog HTTP Server (`tools/patch-server.js` via node Windows `C:\Users\Administrador\AppData\Local\node-v20\node.exe` + `setsid`, PID `6068`): `http://127.0.0.1:8088` (`515` arquivos / `46.058.267` bytes, manifesto recarregado com `Main.exe` `e53b6f71...` e os 4 `movereq*` `689e05e4...`).
- **O que mudou nesta sessão (`TASK-101`):**
  - `movereq_por.bmd`/`movereq_spn.bmd` do staging substituídos pelos `50` registros alinhados à WarpList (`689e05e4...`).
  - `client-crossplatform/source/NewUIHotKey.cpp`: reativado `Toggle(INTERFACE_MOVEMAP)` no bloco principal e no bloco `eBuff_DuelWatch`.
  - `client-crossplatform/source/ZzzInterface.cpp` + `Platform/MapNameTokenMatch.h`: `IsIllegalMovementByUsingMsg` casa nome do mapa por token exato (evita bloquear `/move Atlans2`/`Atlans3` como `Atlans`); `MapNameTokenMatchTests.cpp` novo (`19/19 PASS`).
- **Próximos passos imediatos (escolher com o usuário):**
  1. **Validar `TASK-101` ao vivo (`v0.1.0-alpha.28`):** `M` abre/fecha a janela de mapas; clicar nas linhas (incl. `LorenMarket`, `Ferea`, `Uruk_Coast`, `Acheron_Sanctuary`, `Event_Square`, `Acheron`, `Debenter`, `Custom_Arena`, `Swamp_of_Darkness`); `/move <mapa>` determinístico; com helper equipado `/move Atlans2`/`Atlans3` passa e `/move Atlans` continua bloqueado; trocar idioma (`Por`/`Spn`) e repetir.
  2. **`TASK-104` (P1):** diagnosticar warps cuja cena de destino cai na tela de login (15 mapas; inclui `LorenMarket`, `Ferea`, `Uruk_Coast` etc.) — bloqueia a validação visual final da `TASK-106`/`TASK-101`.
  3. **Validar `TASK-158`** (marcar Ataque Automático → ataque sustentado → relogar); se não sustentar, executar passo 3 (instrumentar `Attacking`/`SelectedCharacter`/`MouseLButtonPush`).
  4. **Fase 2 de mapas (`TASK-102`)** ou **Android (`TASK-007` + `TASK-025`)**.

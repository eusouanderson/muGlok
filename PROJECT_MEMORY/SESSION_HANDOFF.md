# Handoff de Sessão — MuGlok

- **Data:** `2026-12-30`
- **Estado geral:** **Pacote `v0.1.0-alpha.47`** (`TASK-251` MCP NPC Builder ao vivo + PostgreSQL, `TASK-252` badge `Mapa (X, Y)` discreto, `TASK-253` fix poções `Q/W/E/R`) concluído, testado E2E e pronto!
  - **OpenMU Live Daemon:** rodando em **PostgreSQL 17 persistente** (PG `5433`, Admin + MCP local `127.0.0.1:5080`, Registro público `0.0.0.0:5081`, Connect `44405`, Game `45901`).
  - **MCP Server:** `tools/muglok-npc-mcp/server.py` (`LIVE_MCP_E2E=PASS`, 6 tools, zero deps externas).
  - **PC (`Main.exe`):** `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.859.200` B, SHA-256 `0fcf7ee599b631f4258f47ed73b4487bb432166330505efb050542de674aa2cd`).
  - **Android Full APK (`arm64-v8a`, LAN):** `I:\MuGlok-Dev\releases\MuGlok-android-debug.apk` (`1.335.431.089` B, SHA-256 `9a5512950094ec058f9e8c300d211ff298a215e1dca70abff989ed26e8f60bc0`, v2 signed).
- **Pendente validação ao vivo (não `DONE`):** `TASK-252`, `TASK-253`, `TASK-249`..`TASK-240`.
- **Próximo passo:** Usuário testar o badge `Mapa (X, Y)` e poções `Q/W/E/R` no PC e no celular, e começar a posicionar NPCs via `tools/muglok-npc-mcp`.

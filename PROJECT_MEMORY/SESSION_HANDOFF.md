# Handoff de Sessão — MuGlok

- **Data:** `2026-12-30`
- **Estado geral:** **`TASK-260`** (6 NPCs Ancient Full 1-Zen em Lorencia `141,135`..`151,135`, 38 sets / 157 itens / 942 links Excellent) implantada ao vivo no OpenMU + **Pacote `v0.1.0-alpha.47`** (`TASK-251` MCP NPC Builder ao vivo + PostgreSQL, `TASK-252` badge `Mapa (X, Y)` discreto, `TASK-253` fix poções `Q/W/E/R`).
  - **OpenMU Live Daemon:** rodando em **PostgreSQL 17 persistente** (PG `5433`, Admin + MCP local `127.0.0.1:5080`, Registro público `0.0.0.0:5081`, Connect `44405`, Game `45901`). `TASK-260` validada após restart (`CLEAN_LOG=NO_MATCHES`, `PUBLIC_5081_ANCIENT_{POST,DELETE}=404`).
  - **MCP Servers:**
    - `tools/muglok-npc-mcp/server.py` (8 tools, incluindo `create_ancient_test_shops` e `delete_ancient_test_shops`, `6/6 OK`).
    - `tools/muglok-character-mcp/server.py` (9 tools para listar contas/personagens, editar atributos/level infinito/zen/mapa/classe/GM/PK/Árvore do Legado/renomear, add/remove itens e desconectar conta, `5/5 OK`, `LIVE_CHAR_MCP_E2E=PASS`).
  - **PC (`Main.exe`):** `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.859.200` B, SHA-256 `0fcf7ee599b631f4258f47ed73b4487bb432166330505efb050542de674aa2cd`).
  - **Android Full APK (`arm64-v8a`, LAN):** `I:\MuGlok-Dev\releases\MuGlok-android-debug.apk` (`1.335.431.089` B, SHA-256 `9a5512950094ec058f9e8c300d211ff298a215e1dca70abff989ed26e8f60bc0`, v2 signed).
- **Pendente validação ao vivo (não `DONE`):** `TASK-260` (compra in-game por 1 Zen), `TASK-252`, `TASK-253`, `TASK-249`..`TASK-240`.
- **Próximo passo:** Usuário testar as 6 lojas Ancient Full em Lorencia (`141,135`..`151,135`), badge `Mapa (X, Y)` e poções `Q/W/E/R` no PC/celular. Para remover as lojas após os testes: `DELETE http://127.0.0.1:5080/api/local/npcs/ancient-test-shops` ou tool MCP `delete_ancient_test_shops`.

# Handoff de Sessão — MuGlok

- **Data:** `2026-12-29`
- **Estado geral:** **Pacote `v0.1.0-alpha.46`** (`TASK-245`..`TASK-249`: PostgreSQL 17 persistente + migration `LegacyTreeState` + save imediato Baú/Joias/Árvore + API `5081` isolada + botão `Criar Conta` PC & Android) concluído, testado E2E e pronto para validação ao vivo!
  - **OpenMU Live Daemon:** rodando em **PostgreSQL 17 persistente** (porta PG `5433`, Admin `127.0.0.1:5080`, Registro `0.0.0.0:5081`, Connect `44405`, Game `45901`).
  - **PC (`Main.exe`):** `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.858.176` B, SHA-256 `829c7b6d8ae40100c7b6dde466ef57ff5e690092876e3530fa49638a1615663b`).
  - **Android Full APK (`arm64-v8a`, LAN):** `I:\MuGlok-Dev\releases\MuGlok-android-debug.apk` (`1.335.430.851` B, SHA-256 `ea716227a2491c8121c189ec1b1132723a896e5b76ce395e75025992b50b12a3`).
  - **Testes:** `CompiledModel+LegacyTree+ShadowClone` `49/49`, `PersistenceHardening` `4/4`, `PublicAccountRegistration` `18/18`, `AccountRegistrationClient` `16/16`, `MobilePreGameLayout` `1430/1430`, `MobileInventoryTouchPolicy` `25/25`, `InfiniteLevelStore` `4/4`, `SMOKE_E2E=PASS`.
- **Pendente validação ao vivo (não `DONE`):** `TASK-249` (fluxo `Criar Conta` no PC e celular), `TASK-244`..`TASK-240`.
- **Opcional backlog:** `TASK-250` (`Criar Conta` no `launcher-pc`).
- **Próximo passo:** Usuário testar `Criar Conta` no PC (`I:\MuGlok-Dev\run-pc-test\Main.exe`) e no celular (após liberar porta `5081` no Firewall/portproxy Windows, se ainda não liberada), criar personagem, guardar item no baú e reiniciar o OpenMU para confirmar persistência ao vivo.

# Handoff de Sessão — MuGlok

- **Data:** `2026-12-23`
- **Estado geral:** **APK `v0.1.0-alpha.35` compilado, assinado e publicado no GitHub** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.35) — **`TASK-199`** (Enter/Done fecha teclado para revelar botão de login) e **`TASK-200`** (toque em NPCs com `CreateScreenVector`/`SelectObjects` no próprio frame + fallback 2D `34pt`). Login e visual `alpha.34` aprovados ao vivo no celular físico.
  - **APK Full LAN (`v0.1.0-alpha.35`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.35-arm64-v8a-debug.apk` (`1.335.307.369` B, `SHA-256 1f254f18a19d82418018b865d0f60e09ef7a7746119b771139ee221188a2d94d`, `apksigner` v2 OK, `192.168.0.7` no APK / `127.0.0.1` no checkout).
  - **PC (`Main.exe`):** `MSBUILD_EXIT=0` (`9.7s`, `7.531.520` B, `SHA-256 0cd2f3d774f97bf550af964cad9a769193ebf33a54961ad749196d1debd55bf1`, zero regressão desktop).
  - **OpenMU:** reiniciado em background (`/tmp/openmu-live.log`).
- **Pendente no celular físico (não `DONE`):** validar `TASK-199` (Enter/Done fecha teclado sem cobrir `Connect`), `TASK-200` (tocar em NPCs em Lorencia/outros mapas abre loja/baú/Chaos Machine), inventário/armadura (`TASK-193`) e controles em jogo (Etapas A–F).
- **Próximo passo:** Usuário baixar/instalar `v0.1.0-alpha.35` no celular físico e confirmar Enter + NPCs.

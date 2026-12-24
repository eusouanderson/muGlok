# Handoff de Sessão — MuGlok

- **Data:** `2026-12-23`
- **Estado geral:** **APK `v0.1.0-alpha.34` compilado, assinado e publicado no GitHub** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.34) — corrige toques ignorados nas 6 telas pré-jogo (`UpdateWhileShow`) e oculta a luva desktop no login/seleção de personagem (`ZzzScene.cpp:602-605`).
  - **APK Full LAN (`v0.1.0-alpha.34`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.34-arm64-v8a-debug.apk` (`1.335.306.819` B, `SHA-256 2d6406a3a335739439b0f81033513915a5faca75096067d6c2966d322dc6cdc3`, `apksigner` v2 OK, `192.168.0.7` no APK / `127.0.0.1` no checkout).
  - **PC (`Main.exe`):** `MSBUILD_EXIT=0` (`11.4s`, `7.531.520` B, `SHA-256 a6526a408469b455ab67eab0ed08e9bbf6fd7c2a3fb9c09a9a3d65179da83b9d`, zero regressão desktop).
  - **OpenMU:** reiniciado em background (`/tmp/openmu-live.log`).
- **Pendente no celular físico (não `DONE`):** validar toque na seleção de servidor → abertura do login, digitação de letras+números+símbolos+backspace (`TASK-197`), ausência de luva desktop no login/personagem, botões `Menu`/`Credit`/`Create`/`Connect`/`Delete`/modais (`TASK-198`), inventário/armadura (`TASK-193`) e controles em jogo (Etapas A–F).
- **Próximo passo:** Usuário baixar/instalar `v0.1.0-alpha.34` no celular físico e confirmar se os toques, login e teclado funcionam.

# Handoff de Sessão — MuGlok

- **Data:** `2026-12-26`
- **Estado geral:** **APK `v0.1.0-alpha.36` compilado, assinado e publicado no GitHub** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.36) — **`TASK-201`** (correção da projeção inversa `R_z(-CameraAngle[2])` do joystick, parada ao soltar/deadzone, `TargetX`/`TargetY`, preservação de `floating_anchor` e renderização circular) e **`TASK-202`** (6 temas de cor + painel in-game **PERSONALIZAR HUD** para tamanho, opacidade, cor e modo fixo/flutuante do joystick, persistido em `mobile_hud_prefs.ini`).
  - **APK Full LAN (`v0.1.0-alpha.36`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.36-arm64-v8a-debug.apk` (`1.335.312.815` B, `SHA-256 152359f61415cde26bce49e47cd8d3a5156be1330eb83d6cd754bef6df88e8f8`, `apksigner` v2 OK, `192.168.0.7` no APK / `127.0.0.1` no checkout, `SO_CRC 0xd028f0d7`).
  - **PC (`Main.exe`):** `MSBUILD_EXIT=0` (`50.6s`, `7.531.520` B, `SHA-256 7bc26a27ad70a0c333656afbcf99ef17ca3115bda41d279f42712e1a94f4dc0e`, zero regressão desktop).
  - **OpenMU:** iniciado em background (`/tmp/openmu-live.log`); `portproxy` Windows `44405`/`45901` → WSL `172.26.123.92` conferido.
- **Pendente no celular físico (não `DONE`):** validar `TASK-201` (direção correta cima/baixo/esquerda/direita do joystick, parada ao soltar e formato circular), `TASK-202` (`MENU` → `HUD` → testar tamanho, opacidade, 6 cores, `JOY: FIXO/FLUT` e persistência após reabrir o app), além de `TASK-199` (Enter fecha teclado), `TASK-200` (toque em NPCs) e `TASK-193` (inventário/armadura).
- **Próximo passo:** Usuário baixar/instalar `v0.1.0-alpha.36` no celular físico e confirmar joystick + personalização HUD.

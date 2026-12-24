# Handoff de Sessão — MuGlok

- **Data:** `2026-12-23`
- **Estado geral:** **APK `v0.1.0-alpha.33` compilado, assinado e em publicação no GitHub** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.33) com **`TASK-197`** (fix IME letras+números+símbolos+backspace) e **`TASK-198`** (redesign AAA **Obsidian & Antique Gold** + botões táteis grandes nas 7 telas pré-jogo Android).
  - **APK Full LAN (`v0.1.0-alpha.33`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.33-arm64-v8a-debug.apk` (`1.335.306.003` B, `SHA-256 22b2bda27ec3892d70faa7507c890608257e2f9124285f8791821939134d7d02`, `.so` `14.354.912` B `CRC 0x240e6dbd`, `classes.dex`+`classes2.dex`, `4` símbolos `nativeOnIme*` verificados, `apksigner` v2 OK, `192.168.0.7` no APK / `127.0.0.1` no checkout).
  - **PC (`Main.exe`):** `MSBUILD_EXIT=0` (`42.4s`, `7.531.520` B, `SHA-256 0f5ab09460b9b110c1326594a2df79673ff4024fe508535ca520dd4aa1ff9c31`, zero regressão desktop).
  - **OpenMU:** iniciado em background (`/tmp/openmu-live.log`); MuMu Player estava fechado no momento (`MUMU_NOT_CONNECTED`).
- **Pendente no celular físico (não `DONE`):** validar `TASK-197` (digitar letras minúsculas/maiúsculas, números, símbolos e backspace em login/senha/chat), `TASK-198` (visual Obsidian & Gold e tamanho dos botões em `ServerSelWin`, `LoginWin`, `LoginMainWin`, `CharSelMainWin`, `CharMakeWin`, `SysMenuWin`, `MsgWin`), `TASK-193` (inventário/armadura/HUDs) e controles em jogo (Etapas A–F).
- **Próximo passo:** Usuário baixar/instalar `v0.1.0-alpha.33` no celular físico e reportar o resultado.

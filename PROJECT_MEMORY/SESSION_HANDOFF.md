# Handoff de Sessão — MuGlok

- **Data:** `2026-12-23`
- **Estado geral:** **APK `v0.1.0-alpha.32` compilado, assinado, instalado no MuMu Player e em publicação no GitHub** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.32) — correção do painel branco sólido no login Android (`LoginWin.cpp`) e overlay HUD mobile (`MobileHudOverlay.cpp`) + fontes legíveis nos inputs (`UIControls.cpp`).
  - **APK Full LAN (`v0.1.0-alpha.32`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.32-arm64-v8a-debug.apk` (`1.335.289.103` B, `SHA-256 06ab59c6c33a899c752a8c641f6e831f811cad5939e2e5daa0f7c94c6f451458`, `.so` `14.318.104` B `CRC 0x4bf8fb64`, `apksigner` v2 OK, `192.168.0.7` no APK / `127.0.0.1` no checkout).
  - **MuMu Player (`127.0.0.1:16384`):** `INSTALL_EXIT=0` (`31.3s`), `adb reverse` `44405`/`45901` ativo; OpenMU PID `75472` online (`44405`/`45901`/`5080`).
  - **PC (`Main.exe`):** intacto (nenhuma linha fora de `#if defined(__ANDROID__)` foi alterada em `LoginWin.cpp`/`UIControls.cpp`).
- **Validação parcial registrada:** no celular físico, lista de servidores carregou via Wi-Fi local (`TASK-194` parcial). Usuário aprovou commit e publicação da `v0.1.0-alpha.32` após instalação no MuMu.
- **Pendente no celular físico (não `DONE`):** validar `TASK-195` (teclado IME/digitação/backspace/OK), `TASK-196` (painel escuro do login, inputs legíveis, botões `Connect`/`Exit`), `TASK-193` (inventário/armadura/HUDs e `MENU`/`CHAT` no topo esquerdo) e controles/HUD em jogo (Etapas A–F).
- **Próximo passo:** Usuário baixar/instalar `v0.1.0-alpha.32` no celular físico e reportar o resultado da validação completa.

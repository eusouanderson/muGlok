# Handoff de Sessão — MuGlok

- **Data:** `2026-12-17`
- **Estado geral:** **`TASK-083` (`v0.1.0-alpha.22`, PC)** e **`TASK-025`/`TASK-007` (APK Android)** implementadas e compiladas, aguardando validação ao vivo do usuário:
  - PC (`Main.exe` `7.528.960` bytes, SHA-256 `7f155f96f3d266d35675a0ada67782265c74f513363c7a7a4be4370959983ce7` em `I:\MuGlok-Dev\run-pc-test\Main.exe`): corrigidos `Crusader`/`Mage_Lemuria` + câmera das classes `#8`–`#16` em `CharMakeWin.cpp`, pacotes `ReceiveLevelUp`/`ReceiveAddPoint` (OpenMU `WORD` LE para HUD `C`) em `WSclient.cpp` e colisão central de Lorencia (`Data\World1` isolado em staging com `center_ring_diffs = 0`).
  - Android (`I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk`, `1.325.401.195` bytes, SHA-256 `26ad2fa297667b21bbab8b2ae20cd8ab84a45e0fa8298c9cad5c12335b9f80e0`, assinatura v2): corrigido bootstrap de idioma `Npcname(<lang>).txt`, `mu_android_fopen` case-insensitive, extração persistente do manifest e `APP_CMD_WINDOW_RESIZED`; instalado no MuMu Player (`127.0.0.1:16384`) com `adb reverse tcp:44405/45901` (emulador desconectou antes da captura visual).
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6 (`task-6048`): portas `44405` (ConnectServer), `45901` (GameServer), `5080` (Admin Web).
  - Patch & Catalog HTTP Server (`task-6637`, `I:\MuGlok-Dev\patch-server.js`): `http://127.0.0.1:8088` (`515` arquivos / `46.053.838` bytes, `Main.exe` SHA-256 `7f155f96f3d266d35675a0ada67782265c74f513363c7a7a4be4370959983ce7`).
- **Próximos passos imediatos:**
  1. Validar ao vivo os 4 ajustes da `TASK-083` no cliente PC (`Crusader`, `Mage`, proximidade `#8`–`#16`, pontos no HUD `C`, Lorencia sem teleport).
  2. Reabrir o MuMu Player, confirmar `adb reverse` (`44405`/`45901`) se necessário e validar visualmente o novo APK já instalado (`TASK-025`/`TASK-007`).
  3. Definir com o usuário a frente seguinte (`TASK-038`, `TASK-034`, `TASK-035` ou `TASK-048`).

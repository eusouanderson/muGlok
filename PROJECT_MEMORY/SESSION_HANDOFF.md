# Handoff de Sessão — MuGlok

- **Data:** `2026-12-21`
- **Estado geral:** Novo APK Android completo (`TASK-007` + `TASK-025`) compilado, verificado (`apksigner` OK) e pronto em `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.330.734.363` bytes, SHA-256 `ffe4607b6103168dca663e4791d68ad44fff2b62f3db48bf6f64e3c9e1e62f10`), incluindo todas as correções LP64, toque/teclado/`CUITextInputBox`, `GetAsyncKeyState`, `SEASON3B::MouseY`, overrides de servidor e socket não-bloqueante. Skill de build adaptativo + economia de tokens otimizada (`DEC-007`, commit `ce58cfb9`) e espelhada em `I:\MuGlok-Dev\mu-glok\`.
  - PC (`I:\MuGlok-Dev\run-pc-test`): `Main.exe` (`7.531.008` bytes, SHA-256 `e53b6f71f6af9a12a3121c81fa82f764fc78bfff5f1dbb3506997ab62a1e7ddc`), backup do `alpha.27` em `I:\MuGlok-Dev\backups\main-exe-20261219\Main.exe.alpha27`; `movereq.bmd`/`movereq_eng.bmd`/`movereq_por.bmd`/`movereq_spn.bmd` todos com `689e05e4...`.
  - Próximo passo Android: iniciar a VM do MuMu Player (para liberar `127.0.0.1:16384`), subir OpenMU (`tools/run-openmu.sh`), fazer `adb reverse tcp:44405 tcp:44405` + `adb reverse tcp:45901 tcp:45901`, `adb install -r` do APK novo e validar com `logcat` + `screencap`. Para próximas iterações de código Android, usar `build-android-apk-safe.ps1` **sem** `-WithClientData` (~5 MB, muito mais rápido).
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6 (`44405`/`45901`/`5080`): **parado** após reinício em `2026-12-21` (subir com `tools/run-openmu.sh` quando for testar).
  - Patch & Catalog HTTP Server (`127.0.0.1:8088`): **parado** após reinício em `2026-12-21` (subir com `tools/patch-server.js` quando for testar).
- **Próximos passos imediatos (escolher com o usuário):**
  1. **`TASK-105` (P0):** corrigir bug ao vender item Excellent +15 no NPC (1ª venda funciona, próximas bugam — risco de duplicação/dessincronia).
  2. **`TASK-104` (P1):** diagnosticar os 15 warps cuja cena de destino cai na tela de login (`KanturuRuins1/2/3`, `KanturuRelics`, `Elveland 1/2/3`, `PeaceSwamp`, `Ferea`, `Vulcanus`, `LorenMarket`, `LaCleon`, `Uruk_Coast`, `Acheron_Sanctuary`, `Event_Square`) — bloqueia validação final da `TASK-106`.
  3. **`TASK-157` (P1):** aumentar XP e densificar spawns nos mapas de farm (definir taxa global e multiplicador com o usuário).
  4. **Fase 2 de mapas (`TASK-102`)** ou **Android (`TASK-007` + `TASK-025`)**.

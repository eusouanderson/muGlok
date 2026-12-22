# Handoff de Sessão — MuGlok

- **Data:** `2026-12-21`
- **Estado geral:** Novo APK Android completo corrigido (`TASK-007` + `TASK-025`) verificado (`apksigner` OK) e pronto em `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.330.969.334` bytes, SHA-256 `72f76faef3b818aa159beb7acc6407cb4c5d8790556888a18984676e83215560`, `libmu_android_bootstrap.so` `14.137.416` bytes / CRC `0xe4653f8a`), incluindo as correções de `OpenMonsterScript` (FORTIFY `strcpy`→`strncpy`), `CPhysicsClothMesh` (null/bounds guards) e `CopyVersionDigits` (`>= 7` para `"1.04.04"`).
  - PC (`I:\MuGlok-Dev\run-pc-test`): `Main.exe` (`7.531.008` bytes, SHA-256 `e53b6f71f6af9a12a3121c81fa82f764fc78bfff5f1dbb3506997ab62a1e7ddc`), backup do `alpha.27` em `I:\MuGlok-Dev\backups\main-exe-20261219\Main.exe.alpha27`; `movereq.bmd`/`movereq_eng.bmd`/`movereq_por.bmd`/`movereq_spn.bmd` todos com `689e05e4...`.
  - Próximo passo Android: reinstalar `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` no MuMu Player (o crash anterior veio do APK antigo de `21:13:22`), validar fluxo Login → Seleção de Personagem → Lorencia com `logcat`/`screencap` e só então publicar GitHub Release. Daemons Gradle já encerrados (`gradlew.bat --stop`) e `adb reverse` (`44405`/`45901`) ativo em `127.0.0.1:16384`.
- **Serviços ativos no ambiente local:**
  - OpenMU Season 6 (`44405`/`45901`/`5080`): reiniciado em background (`tools/run-openmu.sh`, log `/tmp/openmu-live.log`).
  - Patch & Catalog HTTP Server (`127.0.0.1:8088`): **parado** após reinício em `2026-12-21` (subir com `tools/patch-server.js` quando for testar).
- **Próximos passos imediatos (escolher com o usuário):**
  1. **`TASK-105` (P0):** corrigir bug ao vender item Excellent +15 no NPC (1ª venda funciona, próximas bugam — risco de duplicação/dessincronia).
  2. **`TASK-104` (P1):** diagnosticar os 15 warps cuja cena de destino cai na tela de login (`KanturuRuins1/2/3`, `KanturuRelics`, `Elveland 1/2/3`, `PeaceSwamp`, `Ferea`, `Vulcanus`, `LorenMarket`, `LaCleon`, `Uruk_Coast`, `Acheron_Sanctuary`, `Event_Square`) — bloqueia validação final da `TASK-106`.
  3. **`TASK-157` (P1):** aumentar XP e densificar spawns nos mapas de farm (definir taxa global e multiplicador com o usuário).
  4. **Fase 2 de mapas (`TASK-102`)** ou **Android (`TASK-007` + `TASK-025`)**.

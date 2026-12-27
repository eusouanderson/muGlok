# Handoff de Sessão — MuGlok

- **Data:** `2026-12-27`
- **Estado geral:** **APK `v0.1.0-alpha.39` compilado, assinado e publicado no GitHub** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.39) + **`Main.exe` PC implantado** (`run-pc-test\` e `releases\`) + **OpenMU reiniciado** com o novo pacote real `0xC1 18 0xF3 0xE2` (nome/nível/HP dos monstros).
  - **APK Full LAN (`v0.1.0-alpha.39`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.39-arm64-v8a-debug.apk` (`1.335.330.730` B, `SHA-256 56903f2360e150474c4e98c5900bdce5e2d0b54fc021f1ccf34ae6ec29d34118`, `192.168.0.7` no APK / `127.0.0.1` no checkout, `SO_CRC 0xc63accd7`, `apksigner` v2 OK).
  - **PC (`Main.exe`):** `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.535.104` B, `SHA-256 ed46580889668886489d0f7dda46c7cbfe8949a00df125498eb965622418fc06`).
  - **OpenMU:** reiniciado em background (`/tmp/openmu-live.log`, portas `44405`/`45901`/`5080`) com `MonsterHealthPacketExtensions.cs` (`0xF3 0xE2`) + `TASK-107`.
- **Pendente validação ao vivo (não `DONE`):** `TASK-209` (Chat `ENVIAR`/`X`), `TASK-210` (controle persistente de fonte do HUD), `TASK-211` (Auto Attack + `AUTO ON`), `TASK-212` (`ALT` mobile), `TASK-213` (HUD/barra real de HP dos monstros no PC e Android), `TASK-214` (abrir Baú `240` ao toque) e `TASK-215` (Baú/Inventário touch + `PEGAR`/`GUARDAR`/`EQUIPAR`/`USAR`/`MOVER`).
- **Próximo passo:** Usuário testar `v0.1.0-alpha.39` no celular físico e `Main.exe` no PC, e reportar resultados.

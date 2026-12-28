# Handoff de Sessão — MuGlok

- **Data:** `2026-12-28`
- **Estado geral:** **Pacote `v0.1.0-alpha.44`** (`TASK-242` Duelo *Provação da Sombra* + `TASK-243` Fix conexão LAN Android) compilado, assinado, OpenMU ativo com `OPENMU_RESOLVE_IP` e pronto para validação ao vivo!
  - **Android Full APK (`arm64-v8a`, LAN):** `I:\MuGlok-Dev\releases\MuGlok-android-full-arm64-v8a-debug.apk` (`1.335.413.098` B, SHA-256 `f48f47c9cd59fed7e7f9f896aad087fdfd6d84d88a7200815ec9e56f09f6bfb3`, `apksigner` v2 OK, `assets/client_runtime.ini` apontando para o host LAN local; fonte no Git intacta em `127.0.0.1`).
  - **PC (`Main.exe`):** `I:\MuGlok-Dev\run-pc-test\Main.exe` e `I:\MuGlok-Dev\releases\MuGlok-pc-Main.exe` (`7.833.088` B, SHA-256 `89bdaff2f627317a2aa6bc9c704b41f8cadf1aecb784a0295986077133beecea`).
  - **Testes:** OpenMU NUnit `14/14 PASS` (`ShadowCloneTrialTests`, `LegacyTreeTests`, `InfiniteLevelTests`), `Startup.csproj` Release `0 Warning(s), 0 Error(s)`.
- **Pendente validação ao vivo (não `DONE`):**
  - `TASK-243`: instalar `v0.1.0-alpha.44` no celular na mesma Wi-Fi local, conectar e entrar em jogo.
  - `TASK-242`: derrotar 1 chefe da Árvore do Legado, enfrentar a própria Sombra (`S_<nome>`), validar que terceiros não interferem, zero PK e que o ponto `0xF3 0xE5` só é creditado ao vencê-la.
  - `TASK-240` / `TASK-241`: níveis infinitos `400 → 401+` e upgrade/reset da janela `T` sem clone nem sumiço de itens.
- **Próximo passo:** Usuário testar `v0.1.0-alpha.44` no celular e no PC e ajustar balanceamento da Sombra se necessário.

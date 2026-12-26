# Handoff de Sessão — MuGlok

- **Data:** `2026-12-26`
- **Estado geral:** **APK `v0.1.0-alpha.37` compilado, assinado e publicado no GitHub** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.37) — **`TASK-203`** (tela cheia imersiva + margens direita `>=44`/esquerda `>=28` e botões maiores), **`TASK-204`** (preservação do `EGLContext`/texturas/shaders ao trocar de app e voltar), **`TASK-205`** (toque imediato nos 4 ícones originais da barra inferior sem duplo-toggle) e **`TASK-107`** (8 mapas custom populados no OpenMU com `102` áreas / `487` monstros + fix ilha isolada de Ferea).
  - **APK Full LAN (`v0.1.0-alpha.37`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.37-arm64-v8a-debug.apk` (`1.335.313.432` B, `SHA-256 bcc9b50cf8b3fe4a0ae43b47ed7623dc7d31f723bd346e93a98b7e1d5f097972`, `192.168.0.7` no APK / `127.0.0.1` no checkout, `SO_CRC 0x5f170e24`, `apksigner` v2 OK).
  - **PC (`Main.exe`):** `MSBUILD_EXIT=0` (`44.5s`, `7.531.520` B, `SHA-256 2d0642a3a67da2a769eccaeca23ce0d244d0d93de756292431bd3b0e492b7f81`, zero regressão desktop).
  - **OpenMU:** online (`/tmp/openmu-live.log`) já com `TASK-107` compilada (`dotnet test 5/5 PASS`, `dotnet build 0 Error(s)`).
- **Pendente no celular físico / ao vivo (não `DONE`):** validar `TASK-203` (botões direitos afastados e maiores + barras Android ocultas), `TASK-204` (sair pro WhatsApp e voltar sem tela preta), `TASK-205` (ícones originais Personagem/Inventário/Guild/Party na barra inferior), `TASK-107` (monstros nos 8 mapas custom, incl. Ferea), e confirmar `TASK-201`/`TASK-202`.
- **Próximo passo:** Usuário baixar/instalar `v0.1.0-alpha.37` no celular físico e reportar resultados.

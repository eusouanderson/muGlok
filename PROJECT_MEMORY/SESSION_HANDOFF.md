# Handoff de Sessão — MuGlok

- **Data:** `2026-12-23`
- **Estado geral:** **GitHub Release `v0.1.0-alpha.30` PUBLICADA** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.30) com código no `origin/main` (`ea3742b4`).
  - **APK Full LAN (`v0.1.0-alpha.30`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.30-arm64-v8a-debug.apk` (`1.335.283.271` B, `SHA-256 bf9686421ad86ecc0d4d9f493d3608605664947082830efae25029ac91ca0765`, `.so` `14.301.928` B `CRC 0xf5e98cba`, `19.828` assets `Data/`, `apksigner` v2 OK).
  - **Rota LAN local:** `portproxy` + Firewall TCP `44405`/`45901` ativos (`TCP_TEST=True`), checkout Git preservado em `127.0.0.1`.
  - **PC (`Main.exe`, Bloco 1 validado ao vivo):** `MSBUILD_EXIT=0` (`424571fc...`, `I:\MuGlok-Dev\mu-glok\client-crossplatform\Global Release\Main.exe`).
- **Validação parcial registrada no MuMu:** joystick esquerdo OK, seleção de skills OK e abertura de `MENU`/HUDs OK.
- **Pendente no celular físico (não `DONE`):** validar `TASK-193` (equipar/desequipar armadura, uso de itens/poções, double-tap/drag, abas/botões `X` em inventário/baú/loja/personagem/guild/party) e conexão Wi-Fi local (`TASK-194`).
- **Próximo passo:** Usuário baixar/instalar `v0.1.0-alpha.30` no celular físico conectado ao Wi-Fi local e reportar o teste de inventário/HUDs e conexão.

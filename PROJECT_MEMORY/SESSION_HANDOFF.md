# Handoff de Sessão — MuGlok

- **Data:** `2026-12-26`
- **Estado geral:** **APK `v0.1.0-alpha.38` compilado, assinado e publicado no GitHub** (https://github.com/eusouanderson/muGlok/releases/tag/v0.1.0-alpha.38) — **`TASK-206`** (persistência dupla fail-safe de preferências HUD via INI + fallback + `SharedPreferences` síncrono `.commit()` + `allowBackup="true"`), **`TASK-207`** (janela `MoveCommandWindow` / `M` ampliada, centralizada, paginada 10 linhas/página e 1-toque no Android) e **`TASK-208`** (botão universal **`FECHAR`** no topo-esquerdo quando painéis/mapas abrem + botão grande **`X FECHAR`** no `MiniMap`).
  - **APK Full LAN (`v0.1.0-alpha.38`):** `I:\MuGlok-Dev\releases\MuGlok-android-full-v0.1.0-alpha.38-arm64-v8a-debug.apk` (`1.335.318.144` B, `SHA-256 1dadbca63a61567d1431ca4db5eecd07d7509be0f663dd67a609f68e1358ab2b`, `192.168.0.7` no APK / `127.0.0.1` no checkout, `SO_CRC 0x1674d861`, `apksigner` v2 OK).
  - **PC (`Main.exe`):** `MSBUILD_EXIT=0` (`10.9s`, zero regressão desktop).
  - **OpenMU:** reiniciado em background (`/tmp/openmu-live.log`, portas `44405`/`45901`/`5080`) com spawns `TASK-107`.
- **Pendente no celular físico / ao vivo (não `DONE`):** validar `TASK-206` (alterar cor/tamanho/opacidade/joy, fechar app e reabrir mantendo config), `TASK-207` (abrir `MAP`/`M`, paginar `< ANT`/`PROX >` e teleportar com 1 toque), `TASK-208` (botão `FECHAR` no topo-esquerdo em painéis/mapas e `X FECHAR` no MiniMap), além das validações pendentes de `alpha.37` (`TASK-203`–`TASK-205`, `TASK-107`).
- **Próximo passo:** Usuário baixar/instalar `v0.1.0-alpha.38` no celular físico e reportar resultados.

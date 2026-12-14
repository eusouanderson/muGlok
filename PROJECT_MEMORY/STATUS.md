# Estado Atual do Projeto

- **Última atualização:** `2026-12-14`
- **Resumo:** Corrigido o bug no painel de **Trade entre jogadores** (`TASK-036`, `26e6feba`): bloqueado o disparo indevido do painel quebrado `Extended exchange system` (`TradeX`) ao receber pacotes Season 6 do OpenMU (`0x37` / `0x3C`) e restaurado o layout/texturas do painel clássico `CNewUITrade` (`NewUITrade.cpp`). Também segue implementada e pendente de validação visual a `TASK-033` (pipeline `tools/import_realmu_items.py` + 9 itens Bloodangel/Espadas em `test0`/`test0`).
- **Tarefa ativa:** `TASK-036` e `TASK-033` — Validação ao vivo no cliente PC (`v0.1.0-alpha.13`).
- **Último ponto de retomada:**
  - `Main.exe` (`26e6feba`, `7.516.672` bytes, SHA-256 `B5E7CE34851176185B6B14FB4AC634010792DEB77BB12CD267748C9B2F172326`, release `v0.1.0-alpha.13`) em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backups em `I:\MuGlok-Dev\backups\Main.exe.pre-alpha13.bak`, `Main.exe.pre-alpha12.bak`).
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) com `test0Full` (`test0`/`test0`) e `mama` (`eusou`), e patch server HTTP (`127.0.0.1:8088`, `514` arquivos / `46.033.756` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário testar ao vivo (1) Trade entre dois personagens (`mama` e `test0Full`) para confirmar o painel clássico alinhado (`TASK-036`) e (2) os 9 itens Bloodangel/Espadas no inventário do `test0Full` (`TASK-033`).

## Última Validação
- **Build Win32 (`MSBuild Main.sln Release|x86`, sequencial `/m:1`, `2026-12-14`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.516.672` bytes implantado em `I:\MuGlok-Dev\run-pc-test\Main.exe`, patcher `8088` recarregado (`514` arquivos / `46.033.756` bytes).
- **Smoke Test Staging (`2026-12-14`):** `Main.exe` abriu por 8s vivo (`STILL_ALIVE_AFTER_8S=True`), carregou `> Loading ok.` e `[ITEM-BMD] Loaded ... Kris=1x2, Bless=1x1` sem erro de `btn_medium.jpg`.
- **C++ Unit Tests (`2026-12-14`):** `RealMuModelRegistryTests.cpp` (`10/10 PASS`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`).
- **OpenMU (`2026-12-14`):** ativo em `44405`/`45901`/`5080` com `0` erros no log.

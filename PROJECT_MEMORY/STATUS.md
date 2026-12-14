# Estado Atual do Projeto

- **Última atualização:** `2026-12-14`
- **Resumo:** `TASK-036` (**painel de Trade clássico sem hijack do `TradeX`**) e `TASK-033` (**pipeline automatizado RealMu → cliente + OpenMU** com 9 itens piloto Bloodangel Knight `#98` + 4 espadas) validadas ao vivo e concluídas (`DONE`).
- **Tarefa ativa:** Prontos para o próximo ciclo (`TASK-033` em lote para demais classes, `TASK-035` skills pós-S6, `TASK-034` mapa piloto pós-S6, ou validação GUI do launcher `TASK-008`/`TASK-017`).
- **Último ponto de retomada:**
  - `Main.exe` (`26e6feba`, `7.516.672` bytes, SHA-256 `B5E7CE34851176185B6B14FB4AC634010792DEB77BB12CD267748C9B2F172326`, release `v0.1.0-alpha.13`) em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backups em `I:\MuGlok-Dev\backups\Main.exe.pre-alpha13.bak`, `Main.exe.pre-alpha12.bak`).
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) e patch server HTTP (`127.0.0.1:8088`, `514` arquivos / `46.033.756` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Definir qual etapa priorizar agora: (1) importar mais sets/armas RealMu por classe com `tools/import_realmu_items.py`, (2) `TASK-035` (skills além do S6), (3) `TASK-034` (1 mapa piloto além do S6) ou (4) validação GUI do launcher + resolução (`TASK-008` / `TASK-017`).

## Última Validação
- **Validação ao vivo (`2026-12-14`):** Painel de Trade entre jogadores (`TASK-036`) e os 9 itens piloto RealMu (`TASK-033`) confirmados pelo usuário em jogo (`v0.1.0-alpha.13`).
- **Build Win32 (`MSBuild Main.sln Release|x86`, sequencial `/m:1`, `2026-12-14`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.516.672` bytes em `I:\MuGlok-Dev\run-pc-test\Main.exe`, patcher `8088` com `514` arquivos.
- **C++ Unit Tests (`2026-12-14`):** `RealMuModelRegistryTests.cpp` (`10/10 PASS`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`).
- **OpenMU (`2026-12-14`):** ativo em `44405`/`45901`/`5080` com `0` erros no log.

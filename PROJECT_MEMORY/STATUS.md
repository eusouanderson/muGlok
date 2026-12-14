# Estado Atual do Projeto

- **Última atualização:** `2026-12-14`
- **Resumo:** `TASK-032` validada ao vivo e concluída (`mama` com BMD v15 + inventário RF OK). Implementada a `TASK-033` (**pipeline automatizado de importação RealMu → cliente + OpenMU**): carregador dinâmico `Platform/RealMuModelRegistry` (`Data\Local\RealMuModels.tsv`), script `tools/import_realmu_items.py` e piloto de **9 itens** (`Bloodangel Knight` set `#98` + `Bloodangel Sword`, `Blessed Divine Sword of the Archangel`, `Darkangel Sword`, `Holyangel Sword`) integrados em `Armors.cs`, `Weapons.cs` e na conta `test0`/`test0` (`test0Full` em `LowLevel.cs`).
- **Tarefa ativa:** `TASK-033` — Validação visual em jogo dos 9 itens RealMu importados (`test0Full` em `test0`/`test0`), seguida de expansão de catálogo ou `TASK-035`/`TASK-034`.
- **Último ponto de retomada:**
  - `Main.exe` (`45045f64`, `7.517.184` bytes, SHA-256 `998FB1D98B7DAF1223BF57DEB66242833AB831BB3FEAD69316D811E93602958E`, release `v0.1.0-alpha.12`) em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup em `I:\MuGlok-Dev\backups\Main.exe.pre-alpha12.bak`).
  - Staging isolado (`Data\Item`, `Data\Monster`, `Data\Player`, `Data\Local` sem junctions) contendo `Data\Local\RealMuModels.tsv` (9 entradas), `Data\Local\Eng\Item_Eng.bmd` (`CRC=0x24372EC9`) e os modelos `.bmd` v15 + `.OZJ` dos 9 itens.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) com `RealMuImportedArmors.g.cs` + `RealMuImportedWeapons.g.cs` + `test0Full` atualizado, e patch server HTTP (`127.0.0.1:8088`, `514` arquivos / `46.034.268` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário logar em `test0` / `test0` (`test0Full`) no `I:\MuGlok-Dev\run-pc-test\Main.exe` (ou via `MuGlokLauncher.cmd`), abrir o inventário e equipar/testar o set **Bloodangel Knight `#98`** e as **4 espadas RealMu** para aprovar `TASK-033`.

## Última Validação
- **C++ Unit Tests (`2026-12-14`):** `g++ -std=c++17 -Wall -Wextra` `RealMuModelRegistryTests.cpp` (`10/10 PASS`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`), `0` warnings.
- **Importador RealMu (`tools/import_realmu_items.py`, `2026-12-14`):** 9/9 itens processados (`CRC=0x24372EC9`, `Kris=1x2`, `Bless=1x1`), `RealMuModels.tsv` (9 entradas) + parciais C# gerados (`exit 0`).
- **Build Win32 (`MSBuild Main.sln Release|x86`, sequencial `/m:1`, `2026-12-14`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.517.184` bytes deployed em `I:\MuGlok-Dev\run-pc-test\Main.exe`, patcher `8088` recarregado (`514` arquivos / `46.034.268` bytes).
- **Build & Boot OpenMU (`2026-12-14`):** `MUnique.OpenMU.Persistence.Initialization.csproj` `0 Error(s)`, DLL sincronizada, portas `44405`/`45901`/`5080` ativas com `0` erros/exceções no log.
- **Smoke Test Staging (`2026-12-14`):** `Main.exe` executou ~9s vivo, carregou `[ITEM-BMD] Loaded Data\Local\Eng\Item_Eng.bmd (size=84, s6Layout=0, Kris=1x2, Bless=1x1)` e `> Loading ok.`, conectou em `44405`→`45901` sem erros nos modelos/texturas RealMu.

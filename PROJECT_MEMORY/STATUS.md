# Estado Atual do Projeto

- **Última atualização:** `2026-12-14`
- **Resumo:** Suporte nativo a modelos **BMD v15 (`BMD\x0F`)** via **LEA-256 ECB** implementado (`d6f792ca`) e corrigida a exibição invisível de **Armaduras, Garras e Capas de Rage Fighter no inventário** (`49fbacb0c`: `g_CMonkSystem.LoadModelItem()`, `Wing50`/`Wing51`, `Phoenix Soul Star` `Sword36*` e `MODEL_ARMORINVEN_74`). Conta `eusou` (`eusou2026`) / personagem `mama` atualizada e OpenMU reiniciado com **Phoenix Soul `#73` (v15)** equipado e **Piercing `#61` (v15 `*Male62*`) + Cape of Fighter + todas as 4 garras RF** no inventário para validação direta.
- **Tarefa ativa:** `TASK-032` — Validação visual em jogo dos modelos BMD v15 equipados e no inventário (`mama` em `eusou`/`eusou2026`); em seguida `TASK-033` (importador automatizado `RealMu item.bmd` 708B → OpenMU + `Item_eng.bmd` 84B + staging).
- **Último ponto de retomada:**
  - `Main.exe` (`49fbacb0c`, SHA-256 `6B54E36A0CAF9D4AD78B51B9111F51E42011D204C781EC11C927B8678ACCA4F5`, release `v0.1.0-alpha.11`) em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backups em `I:\MuGlok-Dev\backups\Main-7a525c2d.exe`, `bmd-v12-player74/`, `bmd-v12-player62-74inven/`).
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) com `Eusou.cs` atualizado, e patch server HTTP (`127.0.0.1:8088`, `512` arquivos / `45.336.991` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário logar em `eusou` / `eusou2026` no `I:\MuGlok-Dev\run-pc-test\Main.exe` (ou via `MuGlokLauncher.cmd`), abrir o inventário da `mama` e confirmar que armaduras, garras, capas e modelos v15 (`#73` e `#61`) aparecem corretamente.

## Última Validação
- **BMD v15 C++ Unit Tests (`2026-12-14`):** `g++ -std=c++17 -Wall -Wextra` `test/client-assets/BmdV15DecryptionTests.cpp` → **`9/9` PASS**, `0` warnings.
- **Build Win32 (`MSBuild Main.sln Release|x86`, sequencial `/m:1`, `2026-12-14`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.508.480` bytes (`STAGING_COPY=OK`), patcher `8088` online com `512` arquivos.
- **Build & Boot OpenMU (`2026-12-14`):** `MUnique.OpenMU.Persistence.Initialization.csproj` `0 Error(s)`, DLL sincronizada, portas `44405`/`45901`/`5080` ativas com `0` erros/exceções no log.
- **Smoke Test Staging (`2026-12-14`):** `Main.exe` com `*Male74*.bmd` e `*Male62*.bmd` (`VER=15`) em `Data\Player\` carregou até `> Loading ok.` (`MuGlok All Seasons`) sem travamento ou falha de textura.

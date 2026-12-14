# Estado Atual do Projeto

- **Última atualização:** `2026-12-14`
- **Resumo:** Suporte nativo a modelos **BMD v15 (`BMD\x0F`)** via **LEA-256 ECB** implementado no cliente multiplataforma (`d6f792ca`: `Platform/BmdLea256.h/.cpp` + `ZzzBMD.cpp` + fix `#73`→`*Male74.bmd` e `OpenTexture` em `ZzzOpenData.cpp`), destravando o acervo v15 do RealMu (3.555 modelos) no PC e Android sem conversor externo. Compilado `Main.exe` (`MSBUILD_EXIT=0`, `7.507.456` bytes, SHA-256 `7A525C2DACA75DB6D6271B714B3714D9004122757F192544C5D8814A18116873`) e validado no staging com os 4 `*Male74.bmd` (`VER=15`) reais em `Data\Player\` carregando sem travar até o login (`> Loading ok.`). Build Android seguro (`TASK-022`) e auditoria RealMu (`TASK-031`) concluídos anteriormente.
- **Tarefa ativa:** `TASK-032` — Validação visual em jogo dos modelos BMD v15 (`*Male74.bmd` Phoenix Soul e demais v15 do RealMu) em `I:\MuGlok-Dev\run-pc-test\Main.exe`; em seguida `TASK-033` (importador automatizado `RealMu item.bmd` 708B → OpenMU + `Item_eng.bmd` 84B + staging).
- **Último ponto de retomada:**
  - `Main.exe` (`d6f792ca`, SHA-256 `7A525C2DACA75DB6D6271B714B3714D9004122757F192544C5D8814A18116873`) em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup anterior `Main-d6d63411.exe` em `I:\MuGlok-Dev\backups\`, backup `*Male74` v12 em `I:\MuGlok-Dev\backups\bmd-v12-player74\`).
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) e servidor HTTP de atualizações (`127.0.0.1:8088`, manifesto recarregado com `512` arquivos / `45.335.967` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário abrir o jogo (`I:\MuGlok-Dev\run-pc-test\Main.exe` ou `MuGlokLauncher.cmd`), conferir visualmente os modelos v15 (Phoenix Soul `#73` e inventário/personagens) e confirmar para iniciar a `TASK-033` (script importador de itens).

## Última Validação
- **BMD v15 C++ Unit Tests (`2026-12-14`):** `g++ -std=c++17 -Wall -Wextra` `test/client-assets/BmdV15DecryptionTests.cpp` → **`9/9` PASS**, `0` warnings (inclui vetor conhecido, validação de borda e paridade byte a byte `Angel.bmd` v15×v12).
- **Build Win32 (`MSBuild Main.sln Release|x86`, sequencial `/m:1`, `2026-12-14`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.507.456` bytes (`STAGING_COPY=OK`), patcher recarregado (`512` arquivos).
- **Smoke Test Staging (`2026-12-14`):** `Main.exe` com `*Male74.bmd` `VER=15` em `Data\Player\` carregou até `> Loading ok.` / `44405`→`45901` (`MuGlok All Seasons`) sem travamento ou loop.
- **Launcher (`launcher-pc/`):** `npm test` `31/31` PASS, `npm run lint` `0` erros, `npm run package` `exit 0`.

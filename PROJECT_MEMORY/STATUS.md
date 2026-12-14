# Estado Atual do Projeto

- **Última atualização:** `2026-12-14`
- **Resumo:** Implementada a classe piloto #8 **Grow Lancer / Mirage Lancer** (`TASK-037`, `9c42d3e2`, `v0.1.0-alpha.14`) ponta a ponta entre cliente C++ (`MAX_CLASS=8` / `MAX_BMD_CLASS=7` + `RealMuClassReq.tsv`), servidor OpenMU (`CharacterClassNumber 28/29` + `ClassGrowLancer.cs` + skills + wings + personagem `lancer` em `eusou`) e staging (`NewFace08`, `*Class08`/`*Class308`, sets `Robust #91` e `Bloodangel Lancer #105`, `Lapid Lance`, `Bloodangel Lance`, `Lapid Shield`).
- **Tarefa ativa:** `TASK-037` — Validação visual em jogo da **Grow Lancer** (`lancer` na conta `eusou` + criação de uma nova Grow Lancer Lv 1).
- **Último ponto de retomada:**
  - `Main.exe` (`9c42d3e2`, `7.520.768` bytes, SHA-256 `9FB331616E85AEF7086DAA6AD50FCF9F2F3A02754E01F186FE5CB40942651D27`, release `v0.1.0-alpha.14`) em `I:\MuGlok-Dev\run-pc-test\Main.exe` (backup `I:\MuGlok-Dev\backups\Main.exe.pre-alpha14.bak`).
  - Staging totalmente isolado (sem junctions em `Item`, `Local`, `Logo`, `Monster`, `Player`), `RealMuModels.tsv` (`22` itens), `RealMuClassReq.tsv` (`16` regras) e `Item_Eng.bmd` (`CRC=0x1E029F38`).
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`, `OPENMU_LOG_CLEAN`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.038.606` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário logar na conta `eusou` para (1) testar a personagem `lancer` (Mirage Lancer Lv 400 full) e (2) clicar em **Create → Grow Lancer** para criar uma Grow Lancer Lv 1 e entrar em Lorencia.

## Última Validação
- **C++ Unit Tests (`2026-12-14`):** `RealMuModelRegistryTests.cpp` (`13/13 PASS`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`), 0 warnings.
- **OpenMU Startup Release (`2026-12-14`):** `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_LOG_CLEAN`.
- **Build Win32 (`MSBuild Main.sln Release|x86`, sequencial `/m:1`, `2026-12-14`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.520.768` bytes implantado, patcher `8088` recarregado (`515` arquivos).
- **Smoke Test Staging (`2026-12-14`):** `Main.exe` carregou `[ITEM-BMD] Loaded Data\Local\Eng\Item_Eng.bmd (size=84, s6Layout=0, Kris=1x2, Bless=1x1)`, `> Loading ok.`, `> Login Scene init success.`, `Success Receive Server List.`.

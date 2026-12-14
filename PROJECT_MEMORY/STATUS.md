# Estado Atual do Projeto

- **Última atualização:** `2026-12-14`
- **Resumo:** Classe piloto #8 **Grow Lancer / Mirage Lancer** (`TASK-037`, `v0.1.0-alpha.14`) validada ao vivo pelo usuário e marcada como **DONE**. Criada a `TASK-038` (`TODO`) para ajustar posteriormente quais sets/equipamentos extras a Grow Lancer deve aceitar.
- **Tarefa ativa:** Prontos para o próximo passo — **Nível 2 (infraestrutura para suportar até 16 classes: protocolo 8-bit, `RequireClass[16]` e tela de criação p/ 9ª–16ª classes)**, expansão de itens (`TASK-033` em lote / `TASK-038`), `TASK-035` (skills), `TASK-034` (mapa piloto) ou validação GUI do launcher (`TASK-008` / `TASK-017`).
- **Último ponto de retomada:**
  - `Main.exe` (`9c42d3e2`, `7.520.768` bytes, SHA-256 `9FB331616E85AEF7086DAA6AD50FCF9F2F3A02754E01F186FE5CB40942651D27`, release `v0.1.0-alpha.14`) em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
  - Serviços locais ativos: OpenMU (`44405`, `45901`, `5080`) e patch server HTTP (`127.0.0.1:8088`, `515` arquivos / `46.038.606` bytes).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Decidir com o usuário o próximo passo (recomenda-se **Nível 2 — Infraestrutura 16 classes** para destravar Rune Wizard, Slayer, Gun Crusher, White Wizard, Lemuria, Illusion Knight, Alchemist e Crusader).

## Última Validação
- **Validação ao vivo (`2026-12-14`):** `lancer` (`MirageLancer` Lv 400) e criação da **Grow Lancer** aprovadas pelo usuário (`v0.1.0-alpha.14`).
- **C++ Unit Tests (`2026-12-14`):** `RealMuModelRegistryTests.cpp` (`13/13 PASS`) e `BmdV15DecryptionTests.cpp` (`9/9 PASS`), 0 warnings.
- **OpenMU Startup Release (`2026-12-14`):** `0 Error(s)`, portas `44405`/`45901`/`5080` ativas com `OPENMU_LOG_CLEAN`.
- **Build Win32 (`MSBuild Main.sln Release|x86`, sequencial `/m:1`, `2026-12-14`):** **`MSBUILD_EXIT=0`**, `Main.exe` `7.520.768` bytes, patcher `8088` recarregado (`515` arquivos).

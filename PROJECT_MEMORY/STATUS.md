# Estado Atual do Projeto

- **Última atualização:** `2026-12-09`
- **Resumo:** Auditoria completa PC ↔ OpenMU Season 6 concluída (`409d2af`). Corrigidos os bugs visuais de Login, Seleção de Servidor (`World74`), Seleção de Personagem (`World75`), transparência de fundo de texto (`RenderColor`), molduras/slots do inventário, colisão de IDs de armadura (`33028`/`33029`) e janela de Status (`C`), além do endurecimento contra queda/soft-lock de NPCs no servidor OpenMU (`TalkNpcHandlerPlugInBase`, `TalkNpcAction`, `OpenNpcWindowPlugIn`) e validação de limites no cliente (`ReceiveTradeInventory` `0x31`).
- **Tarefa ativa:** `TASK-010` — Validação manual no Windows da nova build `Main.exe` (`409d2af`) contra o OpenMU local (`./tools/run-openmu.sh`).
- **Último ponto de retomada:** `Main.exe` compilado (`MSBUILD_EXIT=0`, SHA-256 `B9C61420028251E2D17FD92454081A1EB7877F201D8AD37C46C6C7D6C867958F`) em `I:\MuGlok-Dev\mu-glok\client-crossplatform\Global Release\Main.exe`. Cópia para `I:\MuGlok-Dev\run-pc-test\Main.exe` aguardando fechamento da instância anterior do jogo pelo usuário.
- **Backup de auditoria:** `I:\MuGlok-Dev\backups\audit-2026-12-09\` (`client_runtime.ini`, `Data\Configs\*`, `Data\Enc1.dat`, `Data\Dec2.dat` e handlers NPC do OpenMU).
- **Bloqueios:**
  - `I:\MuGlok-Dev\run-pc-test\Main.exe` bloqueado pelo Windows enquanto a janela antiga do jogo estiver aberta.
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Fechar a instância antiga do `Main.exe`, copiar o novo `Main.exe` (`409d2af`) para `I:\MuGlok-Dev\run-pc-test\Main.exe` e testar inventário, itens, textos transparentes e interação com NPCs em Lorencia.

## Última Validação
- **OpenMU NPC unit tests (`dotnet test --filter "FullyQualifiedName~Npc"`):** **`89/89` passando** (`Failed: 0, Skipped: 0`).
- **Testes C++ offline (`PacketAndProtectTests.cpp`):** **`10/10` passando** (`exit 0`).
- **Build Win32 (`MSBuild Main.sln Release|x86`, throttled):** **`MSBUILD_EXIT=0`** (`409d2af`, SHA-256 `B9C61420028251E2D17FD92454081A1EB7877F201D8AD37C46C6C7D6C867958F`).
- **Varredura de integridade de assets (`I:\MuGlok-Dev\run-pc-test\Data` vs `I:\Cliente ME - Medium\Data`):** `6.649` arquivos (`1.771` BMDs, `4.235` texturas), `empty=0`, `encrypted=0`.

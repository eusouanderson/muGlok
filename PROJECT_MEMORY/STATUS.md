# Estado Atual do Projeto

- **Última atualização:** `2026-12-09`
- **Resumo:** Revisão completa do cliente PC (`a8cc2a2`) concluída e entregue em staging (`I:\MuGlok-Dev\run-pc-test\Main.exe`). Corrigidos: fundo branco em textos (`RenderColor` + `CUIRenderTextOriginal`), HUD clássico Season 6 completo (`newui_menu01/02/03`, orbes de HP/MP com clamp `[0,1]`, barra de SD reativada, barra de AG, barra de XP na base `629px`, 4 botões `38×42` alinhados, poções `Q/W/E/R` e skills `1–5` + skill atual), Inventário (slots 1:1 em `RenderImageA`, botões `Exit`/`Repair`/`MyShop` sem sobreposição e sem hijack para `9313xx`, caixa de Zen alinhada em `m_Pos.x + 11`, guard contra slot `-1`), colisão de texturas (`33028/33029`, `31548`), janela de Status (`C`) e proteções anti-crash de NPCs no OpenMU (`89/89` testes).
- **Tarefa ativa:** `TASK-010` — Validação manual ao vivo no Windows da nova build `Main.exe` (`a8cc2a2`) já copiada em `I:\MuGlok-Dev\run-pc-test\Main.exe` contra o OpenMU local (`44405`/`45901`/`5080`).
- **Último ponto de retomada:** `Main.exe` (`a8cc2a2`) compilado (`MSBUILD_EXIT=0`, SHA-256 `C3E8A2492795D2DF76145884D6424D89E2037086BC03630592D2149568577730`) e atualizado com sucesso em `I:\MuGlok-Dev\run-pc-test\Main.exe` (`STAGING_COPY=OK`). OpenMU ativo em `44405`, `45901` e `5080`.
- **Backup de auditoria:** `I:\MuGlok-Dev\backups\audit-2026-12-09\` (`client_runtime.ini`, `Data\Configs\*`, `Data\Enc1.dat`, `Data\Dec2.dat` e handlers NPC do OpenMU).
- **Bloqueios:**
  - **APK Android (`TASK-007`):** `0` dispositivos em `adb devices`.
  - GitHub Actions na conta `eusouanderson` desabilitado (`HTTP 422`).
- **Próxima ação:** Usuário abrir `I:\MuGlok-Dev\run-pc-test\Main.exe` e validar ao vivo HUD (HP/MP/SD/AG/XP/Q-W-E-R/1-5/botões), Inventário, itens 3D, textos sem fundo branco e NPCs em Lorencia.

## Última Validação
- **OpenMU NPC unit tests (`dotnet test --filter "FullyQualifiedName~Npc"`):** **`89/89` passando** (`Failed: 0, Skipped: 0`).
- **Build Win32 (`MSBuild Main.sln Release|x86`, throttled `/MP2`):** **`MSBUILD_EXIT=0`** (`a8cc2a2`, SHA-256 `C3E8A2492795D2DF76145884D6424D89E2037086BC03630592D2149568577730`), **`STAGING_COPY=OK`** em `I:\MuGlok-Dev\run-pc-test\Main.exe`.
- **Varredura de integridade de assets (`Data/Item/*.bmd` e `Data/Player/*.bmd` + 11 diretórios `Data/`):** `6.649` arquivos (`1.771` BMDs, `4.235` texturas), `empty=0`, `encrypted=0`, `0` texturas faltantes em `Data/Item`.

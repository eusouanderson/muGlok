# Handoff de Sessão — MuGlok

## Estado
Auditoria técnica completa (PC `client-crossplatform` + `server-openmu` + comparação com `I:\Cliente ME - Medium`) concluída em `2026-12-09`. Build Win32 `Main.exe` (`409d2af`, `MSBUILD_EXIT=0`, SHA-256 `B9C61420028251E2D17FD92454081A1EB7877F201D8AD37C46C6C7D6C867958F`) gerada e testes automatizados aprovados (`89/89` OpenMU NPC + `10/10` C++ offline). OpenMU reiniciado com as proteções de NPC ativas.

## Concluído
- Correções visuais de Login, Seleção de Servidor (`World74`) e Seleção de Personagem (`World75`) (`66e4911`, `c312728`).
- Correção de transparência de textos e `RenderColor` (`2a55632`).
- Correção de inventário, slots de equipamento, grade de itens, janelas e checagem de pacote `0x31` (`409d2af`).
- Endurecimento contra queda/soft-lock de NPCs no OpenMU (`TalkNpcHandlerPlugInBase.cs`, `TalkNpcAction.cs`, `OpenNpcWindowPlugIn.cs`) com `89/89` testes passando.
- Varredura de integridade de `6.649` assets em `I:\MuGlok-Dev\run-pc-test\Data\` (`0` vazios, `0` criptografados) e backup em `I:\MuGlok-Dev\backups\audit-2026-12-09\`.

## Em andamento
- Cópia do `Main.exe` (`409d2af`) para `I:\MuGlok-Dev\run-pc-test\Main.exe` pendente apenas do fechamento da janela antiga do jogo pelo usuário.

## Próximos passos
1. Fechar a instância antiga do `Main.exe` e copiar `I:\MuGlok-Dev\mu-glok\client-crossplatform\Global Release\Main.exe` para `I:\MuGlok-Dev\run-pc-test\Main.exe`.
2. Validar ao vivo em Lorencia: textos transparentes, inventário/equipamentos/itens 3D, janela `C` e interação com NPCs (lojas, baú, quests, guardas).
3. Após confirmação visual do usuário, encerrar `TASK-010` e avançar para `TASK-007` (Android) / `TASK-008` (Launcher PC).

# Handoff de Sessão — MuGlok

## Estado
Revisão completa do cliente PC (`a8cc2a2`) concluída em `2026-12-09`, compilada (`MSBUILD_EXIT=0`, SHA-256 `C3E8A2492795D2DF76145884D6424D89E2037086BC03630592D2149568577730`) e copiada com sucesso em `I:\MuGlok-Dev\run-pc-test\Main.exe` (`STAGING_COPY=OK`). Servidor OpenMU local rodando e escutando em `44405`, `45901` e `5080` com proteções anti-crash de NPCs (`89/89` testes passando).

## Concluído
- Correções de transparência de textos (`RenderColor` + `CUIRenderTextOriginal`) (`2a55632`).
- Correções de inventário, slots de equipamento, grade de itens, janelas e checagem de pacote `0x31` (`409d2af`).
- Restauração completa do HUD clássico Season 6 (`NewUIMainFrameWindow.cpp`/`.h`): `newui_menu01/02/03`, orbes HP/MP com clamp `[0,1]`, `RenderGuageSD()` reativada e sem `480.f` fixo, barra AG, barra de XP na base (`629px`), 4 botões de menu (`38×42`), poções `Q/W/E/R` e barra de skills `1–5` + skill atual (`a8cc2a2`).
- Correção final de `RenderImageA` e `RenderImage(..., su, sv, color)` em `NewUICommon.cpp`, botões/Zen/guard de slot `-1` em `NewUIMyInventory.cpp`, `newui_party_x.tga` em `NewUIPartyListWindow.cpp` e carga condicional em `NewUICharacterInfoWindow.cpp` (`a8cc2a2`).
- Staging atualizado em `I:\MuGlok-Dev\run-pc-test\Main.exe` (`C3E8A249...`).

## Em andamento
- Validação manual pelo usuário em Lorencia com o novo `Main.exe` (`a8cc2a2`).

## Próximos passos
1. Abrir `I:\MuGlok-Dev\run-pc-test\Main.exe` e validar ao vivo: HUD (vida, mana, SD, AG, XP, botões, Q/W/E/R, 1–5), Inventário, texturas dos itens 3D, textos sem fundo branco e NPCs.
2. Caso algum item ou tela específica ainda apresente anomalia visual, inspecionar com print + `MuError.log` da nova build.
3. Após validação positiva, encerrar `TASK-010` e avançar para `TASK-007` (Android) / `TASK-008` (Launcher PC).

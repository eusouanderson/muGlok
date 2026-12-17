# Kit de Partida de Design — Interface do Cliente MU Season 6 (MU ALL SEASONS)

> Documento de referência para iniciar o redesign visual da interface.
> Levantamento por leitura do código/staging em 2026-12-17 (nenhum arquivo do cliente foi alterado).
> A auditoria completa, componente a componente, está registrada como `TASK-084`–`TASK-099` em
> `PROJECT_MEMORY/BACKLOG.md` — este kit é o resumo executivo para começar a desenhar já.

## 1. O que existe hoje — mapa das janelas

A interface é o sistema **NewUI**: **88 arquivos `NewUI*.cpp`** em `client-crossplatform/source/`,
um por janela/painel, gerenciados por `NewUIManager` (abertura, foco, ordem de desenho).
Cada janela é uma classe C++ com `Render*` (desenho) e `UpdateMouseEvent`/`UpdateKeyEvent` (interação),
desenhando com **slots de textura** (`_TextureIndex.h`, ex.: `BITMAP_TITLE+20`).

### 1.1 HUD principal (em jogo)

| Sistema | Arquivo | Função |
|---|---|---|
| Barra inferior principal (HP/MP/SD/AG, XP, zen, botões) | `NewUIMainFrameWindow.cpp` | HUD central inferior |
| Informações do topo (nome, coordenadas, localização) | `NewUIHeroPositionInfo.cpp` | HUD superior |
| Barra de skills / atalhos | `NewUIHotKey.cpp` | skills 1-9/QWER, cooldowns |
| Minimapa | `NewUIMiniMap.cpp` | mapa pequeno |
| Chat (mensagens + digitação) | `NewUIChatLogWindow.cpp`, `NewUIChatInputBox.cpp` | comunicação |
| Nome sobre personagem/NPC | `NewUINameWindow.cpp` | labels no mundo |
| Buffs ativos | `NewUIBuffWindow.cpp` | ícones de buff |

### 1.2 Inventário e equipamentos

| Sistema | Arquivo |
|---|---|
| Inventário do personagem (slots, equipados, drag&drop) | `NewUIMyInventory.cpp`, `NewUIInventoryCtrl.cpp`, `NewUIItemMng.cpp` |
| Baú pessoal | `NewUIStorageInventory.cpp` |
| Chaos Machine (mix) | `NewUIMixInventory.cpp` |
| Loja pessoal (sua/venda) | `NewUIMyShopInventory.cpp`, `NewUIPurchaseShopInventory.cpp` |
| Loja de NPC | `NewUINPCShop.cpp` |
| Tooltip/explicação de item | `NewUIItemExplanationWindow.cpp`, `NewUIItemEnduranceInfo.cpp`, `NewUISetItemExplanation.cpp` |

### 1.3 Personagem e status

| Sistema | Arquivo |
|---|---|
| Janela do personagem (tecla C): Str/Agi/Vit/Ene/Cmd, botões `+`, ataque/defesa/velocidade | `NewUICharacterInfoWindow.cpp` |
| Master Level | `NewUIMasterLevel.cpp` |
| Pet | `NewUIPetInfoWindow.cpp` |

### 1.4 Skills e combate

- Hotbar: `NewUIHotKey.cpp`; barra rápida/comandos: `NewUIQuickCommandWindow.cpp`, `NewUICommandWindow.cpp`
- Seleção de alvo e nome: `NewUINameWindow.cpp`
- (Lógica de skill/cooldown fica fora da janela, em `SkillManager.cpp`/`ZzzInterface.cpp` —
  a auditoria de interface cobre o desenho/estados, não a regra.)

### 1.5 Chat e comunicação

- Log + campo de digitação: `NewUIChatLogWindow.cpp`, `NewUIChatInputBox.cpp`
- Canais e mensagens são desenhados pela própria janela de chat (detalhes por componente na auditoria).

### 1.6 Party, guild e social

`NewUIPartyInfoWindow.cpp`, `NewUIPartyListWindow.cpp`, `NewUIFriendWindow.cpp`,
`NewUIGuildInfoWindow.cpp`, `NewUIGuildMakeWindow.cpp`, `NewUIGroup.cpp`.

### 1.7 Mapas e navegação

Minimapa (`NewUIMiniMap.cpp`); mapa completo/seleção via comandos de warp
(`NewUIMoveCommandWindow.cpp`) — inventário fino na auditoria (`TASK-087`/§4G).

### 1.8 Lojas e comércio

Loja de NPC (`NewUINPCShop.cpp`), troca entre jogadores (`NewUITrade.cpp` — layout clássico S6
restaurado na TASK-036), mercado unificado (`NewUIUnitedMarketPlaceWindow.cpp`),
loja de moedas da sorte (`NewUIExchangeLuckyCoin.cpp`, `NewUIRegistrationLuckyCoin.cpp`, `NewUILuckyItemWnd.cpp`),
baú (`NewUIStorageInventory.cpp`).

### 1.9 Sistemas, eventos e telas iniciais

- **Configuração:** `NewUIOptionWindow.cpp`
- **Menu do jogo:** `NewUIWindowMenu.cpp` (ESC), ajuda: `NewUIHelpWindow.cpp`
- **Mensagens/confirmações:** `NewUIMessageBox.cpp`, `NewUICommonMessageBox.cpp`, `NewUICustomMessageBox.cpp`
- **Quests:** `NewUIMyQuestInfoWindow.cpp`, `NewUIQuestProgress*.cpp`, `NewUINPCQuest.cpp`
- **Eventos (um arquivo por sistema):** `NewUIBloodCastle*`, `NewUIEnterDevilSquare`, `NewUICursedTemple*`,
  `NewUIChaosCastleTime`, `NewUICryWolf`, `NewUIKanturuEvent`, `NewUISeigeWarfare`/`NewUISiegeWar*`,
  `NewUIDuel*`, `NewUIDoppelGanger*`, `NewUIBattleSoccerScore`, `NewUIGensRanking`, `NewUICastleWindow`,
  `NewUICatapultWindow`, `NewUIGatemanWindow`, `NewUIGateSwitchWindow`, `NewUIEmpireGuardian*`,
  `NewUIGuardWindow`, `NewUIGoldBowman*`, `NewUIPCPoint`
- **Seleção de servidor/personagem, login, criação de personagem:** desenhadas fora do NewUI
  (`ZzzScene.cpp` — `NewRenderLogInScene`, `CharMakeWin.cpp`) — incluídas na auditoria (§4J).

### 1.10 Componentes compartilhados (mexer aqui afeta todas as telas)

| Componente | Arquivo | Uso |
|---|---|---|
| Botão padrão | `NewUIButton.cpp` | botões de todas as janelas |
| Desenhos comuns (fundos, molduras, checkboxes) | `NewUICommon.cpp` | base visual reutilizada |
| Scrollbar | `NewUIScrollBar.cpp` | listas longas |
| Campo de texto | `NewUITextBox.cpp` | entrada de texto |
| Números renderizados | `NewUIRenderNumber.cpp` | zen/quantidades grandes |
| Janela deslizante/genérica | `NewUISlideWindow.cpp` | painéis auxiliares |
| Diálogo de NPC | `NewUINPCDialogue.cpp` | falas de NPC |

## 2. Resolução e escala — a regra do canvas de design

- **Altura virtual fixa: 480px.** A taxa de escala da UI é `altura / 480` e a largura virtual é
  `largura / taxa` — o cliente desenha **sempre** num canvas de 480px de altura; telas mais largas
  só ganham área nas laterais (`CWideScreen`), nada estica nem encolhe desproporcionalmente.
- **Desenha pensando em 480px de altura.** Mockups de referência recomendados: `800×600` (padrão),
  `1920×1080` e `3440×1440` (ultrawide do autor).
- Tabela canônica de resoluções `0..17` (nunca renumerar; fonte da verdade é o `client_runtime.ini`
  ao lado do `Main.exe`, não o registro do Windows) — detalhe e fluxo em
  [`CLIENT_RESOLUTION.md`](./CLIENT_RESOLUTION.md):
  `0:640×480  1:800×600 (default)  2:1024×768  3:1280×960  4:1360×768  5:1440×900  6:1600×900
   7:1680×1050  8:1920×1080  9:1280×720  10:1366×768  11:1280×1024  12:1600×1200  13:1920×1200
   14:2560×1440  15:3440×1440  16:3840×2160  17:2560×1080`

## 3. Formatos de textura aceitos pelo cliente

- Texturas de interface vivem em `Data\Interface\` nos formatos **`.OZJ`** e **`.OZT`**
  (no staging atual há centenas, ex.: `backpanel0.ozt`…`backpanel13.ozt`, `accept_box01.OZJ`).
- **`.OZJ` = JPEG com header de 24 bytes duplicado.** É o único caminho de JPEG que o loader abre
  (`CGlobalBitmap::OpenJpeg` em `client-crossplatform/source/GlobalBitmap.cpp`); **JPG puro falha**
  e renderiza quad branco/tela branca (erro clássico já corrigido no rebranding — ver TASK-026).
- `.OZT` é o formato legado criptografado (TGA-based); para arte nova, gerar `.OZJ`.
- Cada elemento visual ocupa um **slot numérico** em `_TextureIndex.h` (`BITMAP_...`); trocar a arte
  mantendo slot + dimensões = zero código. Slot novo ou dimensão nova = código C++ na janela.

## 4. Fontes e textos

- Sistema legado em `client-crossplatform/source/CreateFont.cpp/.h` e parser
  `CGFxFontConfigParser.cpp/.h`; textos das janelas NewUI usam esse sistema de fontes bitmap/render.
- Strings de texto do jogo vêm dos arquivos de localização (`Data\Local\..._eng.bmd`, `Text.bmd`),
  não das texturas — **não desenhar texto dentro da imagem** quando o elemento precisa de texto dinâmico
  (nomes, valores, mensagens são desenhados em runtime sobre a arte).

## 5. Assets All Seasons já existentes (reaproveitar como referência de estilo)

Pasta **real** (não junction) no staging, já servida pelo patcher de atualizações:

```text
I:\MuGlok-Dev\run-pc-test\Data\AllSeasons\
  lo_allseasons.OZJ          (loading/boot principal)
  lo_as_back4.OZJ … lo_as_back9.OZJ   (mosaico de fundo do título, 6 tiles)
  lo_logo_allseasons.OZJ     (emblema MU ALL SEASONS)
  (+ os .jpg fontes de cada um, só para referência — o cliente lê os .OZJ)
```

Identidade atual: fundo épico + emblema "MU ALL SEASONS" (assets-fonte em `image/` na raiz do repo).

## 6. Onde colocar a arte nova — e o alerta das junctions

- ✅ **Seguro:** `I:\MuGlok-Dev\run-pc-test\Data\AllSeasons\` (pasta real; criar subpasta própria
  do redesign, ex.: `Data\AllSeasons\UI\`, e registrar carregamento no código apenas quando houver aprovação).
- 🚨 **Perigo confirmado (2026-12-17):** `Data\Interface\` e `Data\Custom\` do staging são
  **junctions para `I:\Cliente ME - Medium\Data\...`**. Escrever nelas **altera o cliente de exemplo**.
  Antes de substituir qualquer textura de UI existente, isolar a pasta como cópia real
  (mesmo procedimento já feito em `Data\Local` e `Data\Player`).
- `Data\Custom\` contém arte custom herdada (`InterfaceBar.ozt`, `newui_skillbox2.OZJ`, `skill_render.ozt`,
  `Main_Skillbox.ozt`, `FontTest.tga`, pastas `Interface/`, `Party/`, `Effects/`…) — inventariar antes de reutilizar.

## 7. Restrições técnicas que o design precisa respeitar

1. **Troca de imagem ≠ redesenho de tela.** Mesma textura/slot/dimensão: zero código.
   Novo layout, novo painel ou nova posição: código na classe `NewUI*` da janela (uma a uma).
2. **Estados visuais precisam existir na arte:** normal, hover, clique, desabilitado e selecionado
   são regiões/frames desenhados pelo código — entregar a arte já fatiada por estado.
3. **Texto é runtime:** nomes/valores/mensagens não vão dentro da imagem (§4).
4. **Escala 480h:** nada de mockup em altura física; converter a arte final para o canvas virtual
   (480 de altura) e conferir em `800×600` e ultrawide.
5. **Android:** a taxa da NewUI no Android é sincronizada pelas mesmas constantes
   (`SyncSeason3BScreenRates`) — layout funciona igual; arte nova vale p/ PC e Android.
6. **Build/deploy do cliente:** arte em `Data\AllSeasons\` entra no manifesto do patcher (porta 8088);
   `Main.exe` novo exige MSBuild single-worker (`/m:1`) — ver skill `mu-wsl-windows-build`.
7. **Não misturar ambientes:** staging de teste é `I:\MuGlok-Dev\run-pc-test\`;
   o repositório guarda só código/fontes versionáveis — **nunca commitar assets proprietários** (licenças).

## 8. O que a auditoria completa ainda detalha (antes do redesign final)

Registrado como `TASK-084`–`TASK-099` (somente leitura; execução mediante autorização etapa a etapa):

- Ficha técnica por componente: arquivo/classe/funções de render e interação, dependências,
  texturas/fontes usadas, **dimensões e posições atuais**, sistema de coordenadas, estados e animações (§5 → TASK-092).
- Diagnóstico visual/UX item a item (§6 → TASK-093) e componentes compartilhados/riscos (§7 → TASK-094).
- Resolução/escala aprofundada (§8 → TASK-095) e inventário completo de assets (§9 → TASK-096).
- Matriz de modernização por componente: reconstrução completa × redesign × reavaliação técnica ×
  reutilização, com prioridade e complexidade (§10/§11 → TASK-097/098).
- Mapa hierárquico de todas as interfaces e relatório final com contagens evidenciadas (§12 → TASK-099).

## 9. Checklist rápido para começar a desenhar

- [ ] Confirmar a identidade visual-alvo a partir dos assets All Seasons (§5).
- [ ] Desenhar os mockups no canvas **480h** (§2), conferindo `800×600` e `3440×1440`.
- [ ] Para cada elemento: fatiar por estado (normal/hover/clique/disabled/selecionado) (§7.2).
- [ ] Exportar cada textura final como **`.OZJ`** (header 24B + JPEG) para `Data\AllSeasons\...` (§3/§6).
- [ ] Não escrever em `Data\Interface\`/`Data\Custom\` antes de isolar as pastas (§6).
- [ ] Identificar componentes compartilhados antes de redesenhar botões/fundos (§1.10).
- [ ] Aguardar/consultar as fichas da auditoria (TASK-092+) antes de fechar medidas por janela (§8).
- [ ] Nenhuma implementação no cliente sem aprovação explícita (governança TASK-080).

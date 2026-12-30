# Auditoria Completa de Botões, HUDs e Arquitetura Arrastável (PC & Android)

> **Data da auditoria:** `2026-12-30`  
> **Escopo:** Mapeamento real do código-fonte atual (`client-crossplatform/`) para futuro redesign visual e implementação de **HUD arrastável com ativar/desativar por widget** no PC (`Main.exe`) e no Android (`APK`).  
> **Estado:** Documento de auditoria e arquitetura (nenhuma alteração de código C++/C# aplicada nesta etapa).

---

## 1. Telas Pré-Jogo (PC & Android)

Na etapa de pré-jogo, o cliente PC utiliza janelas legadas baseadas em `CWin`/`CButton`/`CSprite`, enquanto o Android utiliza renderização Obsidian & Antique Gold definida em `MobilePreGameLayout.{h,cpp}` e `MobilePreGameUi.{h,cpp}`.

| Tela / Arquivo | Botões / Controles Reais | Motor Visual Atual | Observações para Redesign / Drag |
| :--- | :--- | :--- | :--- |
| **`ServerSelWin.cpp`** | Abas de grupos de servidor (até `kPreGameMaxGroups = 21`), cards/salas de servidor (até `kPreGameMaxRooms = 16`), barra de carga (`DrawLoadBar`). | PC: sprites legados · Android: `MobilePreGameUi` (`DrawObsidianCard` / `DrawGoldButton`). | Não arrastável (fluxo modal de entrada); bom candidato a ícones de status PvP/lotação e glow dourado sutil. |
| **`LoginWin.h/.cpp`** | Inputs `Usuario` e `Senha`, toggle `[ ] Lembrar login`, botão `[Criar Conta]`, `OK/Conectar`, `Cancelar/Voltar`. No **modo Cadastro**: `Usuario`, `Senha`, `Confirmar`, status, `Criar`, `Voltar`. | PC: `CButton` clássico **ou** `HasCustomLoginTextures()` + card Obsidian & Gold no modo cadastro · Android: `ComputeLoginDialogLayout` / `ComputeRegisterDialogLayout`. | Unificar visual de Login + Cadastro em ambos os temas PC e Android usando os mesmos design tokens. |
| **`LoginMainWin.cpp`** | Botões inferiores `Menu` e `Créditos` (`LoginBottomBarLayout`: `menu_btn`, `credit_btn`). | PC: `CButton` legado · Android: `DrawGoldButton`. | Manter ancorado no rodapé respeitando safe areas. |
| **`CharSelMainWin.cpp`** | `Criar`, `Menu`, `Conectar`, `Deletar`, badge de info (`CharSelBarLayout`). | PC: `CButton` legado · Android: `DrawGoldButton` / `DrawObsidianPanel`. | Alinhar espaçamento e ícones temáticos (espada/escudo/lixeira). |
| **`CharMakeWin.cpp`** | Botões de seleção de classe (até `kPreGameMaxClasses = 16` em 2 colunas de 8 no Android), campo `Nome`, `OK`, `Cancelar`, painel de atributos/descrição (`CharMakeLayout`). | PC: `CButton` legado · Android: `MobilePreGameUi`. | Ótimo candidato a retratos/ícones de classe reais por atlas. |
| **`SysMenuWin.cpp`** | Card de menu do sistema com 4 botões (`SysMenuLayout.buttons[4]`: Sair, Servidor, Opções, Fechar). | PC: `CButton` legado · Android: `DrawObsidianCard`. | Modal centralizado (não arrastável). |
| **`MsgWin.cpp`** | Pop-ups de confirmação/aviso com `OK`, `Cancelar` e campo de input opcional (`MsgWinLayout`). | PC: `CButton` legado · Android: `DrawObsidianCard`. | Padronizar hierarquia visual (primário dourado, secundário obsidiana, perigo carmesim). |

---

## 2. HUD Principal e Janelas In-Game (PC & Compartilhado `NewUI*`)

Todas as interfaces in-game são registradas em `CNewUISystem` (`NewUISystem.h/.cpp`) e posicionadas hoje majoritariamente por coordenadas fixas ou `GWidescreen.WidescreenPosX1` / `WidescreenPosX2`.

### 2.1 `NewUIMainFrameWindow.{h,cpp}` — Barra Principal
| Grupo | Elementos / Botões | Posição / Identificador | Notas |
| :--- | :--- | :--- | :--- |
| **Botões de Menu** | `Character Info`, `Inventory`, `Guild/Friend`, `Party/Window`, `CashShop` (PC, `#ifndef __ANDROID__`) | `m_BtnChaInfo`, `m_BtnMyInven`, `m_BtnGuild`, `m_BtnParty` (`MAINFRAME_BTN_*`) | Em Classic HUD: 38×42px em `frame_cx + 488..602`. Bom alvo para skin Obsidian & Gold + ícones HD. |
| **Poções Rápidas** | Slots `Q`, `W`, `E`, `R` (`HOTKEY_Q..HOTKEY_R`) | `CNewUIItemHotKey` (`x = 10 + i*38` no Classic) | Já corrigido em `TASK-253` (`PotionHotkeyPolicy.h`, sentinela `0xFF`). Ótimo candidato a widget arrastável independente. |
| **Barra de Skills** | Skill ativa + `SKILLHOTKEY_COUNT = 10` (`1..0`) + lista expansível de skills | `CNewUISkillList` (`m_iHotKeySkillType[10]`) | Pode virar widget arrastável e configurável (horizontal/vertical). |
| **Barras de Status** | HP (`Life`), MP (`Mana`), AG, SD, EXP (64-bit / `InfiniteLevelStore`) | `RenderLifeMana()` / `RenderGuageAG()` / `RenderGuageSD()` / `RenderExperience()` | Possui modo Moderno (`EnhancedUiStyle`) e Clássico. |
| **Indicadores Discretos** | Badge `Mapa (X, Y)` (`RenderDiscreetCoordsBadge`, `TASK-252`) e texto `FPS: xx.x` | Acima da barra principal (`frame_cx + 4`, `frame_cy - 15` e `frame_cx + 572..580`) | **Excelentes candidatos** a widgets individuais com toggle ON/OFF e arraste livre. |

### 2.2 `NewUIOptionWindow.{h,cpp}` — Opções (`ESC`)
- **Abas:** `Geral` (clássico), `Visual` (Enhanced: Remaster ON/OFF, HUD Clássico/Moderno, Neblina, Fumaça, Partículas, Brilho), `Auto` (atalhos rápidos de Auto Attack/Loot + botão `Config. / Filtro Itens` no PC).
- **Botões:** `m_BtnClose` (`Fechar`), `X`, toggles de som/música/auto-attack/whisper/slide-help, sliders de volume e escala.
- **Melhoria futura:** adicionar aqui (aba `Visual` ou nova aba `HUD`) o botão **"Editar Layout do HUD"**.

### 2.3 `Platform/Win32AutoHelperUi.{h,cpp}` — Modal `AUTO ATAQUE & AUTO LOOT` (PC)
- **Abas:** `AUTO ATAQUE` (`tab 0`), `AUTO LOOT` (`tab 1`).
- **Controles:** botão `X`, toggles (`Auto Attack`, `Usar Skill Selecionada`, `Modo PvP`, `Auto HP (Q)`), botões `-/+` (`Alcance de Ataque`, thresholds), filtros de loot por categoria e caixa de texto de nome de item customizado.
- **Status visual:** já usa Obsidian & Antique Gold procedural. Excelente candidato para arraste pela barra de título.

### 2.4 `NewUIMyInventory.{h,cpp}` & `NewUIStorageInventory.{h,cpp}`
- **Botões PC:**
  - Inventário: `m_BtnRepair`, `m_BtnExit`, `m_BtnMyShop`, `m_BtnPrev`, `m_BtnNext` (extensões).
  - Baú: `m_abtn[MAX_BTN]` (depósito/saque Zen, trancar/destrancar baú, fechar).
- **Botões Touch Android (adicionados em `TASK-244`):**
  - Barra de ação contextual: `GUARDAR`, `PEGAR`, `EQUIPAR`, `DESEQUIP`, `MOVER`, `CANCELAR` (além de *hold-to-pick* `>= 250ms` e arrasto).
- **Redesign futuro:** substituir retângulos de texto por botões Nine-Slice com ícone + rótulo curto.

### 2.5 Outras Janelas In-Game Relevantes (`NewUI*`)
| Janela / Arquivo | Botões / Controles Auditados | Posicionamento Atual | Arrastável Hoje? |
| :--- | :--- | :--- | :--- |
| **`NewUICharacterInfoWindow.{h,cpp}`** | `m_BtnStat[0..4]` (`+` atributos), `m_BtnExit`, `m_BtnQuest`, `m_BtnPet`, `m_BtnMasterLevel`. | Ancorado à direita (`SetPos`) | Não (estático) |
| **`NewUILegacyTreeWindow.{h,cpp}`** | Abas `ARVORE`/`CHEFES`, 7 filtros de ramo, 30 nós clicáveis, `Evoluir`, `Resetar` (confirmação dupla), `Fechar`. | Centralizado (`ComputeWindowRect`) | Não (modal) |
| **`NewUIChatInputBox.{h,cpp}`** | 4 canais (`Normal`, `Party`, `Guild`, `Gens`), `Block Whisper`, `System`, `ChatLog`, `Frame`, `Resize`, `Transparency`, botão Android **`ENVIAR`**. | Ancorado acima da barra inferior | Não (fixo) |
| **`NewUIChatLogWindow`** | Área de histórico de mensagens + scroll/resize. | Acima do `ChatInputBox` | Parcial (resize) |
| **`NewUIBuffWindow`** | Ícones de buffs/debuffs ativos. | Topo (`SetPos(iScreenWidth)`) | Não — **ótimo widget arrastável!** |
| **`NewUIPartyListWindow`** | Lista compacta de HP/status da party. | Lateral (`SetPos(iScreenWidth)`) | Não — **ótimo widget arrastável!** |
| **`NewUIItemEnduranceInfo`** | Alertas de durabilidade baixa dos equipamentos. | Lateral (`SetPos(iScreenWidth)`) | Não — **ótimo widget arrastável!** |
| **`NewUICommandWindow.{h,cpp}`** | `m_BtnCommand[MAX_COMMAND_BTN]` (Trade, Buy, Party, Guild, Follow, Duel, etc.) + `m_BtnExit`. | Ancorado à direita | Não |
| **`NewUIMiniMap.{h,cpp}`** | `m_BtnExit`, `m_BtnToolTip`, marcadores de NPCs/party. | Canto/overlay | Não — **ótimo widget arrastável + toggle!** |
| **`NewUIMoveCommandWindow`** | Lista clicável de mapas (`M` / `/move`). | Fixo | Não |
| **`NewUINPCShop.{h,cpp}`** | `m_BtnRepair`, `m_BtnRepairAll`, fechar. | Painel esquerdo | Não |
| **`NewUIMixInventory.{h,cpp}`** | `m_BtnMix` (Chaos Machine), fechar. | Painel esquerdo | Não |
| **`NewUIGuildInfoWindow.{h,cpp}` / `NewUIGuildMakeWindow`** | Abas, membros, aliança, sair, criar guild, fechar. | Painel direito | Não |
| **`NewUIPurchaseShopInventory.{h,cpp}`** | Botões de compra/fechar. | Painel esquerdo | Não |
| **Eventos / Siege (`NewUI*`)** | `NewUICastleWindow`, `NewUICatapultWindow`, `NewUIDoppelGangerWindow`, `NewUIDuelWatchWindow`, `NewUIEmpireGuardianNPC`, `NewUIGatemanWindow`, `NewUIGateSwitchWindow`, `NewUIGuardWindow`, `NewUIUnitedMarketPlaceWindow`, `NewUIEnterDevilSquare`, `NewUIBloodCastleEnter`, `NewUICursedTempleEnter`, `NewUIExchangeLuckyCoin`, `NewUIKanturuEvent`, `NewUISiegeWarBase`, `NewUISiegeWarCommander`. | Fixos / `WidescreenPosX*` | Não (janelas de NPC/evento pontuais) |

---

## 3. HUD Mobile Android Completo (`Platform/MobileControls/`)

O Android possui um sistema centralizado e limpo em `MobileHudLayout.h/.cpp` com **`kMaxHudButtons = 64`**, **58 `HudButtonId` reais** + **Joystick Virtual**, estilizados por `MobileHudStyle.h` (**6 paletas**: `ObsidianGold`, `CrimsonBattle`, `SapphireIce`, `EmeraldForest`, `AmethystRoyal`, entre outras).

### 3.1 Controles Principais de Gameplay
| `HudButtonId` | Rótulo | Tamanho Base (`* scale`) | Função | Pode Ocultar? | Arrastável (Futuro)? |
| :--- | :--- | :--- | :--- | :--- | :--- |
| *(Joystick)* | Analógico | raio `48px` (knob `19px`) | Movimentação (fixo ou flutuante) | Sim (se usar tap-to-walk) | Sim |
| `AttackSkill` | `ATK` | `60 × 60` | Ataque básico / skill equipada | Não (ou só com aviso) | Sim |
| `TargetCycle` | `TGT` | `38 × 38` | Alternar / travar alvo próximo | Sim | Sim |
| `LootPickup` | `LOOT` | `38 × 38` | Coletar item/zen próximo | Sim | Sim |
| `SkillSlot1..4` | `S1..S4` | `34 × 34` (cada) | Atalhos rápidos de habilidade | Sim (cluster ou individual) | Sim |
| `PotionQ..R` | `Q`, `W`, `E`, `R` | `32 × 32` (cada) | Poções HP, MP, Antidote, SD | Sim (cluster ou individual) | Sim |
| `MenuToggle` | `MENU` | `52 × 30` | Abre/fecha drawer de atalhos | **Não (botão crítico de resgate)** | Sim |
| `ChatOpen` | `CHAT` | `52 × 30` | Abre caixa de chat | Sim | Sim |
| `CloseActivePanel` | `FECHAR` | `62 × 30` | Fecha painel aberto à direita (contextual) | Contextual | Sim |

### 3.2 Drawer de Atalhos (16 Botões — `menu_expanded_`)
| Linha | `HudButtonId` | Rótulo | Função |
| :--- | :--- | :--- | :--- |
| **Linha 1** | `ShortcutGuild`, `ShortcutParty`, `ShortcutCharacter`, `ShortcutInventory`, `ShortcutMinimap`, `ShortcutMap` | `GLD`, `PTY`, `CHAR`, `INV`, `MINI`, `MAP` | Abre Guild, Party, Character (`C`), Inventário (`I`), Minimapa, Move (`M`). |
| **Linha 2** | `ShortcutSystemMenu`, `ShortcutCamReset`, `ShortcutCtrlPvp`, `ShortcutAltNames`, `ShortcutAutoAttack`, `ShortcutCommand` | `ESC`, `CAM`, `PVP`, `ALT`, `AUTO`, `CMD` | Menu ESC, reset câmera, modo PvP (`Ctrl`), nomes/HP (`Alt`), Auto Attack, Comandos (`D`). |
| **Linha 3** | `ShortcutSmartHunt`, `ShortcutHudStyle`, `ShortcutAutoLoot`, `ShortcutLegacyTree` | `HUNT`, `HUD`, `LOOT`, `LEG` | Smart Hunt, Customizador de HUD, Painel Auto-Loot, Árvore do Legado (`T`). |

> **Nota para redesign:** No futuro, substituir os rótulos de texto (`GLD`, `INV`, `CHAR`, etc.) por **ícones vetoriais/atlas medievais** com tooltip/subtítulo discreto e opção de mostrar apenas os atalhos que o usuário ativar.

### 3.3 Painel Customizador de HUD (17 Botões)
- `CustomizerSizeDown/Up` (`-`/`+` tamanho HUD)
- `CustomizerFontDown/Up` (`-`/`+` tamanho fonte)
- `CustomizerZoomDown/Up` (`-`/`+` zoom UI)
- `CustomizerOpacityDown/Up` (`-`/`+` opacidade)
- `CustomizerColor0..5` (6 swatches de paleta `HudColorTheme`)
- `CustomizerJoyMode` (`JOY` fixo/flutuante)
- `CustomizerReset` (`PADRAO`)
- `CustomizerClose` (`OK`)

### 3.4 Painel Auto-Loot (11 Botões)
- `AutoLootMasterToggle` (`AUTO LOOT`)
- `AutoLootCat0..8` (`Zen`, `Joias`, `Excelentes`, `Ancient`, `Pocoes`, `Equipamentos`, `Livros/Orbs`, `Evento/Box`, `Pegar Tudo`)
- `AutoLootClose` (`OK`)

---

## 4. Diagnóstico dos 3 Motores Visuais Atuais & Unificação para Redesign

Hoje os botões do projeto são renderizados por **3 caminhos diferentes**:

1. **`CNewUIButton` (sprites TGA/JPG legados):** usado por todas as janelas `NewUI*` clássicas. Depende de texturas fatiadas em `Data/Interface/`. Difícil recolorir dinamicamente ou redimensionar sem borrar.
2. **`EnhancedUiStyle` (procedural Obsidian & Antique Gold):** usado em `MainFrame` moderno, `Options` visual, `LegacyTree` e `Win32AutoHelperUi`. Visual limpo e leve, sem depender de arquivos extras em `Data/`.
3. **`MobileHudOverlay` + `MobileHudStyle.h` (geométrico + 6 paletas):** usado nos botões touch Android. Excelente para escala e troca de cor dinâmica, mas ainda baseado em retângulos/círculos com texto puro (`ATK`, `INV`, `GLD`).

### Estratégia recomendada para o redesign futuro
Criar uma camada fina e compartilhada **`UiSkinRenderer`** (compatível com Windows GL e Android GLES2):
- **Nine-Slice (9-fatias):** 1 única textura pequena (ex.: `64×64` ou `128×128`) de moldura chanfrada medieval metálica/dourada que escala para qualquer tamanho de botão sem distorcer bordas.
- **Atlas de Ícones (`icons_hud.png/.tga`, grade `8×8`):** ícones nítidos para Espada (`ATK`), Alvo (`TGT`), Bolsa (`INV`), Mão/Saco (`LOOT`), Elmo (`CHAR`), Escudo (`GLD`), Grupo (`PTY`), Pergaminho (`CMD`), Mapa (`MAP`), Árvore (`LEG`), Engrenagem (`ESC/HUD`), Poções (`Q/W/E/R`), etc.
- **Design Tokens unificados:** reutilizar as 6 paletas de `MobileHudStyle.h` + `EnhancedUiStyle.h` tanto no PC quanto no Android.
- **Benefício:** zero alteração nas hitboxes ou na lógica dos botões — apenas troca da camada de pintura.

---

## 5. Arquitetura de HUD Arrastável + Ativar/Desativar por Widget

### 5.1 Modelo de Dados (Independente de Resolução)

Cada widget (não cada sub-botão interno de um modal) recebe um identificador estável `HudWidgetId` e é salvo com **coordenadas normalizadas (`0.0..1.0`)** relativas à *safe area* — assim o mesmo layout funciona em celular `1920×1080`, tablet `4:3`, monitor `1280×720` ou ultrawide `3440×1440`:

```cpp
struct HudWidgetPlacement
{
    uint16_t widget_id = 0;   // Ex.: Joystick, AttackBtn, PotionCluster, CoordsBadge, BuffBar, PartyList...
    bool visible = true;      // Usuário pode ativar/desativar (exceto widgets críticos)
    bool locked = false;      // Impede arraste acidental fora do modo edição
    float norm_x = 0.0f;      // Posição horizontal normalizada (0.0 = esquerda segura, 1.0 = direita segura)
    float norm_y = 0.0f;      // Posição vertical normalizada (0.0 = topo seguro, 1.0 = base segura)
    float scale = 1.0f;       // Escala individual (0.65 .. 1.60)
    float opacity = 1.0f;     // Multiplicador de opacidade individual (0.20 .. 1.00)
};
```

### 5.2 Fluxo do "Modo de Edição de HUD"

```mermaid
flowchart TD
    A["Usuario clica em 'Editar Layout' (ESC -> Opcoes ou Painel HUD)"] --> B["Ativa HudEditMode = true"]
    B --> C["Congela cliques de combate/movimento no mundo"]
    C --> D["Renderiza grade discreta + contorno dourado em cada widget"]
    D --> E{"Interacao do usuario"}
    E -->|Arrasta widget| F["Atualiza norm_x/norm_y com clamp na safe area + snap 8px"]
    E -->|Toca/clica no widget| G["Seleciona widget na barra inspetora flutuante"]
    G --> H["Visivel ON/OFF | Tamanho -/+ | Opacidade -/+ | Resetar Widget"]
    E -->|Salvar| I["Persiste INI (PC) ou SharedPreferences (Android)"]
    E -->|Cancelar| J["Restaura snapshot anterior"]
    E -->|Resetar Tudo| K["Aplica preset padrao da plataforma"]
    I --> L["Sai do modo edicao e libera combate"]
    J --> L
```

### 5.3 Regras de Segurança & Usabilidade
1. **Proteção anti-softlock:** `MENU` (Android) e `ESC` / `MainFrame` (PC) **não podem** ser ocultados (`can_hide = false`).
2. **Clamping na *safe area*:** nenhum widget pode ser arrastado para fora da tela, atrás de notch ou da barra de navegação do Android.
3. **Widgets fantasmas no modo edição:** mesmo um widget com `visible = false` continua aparecendo semitransparente (25% opacidade + badge `OCULTO`) dentro do modo edição para que o usuário possa reativá-lo facilmente.
4. **Snap opcional:** encaixe suave a cada `8px` ou ao centro horizontal/vertical da tela.
5. **Persistência:**
   - **Android:** novas chaves `Widget.<Name>.{Visible,X,Y,Scale,Opacity}` no `MobilePreferencesStore` (`mobile_hud_prefs.ini` + `SharedPreferences` do `MuNativeActivity.java`).
   - **PC:** arquivo local `hud_layout.ini` (carregado pelo `Win32AutoHelper`/novo `HudLayoutStore` sem tocar no `client_runtime.ini`).
6. **Janelas nativas `NewUI*` no PC:**
   - Fase 1 (mais segura): tornar arrastáveis os widgets leves (`CoordsBadge`, `FpsBadge`, `BuffWindow`, `PartyListWindow`, `ItemEnduranceInfo`, `MiniMap`, `PotionCluster`, `Win32AutoHelperUi`).
   - Fase 2 (opcional): adicionar barra de título arrastável em janelas flutuantes (`CNewUIBase::SetPos(x, y)` respeitando `GWidescreen` e limites da tela).

---

## 6. Roadmap Sugerido (Incremental & Seguro)

| ID | Título | Escopo | Risco |
| :--- | :--- | :--- | :--- |
| **`TASK-254`** | `HudWidgetLayoutStore` (modelo + serialização INI + âncoras + testes C++17) | Compartilhado (PC & Android) | Baixo |
| **`TASK-255`** | Modo **"Editar Layout"** arrastável + toggle ON/OFF por widget no Android | `MobileHudLayout`, `MobileHudOverlay`, `MobileTouchRouter` | Médio |
| **`TASK-256`** | Modo **"Editar Layout"** + arraste de badges/widgets leves no PC | `NewUIMainFrameWindow`, `BuffWindow`, `PartyList`, `ItemEnduranceInfo`, `MiniMap`, `Win32AutoHelperUi` | Baixo/Médio |
| **`TASK-257`** | Camada `UiSkinRenderer` (Nine-Slice + atlas de ícones + tokens compartilhados) | `EnhancedUiStyle`, `MobileHudOverlay` | Baixo |
| **`TASK-258`** | Redesign visual dos botões Pré-Jogo, HUD Mobile e `MainFrame` com ícones medievais | Assets `icons_hud` + molduras Nine-Slice Obsidian & Antique Gold | Baixo |
| **`TASK-259`** | Perfis de layout (`PvE / Farm`, `PvP`, `Compacto`) + botão `Resetar Tudo` | `HudWidgetLayoutStore` + UI de Opções/HUD | Baixo |

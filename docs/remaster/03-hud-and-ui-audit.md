# 03 — Auditoria de HUD, Janelas e Escalabilidade

> **Referência cruzada:** Complementa [`../UI_DESIGN_START_KIT.md`](../UI_DESIGN_START_KIT.md) e [`../CLIENT_RESOLUTION.md`](../CLIENT_RESOLUTION.md).  
> **Base:** 88 arquivos `NewUI*.cpp` em `client-crossplatform/source/` + telas pré-jogo `CWin` + overlays modernos existentes (`MobileHudOverlay`, `MobilePreGameUi`, `Win32AutoHelperUi`).

---

## 1. Auditoria do HUD Principal (Seção 3.1)

| Indicador / Componente | Arquivo Real Atual | Estado Atual | Plano no Remaster | Status |
|---|---|---|---|---|
| Barra de Vida (HP) | `NewUIMainFrameWindow.cpp` | Globo/barra clássica S6 (código fixo `640×480`) | Orbe/barra refinada em metal escuro e vidro translúcido, pulso suave < 25% HP, número nítido com fonte escalada | `CONFIRMADO` |
| Barra de Mana (MP) | `NewUIMainFrameWindow.cpp` | Globo clássico azul | Orbe/barra combinando com HP, aviso discreto de mana insuficiente | `CONFIRMADO` |
| Barra de AG (Stamina) | `NewUIMainFrameWindow.cpp` | Barra fina amarela/roxa lateral | Barra horizontal/vertical nítida com leitura numérica em hover/config | `CONFIRMADO` |
| Barra de SD (Shield) | `NewUIMainFrameWindow.cpp` | Barra fina dourada lateral | Destacada em modo PvP; feedback sutil ao quebrar/recarregar escudo | `CONFIRMADO` |
| Barra de Experiência (XP) | `NewUIMainFrameWindow.cpp` | Faixa segmentada fina no rodapé | Faixa contínua metálica dourada com porcentagem/tooltip e suporte a Master XP | `CONFIRMADO` |
| Indicador de Nível | `NewUIHeroPositionInfo.cpp` / `NewUICharacterInfoWindow.cpp` | Mostrado na janela `C` e HUD topo | Badge compacto integrado ao cluster do jogador (`Lv. X` / Master `ML. Y`) | `CONFIRMADO` |
| Indicador de Zen | `NewUIMyInventory.cpp` / `NewUIStorageInventory.cpp` | Texto formatado dentro de Inventário/Baú | Formatação consistente (ex.: `1.250.000`) com cor por faixa (padrão clássico MU preservado) | `CONFIRMADO` |
| Indicador de Conexão / Latência | `Platform/Combat/CombatHudIndicators.cpp` (mobile) | Não há medidor nativo persistente de ping no HUD Win32 | Micro-indicador discreto de status/ping real (somente quando mensurável via heartbeat/RTT) | `PARCIALMENTE CONFIRMADO` |
| Buffs e Debuffs | `NewUIBuffWindow.cpp` | Grade fixa de ícones no topo direito | Ícones com moldura dourada (buff) / carmesim (debuff), agrupamento limpo, duração real quando disponível (`TASK-190`) | `CONFIRMADO` |
| Slots de Habilidades & Atalhos | `NewUIHotKey.cpp`, `NewUIMainFrameWindow.cpp`, `MobileHudOverlay.cpp` | Hotkeys `1-9` / `QWER` no PC; `S1..S4` + `Q..R` no Android | Moldura *Obsidian & Antique Gold*, borda ativa dourada, badge de quantidade limpo | `CONFIRMADO` |
| Indicadores de Cooldown | `SkillManager.cpp`, `MobileHudOverlay.cpp` | Overlay simples no slot | Varredura radial (sweep) + contador numérico em segundos com alto contraste | `CONFIRMADO` |
| Informações de Alvo (HP/Nome/Lv) | `NewUINameWindow.cpp` + `Platform/MonsterHealthBarStore.{h,cpp}` | **Já funcional!** Alimentado por pacote real OpenMU `0xC1 18 0xF3 0xE2` (TASK-213) | Estilizar card superior e barra flutuante no Design System *Obsidian & Antique Gold* | `CONFIRMADO` |
| Informações de Grupo (Party) | `NewUIPartyListWindow.cpp` | Lista compacta clássica na lateral | Cards compactos com mini-barra de HP real, nome, ícone de classe e destaque do líder | `CONFIRMADO` |
| Alertas de Combate | `NewUIChatLogWindow.cpp`, `ZzzEffectPoint.cpp` | Texto no chat + números de dano flutuantes | Números de dano com hierarquia clara (Normal/Crítico/Excelente/Miss/Block) + banners discretos não intrusivos | `CONFIRMADO` |
| Auto Attack & Auto Loot HUD | `Win32AutoHelperUi.cpp` (PC) e `MobileHudOverlay.cpp` (Android) | **Já implementado** na paleta *Obsidian & Antique Gold* (`TASK-225`, `TASK-229`) | Adotar como **referência oficial** e plugar nos componentes do `UIFramework` | `CONFIRMADO` |

---

## 2. Auditoria do Inventário e Equipamentos (Seção 3.2)

| Funcionalidade | Arquivo Atual | Estado | Observação de Compatibilidade | Status |
|---|---|---|---|---|
| Grid de Inventário (`8×8`) | `NewUIMyInventory.cpp`, `NewUIInventoryCtrl.cpp` | Funcional (PC + drag fix Android `TASK-216`) | Regras de espaço/movimento/pacotes intocadas | `CONFIRMADO` |
| Slots de Equipamento | `NewUIMyInventory.cpp` | 12 slots clássicos (elmo, arma, escudo, armadura, luva, calça, bota, asa, pet, anéis, colar) | Rearranjo visual com silhuetas sutis de fundo e feedback de slot inválido | `CONFIRMADO` |
| Tooltips & Cores | `UIControls.cpp` (`RenderTipTextList`), `NewUIItemExplanationWindow.cpp`, `NewUISetItemExplanation.cpp` | Cores restauradas (`TASK-100`) | Modernizar moldura escura/borda metálica e tipografia mantendo cores semânticas do MU | `CONFIRMADO` |
| Comparação de Atributos | Não existe | Extensão nova | Calcular delta client-side (ex.: `+12 Def`, `-3 Dmg`) ao passar mouse/selecionar item equipável vs slot atual | `NÃO IDENTIFICADO` |
| Destaque de Raridade | Cores de texto no tooltip | Parcial | Bordas/brilho discreto de slot por raridade (Normal / Excelente / Ancient / Socket / Joia) | `PARCIALMENTE CONFIRMADO` |
| Feedback Drag & Drop | `NewUIInventoryCtrl.cpp`, `MobileInventoryTouchPolicy.h` | Funcional | Realce verde (slot válido) / vermelho (ocupado/inválido) sob o item arrastado | `CONFIRMADO` |
| Itens Bloqueados / Durabilidade | `NewUIItemEnduranceInfo.cpp` | Alerta básico de durabilidade baixa | Ícone de cadeado sutil para item bloqueado e borda âmbar/vermelha em durabilidade crítica | `CONFIRMADO` |
| Organização / Auto-Sort | Não existe | **Fora de escopo visual** | Exige múltiplos pacotes `0x24` com validação no servidor; não alterar regras nesta etapa | `NÃO IDENTIFICADO` |

---

## 3. Auditoria de Todas as 17 Janelas e Painéis (Seção 3.3)

| # | Janela / Painel Solicitado | Arquivo(s) no Projeto | Existe Hoje? | Prioridade Remaster | Status |
|---|---|---|---|---|---|
| 1 | Character Information (`C`) | `NewUICharacterInfoWindow.cpp` | Sim (botões `+` corrigidos `TASK-020`) | Alta (EPIC 04) | `CONFIRMADO` |
| 2 | Skill Tree (Skills normais) | `NewUISkillList` / `NewUIHotKey.cpp` / `SkillManager.cpp` | Parcial (seletor rápido, sem árvore visual clássica) | Média | `PARCIALMENTE CONFIRMADO` |
| 3 | Skill Bar | `NewUIHotKey.cpp`, `NewUIMainFrameWindow.cpp` | Sim | Alta (EPIC 03) | `CONFIRMADO` |
| 4 | Party (`P`) | `NewUIPartyInfoWindow.cpp`, `NewUIPartyListWindow.cpp` | Sim | Média (EPIC 04) | `CONFIRMADO` |
| 5 | Guild (`G`) | `NewUIGuildInfoWindow.cpp`, `NewUIGuildMakeWindow.cpp` | Sim | Média (EPIC 04) | `CONFIRMADO` |
| 6 | Quest (`T`) | `NewUIMyQuestInfoWindow.cpp`, `NewUIQuestProgress*.cpp`, `NewUINPCQuest.cpp` | Sim | Baixa–Média (EPIC 04) | `CONFIRMADO` |
| 7 | Event (janelas de eventos) | `NewUIBloodCastle*`, `NewUIEnterDevilSquare`, `NewUIChaosCastleTime`, `NewUICryWolf`, `NewUIKanturuEvent`, `NewUICursedTemple*`, `NewUIDoppelGanger*`, `NewUIEmpireGuardian*`, `NewUIDuel*` | Sim (individuais) | Baixa (EPIC 04) | `CONFIRMADO` |
| 8 | Trade | `NewUITrade.cpp` (layout clássico S6 `TASK-036`) | Sim | Alta (EPIC 04) | `CONFIRMADO` |
| 9 | Warehouse (Baú) | `NewUIStorageInventory.cpp` | Sim (toque/drag `TASK-214/215/216`) | Alta (EPIC 04) | `CONFIRMADO` |
| 10 | Personal Store | `NewUIMyShopInventory.cpp`, `NewUIPurchaseShopInventory.cpp` | Sim | Média (EPIC 04) | `CONFIRMADO` |
| 11 | NPC Shop | `NewUINPCShop.cpp` | Sim | Média (EPIC 04) | `CONFIRMADO` |
| 12 | Chaos Machine | `NewUIMixInventory.cpp` | Sim | Alta (EPIC 04) | `CONFIRMADO` |
| 13 | Options | `NewUIOptionWindow.cpp` (mobile redesenhado `TASK-220`) | Sim | Alta (EPIC 04 + EPIC 21) | `CONFIRMADO` |
| 14 | Master Skill Tree (`A`) | `NewUIMasterLevel.cpp` | Sim | Média (EPIC 04) | `CONFIRMADO` |
| 15 | Ranking | Apenas `NewUIGensRanking.cpp` (ranking global não existe) | Parcial | Opcional / Futuro | `PARCIALMENTE CONFIRMADO` |
| 16 | Event Notification | Não há banner unificado | Não existe | Opcional / Futuro | `NÃO IDENTIFICADO` |
| 17 | System Messages | `NewUIChatLogWindow.cpp`, `NewUIMessageBox.cpp`, `NewUICommonMessageBox.cpp`, `NewUICustomMessageBox.cpp` | Sim | Alta (EPIC 04) | `CONFIRMADO` |

### Outros Painéis Confirmados que Entram no Escopo de Coesão Visual
- **Navegação:** `NewUIMoveCommandWindow.cpp` (tecla `M`, mobile já redesenhado `TASK-207`), `NewUIMiniMap.cpp` (`Tab`).
- **Comandos & Social:** `NewUICommandWindow.cpp` (`D`, corrigido `TASK-228`), `NewUIFriendWindow.cpp` (`F`), `NewUIChatInputBox.cpp` (abas `GERAL/PARTY/GUILD/WHISPER`, `TASK-226`).
- **Pré-jogo (fora do `NewUI`):** `LoginWin`, `ServerSelWin`, `LoginMainWin`, `CharSelMainWin`, `CharMakeWin` (16 classes no PC e Android `TASK-223`), `SysMenuWin`, `MsgWin`.

---

## 4. Escalabilidade, Resoluções e Ancoragem (Seção 3.5)

### 4.1 Situação Atual (`CONFIRMADO` em `docs/CLIENT_RESOLUTION.md` e `Widescreen.h`)
- **Canvas virtual:** altura fixa em `480px` (`g_fScreenRate_y = WindowHeight / 480.0f`); largura virtual dinâmica `JCWinWidth = WindowWidth / g_fScreenRate_y`.
- **Android:** já suporta `MobileUiZoom` (`1.00–1.35`, padrão `1.15`, `TASK-217`), alterando a altura virtual efetiva para `480.0f / ui_zoom` e sincronizando `RefreshGameMouseMetrics`.
- **Tabela canônica de resoluções (`0..17`, nunca renumerar):**

| Resolução | Preset `client_runtime.ini` | Proporção | `JCWinWidth` (em `zoom=1.0`) | Comportamento Alvo |
|---|---|---|---|---|
| `1280×720` | `9` | 16:9 | `853.3` | Referência HD base; HUD compacto sem cortes |
| `1920×1080` | `8` | 16:9 | `853.3` | Referência principal desktop; fontes HD (`g_hFont*` escaladas) |
| `2560×1080` | `17` | 21:9 | `1137.8` | Ultrawide: HUD ancorado ao centro/bordas com margem segura |
| `2560×1440` | `14` | 16:9 | `853.3` | QHD: assets nítidos / SDF sem borrado |
| `3440×1440` | `15` | 21.5:9 | `1146.7` | Ultrawide principal do projeto: painéis laterais respeitam `WidescreenPosX1/X2` |
| `3840×2160` | `16` | 16:9 | `853.3` | 4K: escala de UI selecionável (`100%`–`150%`) para evitar micro-textos |

### 4.2 Estratégia de Ancoragem (Compatível com Renderização Original)
Em vez de substituir os 88 arquivos `NewUI*` de uma vez, o `UIFramework` (EPIC 05) introduz um helper puro `UiAnchorRect` com:
- **9 pontos de ancoragem:** `TopLeft`, `TopCenter`, `TopRight`, `MidLeft`, `Center`, `MidRight`, `BottomLeft`, `BottomCenter`, `BottomRight`.
- **Safe Area Insets:** compatível com notches/barras do Android (já usado em `MobileHudLayout.cpp`) e margens de janela no Windows.
- **UI Scale independente (`0.85`–`1.50`):** estende o conceito de `MobileUiZoom` para o Windows `Main.exe` sem alterar a tabela de resoluções `0..17` nem quebrar o modo janela/tela cheia.
- **Compatibilidade legada:** janelas ainda não migradas continuam funcionando via `GetWindowsX`/`GetWindowsY`/`GWidescreen.WidescreenPosX1/X2` durante toda a transição.

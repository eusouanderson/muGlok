# 04 — Design System Visual: Obsidian & Antique Gold

> **Direção de Arte:** Medieval Dark Fantasy Elegante — inspirado no MU Online Season 6 clássico, evoluído para a nitidez e sofisticação de um remaster oficial.  
> **Base real reaproveitada:** Tokens já testados em `Platform/MobileControls/MobileHudStyle.h`, `MobilePreGameUi.{h,cpp}` e `Platform/Win32AutoHelperUi.{h,cpp}`.  
> **Restrição absoluta:** Sem neon futurista, sem glassmorphism exagerado, sem excesso de brilho que prejudique leitura em combate.

---

## 1. Paleta Oficial de Cores (Tokens)

### 1.1 Superfícies & Molduras (*Obsidian & Metal*)
| Token | Hex | RGBA (`0.0–1.0`) | Uso Principal |
|---|---|---|---|
| `surface.backdrop` | `#05070B` | `(0.02, 0.03, 0.04, 0.55)` | Overlay escurecido atrás de modais |
| `surface.panel` | `#0F121C` | `(0.06, 0.07, 0.11, 0.95)` | Fundo principal de janelas/cards |
| `surface.panelSoft` | `#161B29` | `(0.09, 0.11, 0.16, 0.88)` | HUD translúcido (party, buff, minimap) |
| `surface.well` | `#070A10` | `(0.03, 0.04, 0.06, 0.96)` | Campos de texto, slots vazios, poço de barras |
| `surface.row` | `#1A1F2E` | `(0.10, 0.12, 0.18, 0.92)` | Linhas de opções, cards de lista, botões secundários |
| `surface.rowHover` | `#242B3F` | `(0.14, 0.17, 0.25, 0.96)` | Hover / foco leve |
| `surface.rowActive` | `#3A2F15` | `(0.23, 0.18, 0.08, 0.96)` | Aba selecionada / toggle ativo |

### 1.2 Ouro Envelhecido & Metais (*Antique Gold*)
| Token | Hex | RGBA (`0.0–1.0`) | Uso Principal |
|---|---|---|---|
| `border.goldPrimary` | `#D6A840` | `(0.84, 0.66, 0.25, 0.98)` | Moldura principal de janelas e CTAs |
| `border.goldBright` | `#F6CE6E` | `(0.96, 0.81, 0.43, 1.00)` | Títulos, hover ativo, item em foco |
| `border.goldMuted` | `#8F7334` | `(0.56, 0.45, 0.20, 0.78)` | Divisores, linhas internas, slots inativos |
| `border.iron` | `#4E5566` | `(0.31, 0.33, 0.40, 0.82)` | Bordas secundárias e estados bloqueados |

### 1.3 Semântica & Recursos do Personagem
| Token | Hex | Uso |
|---|---|---|
| `resource.hp` | `#C8262B` → `#E84A43` | Globo/barra de Vida (pulso suave quando `< 25%`) |
| `resource.mp` | `#1D64D8` → `#4590F5` | Globo/barra de Mana |
| `resource.sd` | `#E3B436` → `#FFE07A` | Shield Defense (PvP) |
| `resource.ag` | `#7E44C9` → `#A86DF2` | Stamina / Ability Gauge |
| `resource.xp` | `#D99B26` → `#F5D06B` | Barra de Experiência (Master XP em âmbar intenso `#FF8C24`) |
| `status.success` | `#248042` / `#9CF0A8` | Confirmar, `AUTO ON`, slot válido no drag |
| `status.warning` | `#D9822B` / `#FFD28A` | Durabilidade baixa, aviso moderado |
| `status.danger` | `#B8262B` / `#FF948A` | Fechar/Cancelar, erro, slot inválido no drag, PvP ativo |
| `text.primary` | `#F2EDE0` | Texto principal marfim (melhor leitura que branco puro `#FFFFFF`) |
| `text.secondary` | `#B8C0D0` | Rótulos auxiliares, unidades, legendas |
| `text.disabled` | `#6E7482` | Ações indisponíveis |

### 1.4 Sistema de Raridade de Itens (Preservando o MU Clássico)
| Raridade | Cor de Borda / Glow Discreto | Cor de Título no Tooltip |
|---|---|---|
| **Normal** | `border.iron` (`#4E5566`) | `#F2EDE0` (marfim) |
| **Excelente** | `#2ECC71` (esmeralda discreto) | `#5BFF8A` (verde MU clássico) |
| **Ancient (Set)** | `#3B82F6` (safira metálico) | `#4CC3FF` (azul antigo) |
| **Socket** | `#8B5CF6` (ametista sutil) | `#C084FC` |
| **Joia / Evento** | `#F6CE6E` (ouro envelhecido) | `#FFE066` |
| **Bloqueado / Requisito não atendido** | `#B8262B` (carmesim) | `#FF6B6B` |

> **Temas alternativos já existentes no Android (`MobileHudStyle.h`):** Ouro (padrão), Rubi, Azul, Verde, Roxo e Cinza continuam suportados através de um struct `UiThemePalette` sobrescrevendo apenas `border.*` e `accent.*`.

---

## 2. Tipografia e Hierarquia

A regra global estabelecida na `TASK-224` (`GetScaledMobileFont`) passa a valer em **ambas as plataformas** via `UiTypography`:

| Estilo | Peso | Escala Relativa (`base = 10pt` em 480v) | Aplicação |
|---|---|---|---|
| `title.lg` | Bold | `1.20×` | Cabeçalhos de modais (`INVENTÁRIO`, `PERSONAGEM`, `OPÇÕES`) |
| `title.md` | Bold | `1.05×` | Subtítulos, nome do alvo/boss, botão principal |
| `body.md` | Regular/Semi | `0.95×` | Linhas de opções, atributos, chat, lista de mapas |
| `body.sm` | Regular | `0.85×` | Tooltips secundários, requisitos de item, coordenadas |
| `badge.xs` | Bold | `0.78×` | Contadores de poção, cooldowns, rótulos de tecla (`Q/W/E/R`, `1-9`) |

- **Windows HD:** recriar `HFONT` em resolução física nativa (`WindowHeight`) em vez de esticar fonte bitmap pequena de `480px`.
- **Android:** manter cache LRU de `HFONT` já criado em `MobileHudOverlay.cpp` (`kScaledFontCacheSize = 6`), respeitando `MobileHudFontScale` (`0.70`–`1.60`).

---

## 3. Espaçamento, Bordas, Profundidade e Sombras

- **Grade de Espaçamento (unidades virtuais `480v`):** `2`, `4`, `6`, `8`, `12`, `16`, `24`.
- **Raios de Canto:**
  - Cards e janelas principais: `8–10`
  - Botões e campos de entrada: `5–6`
  - Slots de inventário/skills e badges: `3–4`
  - Orbes de HP/MP: circular (`r = size / 2`)
- **Bordas Metálicas:** borda externa dupla (`1.4px` ouro envelhecido + `0.8px` chanfro escuro interno), opcionalmente combinada com textura sutil de pedra/metal gravado (`9-slice` `.OZT` ou noise procedural leve em shader).
- **Transparência Moderada:**
  - HUD contínuo (Party, Buffs, Minimap, Chat): `0.72`–`0.85` (legível sem tapar o combate).
  - Janelas modais e Inventário: `0.92`–`0.96` (isolamento visual claro).
- **Sombra de Painel:** drop shadow suave escura (`offset 0, 3`, alpha `0.35`) desenhada em 1 quad extra (ou SDF em shader).

---

## 4. Estados de Interação e Micro-Animações

| Estado | Tratamento Visual | Transição |
|---|---|---|
| **Idle** | Superfície padrão + borda `goldMuted` | — |
| **Hover (PC)** | Superfície `rowHover` + borda `goldBright` + leve realce superior | `100ms` suave |
| **Pressed / Active** | Leve escurecimento ou tom `rowActive` + borda `goldBright` | Instantâneo (`< 16ms`) |
| **Selected Tab** | Fundo `rowActive` + sublinhado dourado `2px` | `120ms` |
| **Disabled** | Opacidade `0.50`, texto `text.disabled`, borda `border.iron` | — |
| **Alert / Low HP** | Pulso senoidal discreto (`alpha 0.2 -> 0.6`, período `1.1s`) | Contínuo enquanto `< 25%` |
| **Open/Close Modal** | Fade rápido de opacidade (`0 -> 1`) opcional (desligado em `PERFORMANCE`) | `100–140ms` |

---

## 5. Catálogo de Componentes Reutilizáveis (`UIFramework`)

Todos os componentes devem funcionar em **ambos** os backends (shader SDF no backend programável e `RenderColor`/9-slice `.OZT` no fallback GL 1.1):

1. **`UICard` / `UIWindowFrame`**: janela com cabeçalho, divisor dourado, botão `X`, área de conteúdo e rodapé opcional; suporte a drag (PC) e safe area (Android).
2. **`UIButton`**: estilos `PrimaryGold`, `SecondaryObsidian`, `SuccessEmerald`, `DangerCrimson`, `GhostTab`, `IconOnly`.
3. **`UIProgressBar` / `UIResourceOrb`**: barras horizontais/verticais e orbes de HP/MP/SD/AG/XP com interpolação suave de "dano atrasado" (ghost bar discreta).
4. **`UIItemSlot` / `UISkillSlot`**: slot padronizado com borda de raridade, estado de cooldown radial, badge de pilha/nível (`+15`) e destaque verde/vermelho no drag & drop.
5. **`UITooltip`**: painel auto-dimensionado que nunca sai da tela, exibe cabeçalho por raridade, atributos agrupados e seção opcional de comparação (`+Def / -Dmg`).
6. **`UITabBar`**: abas responsivas (já validadas em `NewUIChatInputBox` e `Win32AutoHelperUi`).
7. **`UIToggleRow` / `UIStepperControl`**: linha liga/desliga + controle `- valor +` (reutilizando o padrão de `NewUIOptionWindow` e `Win32AutoHelperUi`).
8. **`UITextField`**: campo de texto unificado com placeholder, foco dourado e suporte a IME Android + `WM_CHAR` Win32.

# Arquitetura Proposta — MU Combat Engine + Smart Hunt

> **Princípio de ouro:** manter o executável Windows `Main.exe` com comportamento 100% idêntico ao atual, reutilizar os sistemas nativos do cliente MU (`PathFinding2`, `CSkillManager`, `CNewUIMyInventory`, `AutoGetItem`, `g_isCharacterBuff`) e respeitar a autoridade integral do servidor OpenMU.

---

## 1. Organização de Domínios (Decisão Pragmática)

Em vez de criar um quarto diretório `Competitive/` redundante, os recursos competitivos (`TargetManager`, `SkillController`, `SkillQueue`, `ComboAssistant`, `CombatProfiles`) ficam unificados em `Combat/`, evitando fragmentação e dependências circulares. Telemetria ganha um domínio leve próprio (`Telemetry/`).

```text
client-crossplatform/source/Platform/
├── MobileControls/            # EXCLUSIVO Android (#if defined(__ANDROID__), fora de Main.vcxproj)
│   ├── MobileControlsTypes.h
│   ├── MobileTouchRouter.{h,cpp}
│   ├── MobileVirtualJoystick.{h,cpp}
│   ├── MobileGestureRecognizer.{h,cpp}
│   └── MobileHudOverlay.{h,cpp}
├── Combat/                    # C++17 puro + adaptadores finos (Android ativo, PC opt-in)
│   ├── CombatTypes.h
│   ├── TargetManager.{h,cpp}
│   ├── SkillController.{h,cpp}
│   ├── SkillQueue.{h,cpp}
│   ├── ComboAssistant.{h,cpp}
│   ├── CombatProfileStore.{h,cpp}
│   └── ClassCombatCatalog.{h,cpp}
├── Automation/                # Smart Hunt PvE estrito (reusa Combat/ + nativos MU)
│   ├── SmartHuntTypes.h
│   ├── SmartHuntController.{h,cpp}
│   ├── AutoPotionController.{h,cpp}
│   ├── AutoBuffController.{h,cpp}
│   ├── AutoLootFilter.{h,cpp}
│   └── AutoReturnPolicy.{h,cpp}
└── Telemetry/                 # Métricas reais + ring-buffer sem banco externo
    ├── TelemetryTypes.h
    ├── CombatTelemetry.{h,cpp}
    └── CombatHistoryRing.{h,cpp}

client-crossplatform/test/     # Testes unitários offline (g++ -std=c++17 -Wall -Wextra -Werror)
├── mobile-controls/
├── combat/
├── automation/
└── telemetry/
```

---

## 2. Diagrama 1 — Pipeline de Input e Isolamento de Plataforma

```mermaid
flowchart TD
    subgraph WIN["Windows (Main.exe) — INALTERADO"]
        W1["Win32 WndProc (Mouse/Teclado)"] --> W2["GameMouseInput + Globais Mouse*"]
        W2 --> W3["CNewUISystem + MoveHero + Attack"]
    end

    subgraph AND["Android (libmu_android_bootstrap.so)"]
        A1["AMotionEvent (multi-touch pointerId)"] --> A2["MobileTouchRouter"]
        A2 -->|"Camada 1: HUD Mobile"| A3["MobileVirtualJoystick + Botões de Ação/Poção/Skill"]
        A2 -->|"Camada 2: Janelas abertas"| A4["CNewUISystem (sem hover-gate)"]
        A2 -->|"Camada 3: Mundo 3D"| A5["MobileGestureRecognizer (Tap/LongPress/DoubleTap/Pinch)"]
        A3 --> A6["Adaptador Input / Combat / Automation"]
        A5 -->|"LongPress -> MouseRButton"| A4
        A5 -->|"Pinça / Arraste 2 dedos"| A7["Camera3D"]
        A5 -->|"Tap no terreno/NPC/monstro"| W3
        A6 --> W3
    end

    W3 --> SRV["OpenMU Server (Autoridade Final)"]
```

### Garantias de Isolamento PC × Android
- Nenhum arquivo de `Platform/MobileControls/` é incluído em `client-crossplatform/source/Main.vcxproj`.
- Pontos de toque em arquivos compartilhados (`ZzzScene.cpp`, `NewUIMainFrameWindow.cpp`, `NewUIMyInventory.cpp`, `Camera3D.cpp`) ficam estritamente sob `#if defined(__ANDROID__)`.
- Os domínios `Combat/`, `Automation/` e `Telemetry/` têm núcleo **C++17 puro** (sem headers Android nem Win32), permitindo testes unitários rápidos no WSL e adoção futura opt-in no PC sem alterar controles padrão.

---

## 3. Diagrama 2 — Arquitetura de Domínios e Interfaces

```mermaid
flowchart LR
    MC["MobileControls (Android)"] --> CB["Combat Engine"]
    MC --> UI["UI Nativa (CNewUISystem)"]
    CB --> MU["Núcleo Cliente MU (ZzzInterface / SkillManager / ZzzPath)"]
    AU["Automation (Smart Hunt PvE)"] --> CB
    AU --> INV["Inventário & Loot (CNewUIMyInventory / AutoGetItem)"]
    AU --> MU
    NET["WSclient.cpp (Pacotes Recebidos)"] --> TM["Telemetry (Ring Buffer)"]
    CB -.->|"Recusas / Fila"| TM
    AU -.->|"Estados / Interrupções"| TM
    MU --> SRV["OpenMU Server (0xD4/0x15/0x19/0x1E/0x22/0x26/0x8E)"]
    SRV --> NET
```

### Responsabilidade de Cada Interface Principal

| Domínio | Componente | Contrato Principal |
|---|---|---|
| `MobileControls` | `MobileTouchRouter` | `OnPointerDown/Move/Up/Cancel(pointerId, x, y)` → roteia para owner único (`HudJoystick`, `HudButton`, `NativeUi`, `WorldGesture`, `WorldTap`). Garante liberação em `ACTION_CANCEL` e pausa do app. |
| `MobileControls` | `MobileVirtualJoystick` | Recebe delta normalizado `(dx, dy)` com zona morta configurável e produz vetor de caminhada projetado a 2–4 tiles ao redor de `Hero` via `PathFinding2` + `SendMove` (coexiste com tap-to-walk). |
| `MobileControls` | `MobileGestureRecognizer` | Detecta `LongPress` (≈350 ms → `MouseRButton`), `DoubleTap`, `Drag` (inventário), `PinchZoom` e `TwoFingerRotate` (câmera 3D). |
| `MobileControls` | `MobileHudOverlay` | Desenha joystick, botões de ação, slots de skill/poção e barra retrátil via `RenderBackend` OpenGL ES em um único gancho após `g_pNewUISystem->Render()`. Oculta fora de `MAIN_SCENE` e respeita safe area. |
| `Combat` | `TargetManager` | Gerencia `LockedTarget`, seleção manual (prioridade absoluta), `CycleNextTarget()`, `SelectSmartTarget()` (distância, validade, alcance da skill, filtro PvE/PvP) e limpeza automática na morte/saída do viewport. |
| `Combat` | `SkillController` | Fachada fina sobre `CSkillManager` + `CheckSkillUseCondition` + `DemendConditionCheckSkill`: valida cooldown, mana, AG, distância e estado (`Stun`/`Sleep`/`SafeZone`) antes de solicitar execução. |
| `Combat` | `SkillQueue` | Fila circular fixa (máx. `2`–`3` comandos pendentes) com TTL curto, limpeza imediata em morte/troca de mapa/cancelamento e trava anti-spam. |
| `Combat` | `ComboAssistant` | Assistente guiado por estado (nunca macro cego por delay fixo). Para DK, alinha-se ao `ComboStateMachine` do OpenMU; para demais classes, avalia próxima skill da sequência configurada apenas quando a anterior concluiu/liberou. |
| `Combat` | `CombatProfileStore` | Carrega/salva perfis (`PvE`, `PvP`, `Arena`, `GuildWar`, `CastleSiege`, `BossHunt`) em arquivo texto local (`client_runtime.ini` ou `combat_profiles.ini`) sem banco externo. |
| `Combat` | `ClassCombatCatalog` | Mapeia skills reais (de `SKILLS_16_CLASSES_MAP.md`), papel (ataque/AoE/buff/cura/mobilidade), alcance e recurso para as 7 classes clássicas e as 9 estendidas. |
| `Automation` | `SmartHuntController` | FSM PvE estrita (ver Diagrama 3) com âncora `(anchorX, anchorY)`, raio máximo, taxa de tick controlada (150–250 ms) e desligamento automático em SafeZone (se fora de recuperação), morte (conforme política) ou comando manual do jogador. |
| `Automation` | `AutoPotionController` | Monitora % HP/MP e dispara `SendRequestUse` respeitando estoque real, conflito de Secret Potions e intervalo mínimo compatível com `player.PotionCooldownUntil` do servidor. |
| `Automation` | `AutoBuffController` | Usa `g_isCharacterBuff(&Hero->Object, eBuff_*)` para renovar buffs ausentes da lista permitida da classe (sem inventar duração restante de pacote `0x07`). |
| `Automation` | `AutoLootFilter` | Reutiliza `AutoGetItem` / `SendRequestGetItem`, filtrando por Zen, categoria, whitelist, blacklist e checando `FindEmptySlot(ITEM*)` antes de deslocar o personagem. |
| `Automation` | `AutoReturnPolicy` | Avalia gatilhos (inventário cheio, zero poções, morte) e usa apenas caminhos válidos: `TownPortalScroll` (`14:10`) ou `WarpAction` (`0x8E 0x02`). |
| `Telemetry` | `CombatTelemetry` | Consome eventos reais de `WSclient.cpp` (`ReceiveDamage`, `ReceiveAttackDamage`, `ReceiveDie`, `ReceiveDieExp*`, `ReceiveGetItem`, `ReceiveMagic*`) e contabiliza dano, kills, itens, Zen, poções e recusas. |
| `Telemetry` | `CombatHistoryRing` | Ring-buffer de tamanho fixo (ex.: 256 eventos) sem alocações contínuas; exportação opcional em log local. Sem replay visual nesta etapa. |

---

## 4. Diagrama 3 — Máquina de Estados do `SmartHuntController` (PvE)

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> SearchingTarget: "Start (fora de SafeZone ou modo recovery)"
    SearchingTarget --> RecoveringSurvival: "HP/MP critico ou buff ausente"
    SearchingTarget --> Looting: "Drop valido dentro do raio e inventario livre"
    SearchingTarget --> MovingToTarget: "Monstro valido encontrado"
    SearchingTarget --> ReturningToAnchor: "Distancia da ancora > raio"
    MovingToTarget --> Attacking: "Alvo dentro do alcance da skill"
    MovingToTarget --> SearchingTarget: "Alvo morto ou caminho falhou"
    Attacking --> RecoveringSurvival: "HP critico / buff caiu"
    Attacking --> Looting: "Alvo morreu e drop prioritario proximo"
    Attacking --> SearchingTarget: "Alvo morto ou saiu do alcance/raio"
    RecoveringSurvival --> SearchingTarget: "Recurso OK ou buff renovado"
    RecoveringSurvival --> ReturningToTown: "Sem pocoes e politica ativa"
    Looting --> SearchingTarget: "Coleta concluida ou limite atingido"
    Looting --> ReturningToTown: "Inventario cheio e politica ativa"
    ReturningToAnchor --> SearchingTarget: "Proximo da ancora"
    ReturningToTown --> PausedInterrupted: "Retorno concluido (SafeZone)"
    SearchingTarget --> PausedInterrupted: "Stop manual / Stun longo / Morte / Troca de mapa"
    MovingToTarget --> PausedInterrupted: "Input manual / Morte / Troca de mapa"
    Attacking --> PausedInterrupted: "Input manual / Morte / Troca de mapa"
    Looting --> PausedInterrupted: "Input manual / Morte / Troca de mapa"
    RecoveringSurvival --> PausedInterrupted: "Stop manual / Morte"
    PausedInterrupted --> Idle: "Reset do estado"
```

---

## 5. Ciclo de Vida, Desempenho e Regras de Segurança

### 5.1 Eventos de Ciclo de Vida
- **Login / Seleção de personagem:** `MobileHudOverlay` oculto; `Combat`, `Automation` e `Telemetry` resetados.
- **Troca de mapa (`LoadingWorld > 0` / warp):** limpa `TargetManager`, `SkillQueue`, `SmartHuntController` (pausa com motivo `MapChanged`) e reseta âncora.
- **Morte do personagem (`Hero->Dead > 0`):** cancela `SkillQueue` e `MobileTouchRouter`; `SmartHuntController` entra em `PausedInterrupted` (ou aplica `AutoReturnPolicy` apenas se configurado e seguro).
- **Perda de foco / `APP_CMD_PAUSE` / `ACTION_CANCEL`:** solta todos os botões virtuais e joystick (`ReleaseAllPointers()`), evitando personagem preso andando ou atacando.

### 5.2 Orçamento de Desempenho (Sem Travar PC ou Mobile)
- **Hot-path por frame (render/input):** zero alocações dinâmicas (`new`/`std::vector` resize), uso de arrays/ring-buffers fixos e hit-testing simples por AABB/círculo.
- **Varreduras de entidades (`CharactersClient` / `Items`):** **não** executar por frame; rodar em intervalos controlados (`150 ms`–`250 ms` via timestamp monotônico) com limite de busca.
- **Envio de pacotes:** respeitar `SkillDelay`, `EnableUse`, `PotionCooldownUntil` e `WalkSpeedValidator` (`NormalStepDelayMs = 300ms`). Nenhuma loop-thread em background enviando pacotes diretamente fora da thread principal do cliente.

### 5.3 Autoridade do Servidor e Limites Éticos
- **Zero automação de PvP:** `SmartHuntController` seleciona exclusivamente `KIND_MONSTER` válidos.
- **Zero bypass:** todas as ações passam exatamente pelos mesmos comandos manuais (`SendMove`, `Attack`, `SendRequestMagic*`, `SendRequestUse`, `SendRequestGetItem`, `TownPortalScroll`, `WarpAction`).
- **Prioridade do jogador:** qualquer toque no joystick ou clique manual em destino/alvo interrompe ou sobrescreve imediatamente a decisão automática.

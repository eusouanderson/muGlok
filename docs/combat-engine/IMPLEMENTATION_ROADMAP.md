# Roadmap de Implementação — MU Combat Engine + Smart Hunt

> **Status:** Planejado (aguardando aprovação do usuário antes de iniciar `TASK-159`).
> **Numeração:** Continua diretamente o backlog existente (`TASK-158` foi a última task concluída).
> **Total:** 31 tasks principais (`TASK-159`–`TASK-189`) + 3 tasks opcionais/servidor (`TASK-190`–`TASK-192`).

---

## Ajustes Feitos em Relação à Sequência Inicial (Baseados na Auditoria)

1. **Unificação de `Competitive/` dentro de `Combat/`:** evita fragmentação artificial e dependências circulares entre `TargetManager`, `SkillController`, `SkillQueue`, `ComboAssistant` e `CombatProfiles`.
2. **Separação da paridade das 16 classes no Android (`TASK-184`):** como `MUGLOK_EXTENDED_CLASSES_16` hoje só está ativo em `_WIN32`, as Etapas A–D funcionam com as 7 classes já ativas no Android sem misturar risco de build/assets das classes `#8`–`#16`.
3. **Não reativar `NEW_MUHELPER_ON` legado:** o bloco comentado em `Defined_Global.h:22` é incompleto e acoplado a Win32. O Smart Hunt usa módulos limpos C++17 sobre APIs nativas válidas (`PathFinding2`, `Attack`, `SendRequestUse`, `AutoGetItem`, `TownPortalScroll`).
4. **Protocolo oficial OpenMU de MU Helper (`0xBF 0x51` / `0xAE`) como opcional:** registrado em `TASK-191` para uso futuro caso o servidor passe a cobrar Zen/persistir configuração oficialmente.
5. **Duração real de buffs (`0x07`) e RTT de ping (`0x0E`):** separados em `TASK-190`/`TASK-186` para nunca inventar temporizadores ou pings falsos.

---

## Visão Geral das Etapas (A–F)

| Etapa | Objetivo | Tasks | Plataforma Principal | Gate de Saída |
|---|---|---|---|---|
| **A — Fundação Mobile** | Multi-touch real, `MouseRButton`, fim do hover-gate, drag-and-drop touch | `TASK-159`–`TASK-163` | Android-only | Testes unitários + toque/inventário/skills OK no emulador + `Main.exe` intacto |
| **B — Controles de Combate & HUD** | Joystick virtual, HUD responsivo, slots de skill/poção, atalhos, chat/IME, câmera 3D touch | `TASK-164`–`TASK-169` | Android-only | Andar + atacar + beber poção simultâneos + câmera pinça/rotação + chat UTF-8 |
| **C — Competitive Combat Engine** | `TargetManager`, `SkillController`, `SkillQueue`, `ComboAssistant`, `CombatProfiles`, HUD info | `TASK-170`–`TASK-175` | Core C++17 (Android primeiro, PC opt-in) | Troca/lock de alvo + fila anti-spam + combo DK alinhado ao OpenMU |
| **D — Smart Hunt Automation (PvE)** | FSM PvE, área/raio, auto-attack, auto-potion, auto-buff, auto-loot, auto-return, UI real | `TASK-176`–`TASK-182` | Core C++17 + UI | Ciclo PvE estável sem logs `Probably Hacker` no OpenMU |
| **E — Inteligência por Classe** | Perfis das 7 clássicas, paridade opcional `#8`–`#16` no Android, validação por classe | `TASK-183`–`TASK-185` | Core + Cliente | Kits validados conforme `SKILLS_16_CLASSES_MAP.md` |
| **F — Telemetria, Otimização & Release** | Métricas reais + ring-buffer, persistência/detecção teclado físico, perf/regressão, APK full | `TASK-186`–`TASK-189` | PC + Android | Gate PC (`MSBuild`) + APK `-WithClientData` validado + Release |

---

## Fluxo de Dependências

```mermaid
flowchart LR
    A["Etapa A: Fundacao Mobile (TASK-159..163)"] --> B["Etapa B: HUD e Controles (TASK-164..169)"]
    B --> C["Etapa C: Combat Engine (TASK-170..175)"]
    C --> D["Etapa D: Smart Hunt PvE (TASK-176..182)"]
    C --> E["Etapa E: Inteligencia por Classe (TASK-183..185)"]
    D --> F["Etapa F: Telemetria e Release (TASK-186..189)"]
    E --> F
```

---

## Detalhamento Sequencial por Etapa

### Etapa A — Fundação Mobile (`TASK-159`–`TASK-163`)
- **`TASK-159`** — Tipos base (`MobileControlsTypes.h`) e `MobileTouchRouter` (multi-touch `pointerId`, cancelamento e liberação em pausa).
- **`TASK-160`** — Emissão real de `MouseRButton` no Android + `MobileGestureRecognizer` (long-press ≈350 ms e double-tap).
- **`TASK-161`** — Remoção do hover-gate em `CNewUISkillList::UpdateMouseEvent()` e ocultação de `RenderCursor()` em modo touch (`#if defined(__ANDROID__)`).
- **`TASK-162`** — Ajustes de toque e drag-and-drop no `CNewUIMyInventory` (preview de tooltip + equipar/usar via long-press/double-tap sem quebrar arraste).
- **`TASK-163`** — Gate de regressão da Etapa A (suíte C++ `mobile-controls`, APK dev incremental sem `-WithClientData`, smoke check PC).

### Etapa B — Controles de Combate & HUD Mobile (`TASK-164`–`TASK-169`)
- **`TASK-164`** — `MobileVirtualJoystick` (zona morta, vetor normalizado, projeção sobre `PathFinding2`, coexistência com tap-to-walk).
- **`TASK-165`** — `MobileHudOverlay` base + layout responsivo com safe area (escala/opacidade, visível apenas em `MAIN_SCENE`).
- **`TASK-166`** — Cluster de combate: botão Ataque/Skill (`MouseRButton` hold), botão Alvo, botão Coleta (`Space`/`AutoGetItem`), 4 slots rápidos de Skill e poções `Q/W/E/R` com contagem real.
- **`TASK-167`** — Barra retrátil de atalhos (`M`, `Tab`, `V`, `C`, `P`, `G`, `D`, `B`, `ESC`, `Alt`, `Ctrl`, Auto-Ataque) + botão Chat/IME UTF-8 + menu contextual de jogador (Trade/Party/Duel/Follow).
- **`TASK-168`** — Câmera 3D touch (`Pinch-to-Zoom`, rotação 2 dedos, botão reset `F10`) isolada contra conflitos com joystick.
- **`TASK-169`** — Validação integrada de uso simultâneo (andar + atacar + poção + loot + janelas abertas) no MuMu Player.

### Etapa C — Competitive Combat Engine (`TASK-170`–`TASK-175`)
- **`TASK-170`** — `TargetManager` (`CombatTypes.h`, seleção manual prioritária, `TargetLock`, `CycleNextTarget`, `SelectSmartTarget`, limpeza em morte/saída).
- **`TASK-171`** — `SkillController` unificado sobre `CSkillManager` (validação de cooldown, mana, AG, alcance, `Stun`/`Sleep`/`SafeZone`).
- **`TASK-172`** — `SkillQueue` limitada (2–3 slots, TTL, cancelamento em morte/mapa, trava anti-spam).
- **`TASK-173`** — `ComboAssistant` orientado a estado (integração com `ComboStateMachine` do DK + sequências configuráveis sem delay fixo cego).
- **`TASK-174`** — `CombatProfileStore` (perfis `PvE`, `PvP`, `Arena`, `GuildWar`, `CastleSiege`, `BossHunt`).
- **`TASK-175`** — Indicadores visuais de combate no HUD (alvo atual, distância, cooldowns, buffs/debuffs ativos e estado da skill usando apenas dados reais).

### Etapa D — Smart Hunt Automation — PvE (`TASK-176`–`TASK-182`)
- **`TASK-176`** — FSM `SmartHuntController` + configuração de âncora, área e raio máximo + interrupção limpa.
- **`TASK-177`** — Ciclo de seleção de monstros PvE e `AutoAttack` reutilizando `TargetManager` + `SkillController`.
- **`TASK-178`** — `AutoPotionController` (thresholds % HP/MP, estoque, conflito Secret Potions, cooldown compatível com servidor).
- **`TASK-179`** — `AutoBuffController` (renovação de buffs ausentes via `g_isCharacterBuff`, sem inventar duração).
- **`TASK-180`** — `AutoLootFilter` (sobre `AutoGetItem`, filtros Zen/categoria/whitelist/blacklist, verificação `FindEmptySlot`).
- **`TASK-181`** — `AutoReturnPolicy` (retorno seguro via `TownPortalScroll` `14:10` ou `WarpAction` `0x8E 0x02` em inventário cheio/sem poções/morte).
- **`TASK-182`** — Interface de configuração e monitoramento real do Smart Hunt (estado, abates, itens, Zen, poções, tempo e motivo de parada).

### Etapa E — Inteligência por Classe (`TASK-183`–`TASK-185`)
- **`TASK-183`** — `ClassCombatCatalog` para as 7 classes clássicas (DW, DK, Elf, MG, DL, Summoner, RF) com presets PvE e recomendações PvP.
- **`TASK-184`** — (Opcional/separado) Portar `MUGLOK_EXTENDED_CLASSES_16` para Android + estender `ClassCombatCatalog` para `#8`–`#16`.
- **`TASK-185`** — Validação prática por classe (skills de ataque, buffs, alcance, munição, montaria e compatibilidade Auto Hunt).

### Etapa F — Telemetria, Otimização e Release (`TASK-186`–`TASK-189`)
- **`TASK-186`** — `CombatTelemetry` + `CombatHistoryRing` conectados aos pacotes reais de `WSclient.cpp` (e medição passiva de RTT se aplicável).
- **`TASK-187`** — Persistência final de layout mobile/perfis em `client_runtime.ini` + auto-hide do HUD touch quando houver mouse/teclado físico.
- **`TASK-188`** — Auditoria de desempenho/memória (< 0,5 ms/frame no overhead do HUD/FSM, 0 leaks, 0 warnings OpenMU) + gate completo de regressão PC (`MSBuild Main.exe`) e Android.
- **`TASK-189`** — Empacotamento APK completo (`-WithClientData`), validação ao vivo no MuMu Player/dispositivo e preparação de Release.

### Tasks Opcionais / Dependentes do Servidor (`TASK-190`–`TASK-192`)
- **`TASK-190`** — (Servidor/Protocolo) Enviar duração restante real de buffs de skill no pacote `0x07`.
- **`TASK-191`** — (Servidor/Cliente) Integração opcional com protocolo oficial `MuHelper` do OpenMU (`0xBF 0x51` / `0xAE`) para cobrança de Zen e persistência server-side.
- **`TASK-192`** — (Servidor) Auditoria de rate-limit e proteção anti-spam em coleta/ataque rápido sob automação legítima.

---

## Estratégia de Loop Rápido e Economia de Recursos
- **WSL Offline:** rodar primeiro suítes C++17 (`g++ -std=c++17 -Wall -Wextra -Werror`) em `< 2s`.
- **Android Dev (Etapas A–E):** compilar APK incremental **sem `-WithClientData`** (~5 MB) usando `tools/build-android-apk-safe.ps1`, mantendo `Data/` já extraído no emulador.
- **APK Completo (`-WithClientData`):** apenas na `TASK-189` (ou quando houver alteração de assets/classes).

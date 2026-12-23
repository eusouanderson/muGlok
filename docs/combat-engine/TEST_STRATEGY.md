# Estratégia de Testes e Qualidade — MU Combat Engine + Smart Hunt

> **Regra obrigatória:** nenhuma tarefa é considerada concluída apenas porque compila. Testes unitários, integração, regressão Windows/Android e validação ao vivo seguem os guardrails de [AGENTS.md](file:///home/bob/MuGlok/AGENTS.md) e `mu-domain-organization-testing`.

---

## 1. Pirâmide de Testes

1. **Testes Unitários C++17 Offline (WSL — `< 2s` por suíte):** lógica pura sem dependência de OpenGL, NDK, Win32, internet ou banco.
2. **Testes de Integração Local:** módulos novos acoplados ao cliente MU (`CNewUISystem`, `CSkillManager`, `ZzzPath`, `CNewUIMyInventory`) e ao servidor **OpenMU local** (`127.0.0.1:44405`/`45901`).
3. **Testes de Regressão Obrigatórios:** build e smoke test de **`Main.exe`** (Windows) + loop incremental Android (MuMu Player e dispositivo físico quando disponível).
4. **Validação de Desempenho e Segurança:** métricas de frame/alocação e inspeção de `/tmp/openmu-live.log` para confirmar zero violações de autoridade do servidor.

---

## 2. Testes Unitários C++17 Offline (WSL)

Comando padrão (zero build pesado):
```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iclient-crossplatform/source \
    client-crossplatform/test/<dominio>/*.cpp -o /tmp/test_<dominio> && /tmp/test_<dominio>
```

| Suíte / Diretório | Cenários Obrigatórios |
|---|---|
| `test/mobile-controls/` | • Multi-touch (`2`–`5` ponteiros `pointerId` simultâneos com owners independentes)<br>• `ACTION_CANCEL` e `ReleaseAllPointers()` liberando 100% dos estados<br>• Rejeição de eventos duplicados ou de `pointerId` desconhecido<br>• `MobileVirtualJoystick`: deadzone, normalização vetorial, 8 direções + diagonais, cancelamento, projeção segura de tile<br>• `MobileGestureRecognizer`: tap curto, `LongPress` (≈350 ms), cancelamento por drag, `DoubleTap`, `PinchZoom`, `TwoFingerRotate`<br>• Hit-testing responsivo em `1280×720`, `2400×1080`, `2048×1536` e `3440×1440` (safe areas) |
| `test/combat/` | • `TargetManager`: prioridade manual > automático, `LockTarget`/`UnlockTarget`, `CycleNextTarget` circular, morte do alvo, saída do viewport, fora de alcance, filtro PvE (`KIND_MONSTER`) vs PvP (`KIND_PLAYER`)<br>• `SkillController`: retorno exato para `Ready`, `OnCooldown`, `NoMana`, `NoStamina`, `OutOfRange`, `Incapacitated`, `SafeZoneBlocked`, `MissingAmmo` (+2 alcance Dark Horse)<br>• `SkillQueue`: limite máximo (2–3), TTL expirado, dequeue apenas quando `Ready`, limpeza em morte/troca de mapa/cancelamento<br>• `ComboAssistant`: avanço por estado confirmado, reset por timeout/troca de alvo/morte, sem disparo contínuo sem intervenção<br>• `CombatProfileStore`: round-trip save/load, arquivo ausente/corrompido, preservação de chaves desconhecidas<br>• `ClassCombatCatalog`: IDs reais das 7 clássicas (+9 estendidas) alinhados a `SKILLS_16_CLASSES_MAP.md` |
| `test/automation/` | • `SmartHuntController` FSM: todas as transições (`Idle` → `SearchingTarget` → `MovingToTarget` → `Attacking` → `Looting` → `RecoveringSurvival` → `ReturningToAnchor` → `ReturningToTown` → `PausedInterrupted`)<br>• Interrupção imediata em input manual, morte, troca de mapa e SafeZone<br>• Timeout/blacklist curta para alvo inacessível<br>• `AutoPotionController`: thresholds HP/MP, prioridade HP > MP, estoque zero, conflito Secret Potions, respeito ao intervalo mínimo de cooldown<br>• `AutoBuffController`: renova apenas buff ausente, respeita mana/cooldown, aplica backoff após falha<br>• `AutoLootFilter`: Zen, categorias, whitelist, blacklist, `FindEmptySlot` falso bloqueia item mas libera Zen, cooldown após recusa de drop alheio<br>• `AutoReturnPolicy`: prioridade `TownPortalScroll` → `WarpAction` → `Pause` com motivo |
| `test/telemetry/` | • `CombatTelemetry`: soma correta de dano causado/recebido, abates, XP, Zen, itens, poções e recusas<br>• `CombatHistoryRing`: wrap circular sem overflow nem alocação dinâmica após inicialização<br>• Reset limpo em logout/nova sessão |

---

## 3. Testes de Integração

| Integração | O que validar | Critério de Aprovação |
|---|---|---|
| HUD Mobile × `CNewUISystem` | Coexistência com inventário, loja, baú, trade, diálogo de NPC e janela `M` | Zero clique "vazando" do HUD para o mundo e zero botão nativo bloqueado |
| Input Touch × `Attack()` / `CSkillManager` | Hold do botão Ataque/Skill, troca rápida de skill sem hover e cooldown visual | Skill dispara no primeiro toque e respeita `SkillDelay` |
| `TargetManager` × `CharactersClient` | Lock/cycle em área com 10+ monstros e jogadores próximos | Nunca trava em entidade morta, invisível ou NPC ao atacar |
| `SmartHunt` × `PATH::FindPath` | Caça próxima a muros, pontes, cantos e SafeZone (Lorencia / Dungeon / Lost Tower) | Contorna obstáculos sem atravessar paredes nem ficar preso |
| `AutoPotion` / `AutoLoot` × `CNewUIMyInventory` | Estoque caindo a 0, inventário enchendo durante hunt, drop pertencente a outro jogador | Para corretamente ao zerar poções/lotar espaço e não gera flood |
| Cliente × **OpenMU Local** | Inspeção de `/tmp/openmu-live.log` após sessão de 10 min de combate + hunt | **0** ocorrências de `Probably Hacker`, `Animation count out of sync`, violação de `WalkSpeedValidator` ou rejeições repetitivas de `PickupItemAction` |
| Login / Troca de Mapa / Morte | Deslogar, trocar mapa (`/move` e `M`), morrer e renascer com Smart Hunt / TargetLock ativos | Estado 100% resetado sem crash nem ponteiro pendente |

---

## 4. Testes de Regressão Obrigatórios

### 4.1 Windows (`Main.exe`) — Inegociável
- Compilar `client-crossplatform/source/Main.vcxproj` em `Global Release|Win32` via MSBuild (seguindo paralelismo adaptativo de `mu-wsl-windows-build`).
- Verificar `0 Error(s)` e ausência de qualquer arquivo de `Platform/MobileControls/` no projeto Windows.
- Executar smoke test do `Main.exe`: login, seleção de personagem, andar com mouse, atacar com botão direito, abrir inventário/skills/chat/tecla `M`, confirmar cursor luva e hover normais.

### 4.2 Android (`MuMu Player` + Dispositivo Real quando disponível)
- **Loop dev (Etapas A–E):** APK incremental **sem `-WithClientData`** (~5 MB) usando `tools/build-android-apk-safe.ps1`, instalado com `adb install -r` sobre o `Data/` já extraído em `127.0.0.1:16384`.
- **Cenários mínimos por etapa:** boot sem crash, login/senha com IME, multi-touch (andar + skill + poção simultâneos), minimizar/reabrir app (sem botão preso), câmera 3D com 2 dedos, troca de mapa.
- **Entrega final (`TASK-189`):** APK completo **`-WithClientData`**, `apksigner verify` OK, SHA-256 registrado e validação em instalação limpa (e dispositivo físico, quando disponível).

---

## 5. Métricas de Desempenho e Critérios de Rejeição

| Métrica | Meta / Orçamento | Ação se ultrapassar |
|---|---|---|
| Overhead CPU de `MobileHudOverlay` + `SmartHuntController` | `< 0.5 ms/frame` em média | Reduzir draw calls, cachear rects/strings e espaçar updates |
| Alocações dinâmicas no hot-path por frame (input/render) | `0` (`new`/`malloc`/`vector` resize) | Trocar por arrays estáticos/ring-buffers fixos |
| Intervalo mínimo de scan de entidades/drops (`SmartHunt`) | `≥ 150 ms` (padrão `200 ms`) | Nunca varrer `MAX_CHARACTERS_CLIENT`/`MAX_ITEMS` todo frame |
| Crescimento de memória (sessão de 30 min) | Estável (zero leak contínuo) | Auditar handles, containers e ring-buffers |
| Integridade de protocolo / servidor | `0` warnings `Probably Hacker` / `WalkSpeedValidator` | Corrigir throttling/validação antes de aprovar a task |

> **Regras de falha:** uma task é **rejeitada** se: (a) alterar o comportamento padrão do `Main.exe`, (b) introduzir polling agressivo por frame, (c) disparar spam de pacotes rejeitados pelo OpenMU ou (d) simular dados falsos no HUD/telemetria.

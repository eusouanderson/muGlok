# Relatório de Viabilidade Técnica — MU Combat Engine + Smart Hunt

> **Categorias utilizadas:** `VIÁVEL`, `VIÁVEL COM ALTERAÇÕES`, `DEPENDENTE DO SERVIDOR`, `DEPENDENTE DE INVESTIGAÇÃO`, `NÃO RECOMENDADA`.
> **Critério:** toda classificação baseia-se exclusivamente em evidências reais auditadas em `client-crossplatform/` e `server-openmu/`.

---

## 1. Tabela Resumo

| Funcionalidade | Classificação | Motivo / Evidência Real |
|---|---|---|
| Multi-touch router (`pointerId`, cancel/pause) | **VIÁVEL** | `android_bootstrap.cpp` já recebe `AMotionEvent`; basta substituir o filtro único por `MobileTouchRouter` |
| Botão direito virtual (`MouseRButton`) | **VIÁVEL** | `GameMouseInput` e `ZzzInterface.cpp` já consomem `MouseRButton*`; falta apenas emiti-los no Android |
| Joystick virtual coexistindo com tap-to-walk | **VIÁVEL** | `PATH::FindPath` / `PathFinding2` (`ZzzPath.h`) e `SendMove` resolvem colisão/movimento nativamente |
| HUD de combate e atalhos rápidos (`Q/W/E/R`, `Space`, `M`, `Tab`, `C`, `V`, `P`, `G`, `D`, `ESC`) | **VIÁVEL** | Todos os handlers já existem em `CNewUISystem`, `CNewUIHotKey`, `CNewUIItemHotKey` e `RenderBackend` |
| `TargetManager` + `TargetLock` + `SmartTarget` | **VIÁVEL** | `CharactersClient[]`, `SelectObjects()` e `SelectedCharacter` já estão expostos |
| `SkillController` + `SkillQueue` | **VIÁVEL** | `CSkillManager` + `SkillAttribute[]` + `CheckSkillUseCondition` já fornecem dados reais |
| `CombatProfiles` locais | **VIÁVEL** | `client_runtime.ini` já é lido/salvo em `GameClientRuntimeConfig.cpp`; perfil próprio segue o mesmo padrão |
| `AutoHunt` PvE + `AutoAttack` | **VIÁVEL** | `PathFinding2`, `Attack()`, `CheckAttack()` e `SendMove` já atendem ao ciclo completo com validação OpenMU |
| `AutoPotion` (thresholds HP/MP) | **VIÁVEL** | `CNewUIItemHotKey` / `SendRequestUse` + `RecoverConsumeHandlerPlugIn.cs` (`PotionCooldownUntil`) |
| `AutoLoot` (filtros + inventário cheio) | **VIÁVEL** | `AutoGetItem` (`NewUIHotKey.cpp:467`) + `FindEmptySlot(ITEM*)` + `PickupItemAction.cs` (`dist ≤ 3`) |
| `AutoReturn` via Town Portal Scroll / Warp | **VIÁVEL** | `TownPortalScrollConsumeHandlerPlugIn.cs` (`14:10`) e `WarpAction.cs` (`0x8E 0x02`) já existem no OpenMU |
| Telemetria (dano, abates, XP, loot, poções) + History Ring | **VIÁVEL** | `WSclient.cpp` já recebe `ReceiveDamage`, `ReceiveAttackDamage`, `ReceiveDie*`, `ReceiveGetItem`, `ReceiveMagic*` |
| Seleção de skills sem hover | **VIÁVEL COM ALTERAÇÕES** | Requer ajuste `#if defined(__ANDROID__)` em `CNewUISkillList::UpdateMouseEvent()` (`NewUIMainFrameWindow.cpp:1710-1745`) |
| Long-press/double-tap e drag-and-drop touch no inventário | **VIÁVEL COM ALTERAÇÕES** | Requer ajuste `#if defined(__ANDROID__)` em `NewUIMyInventory.cpp` para separar tap/preview, uso e arraste |
| Câmera 3D touch (pinça + rotação 2 dedos) | **VIÁVEL COM ALTERAÇÕES** | `Camera3D.cpp` e `ZzzScene.cpp:1628` hoje só aceitam `F10`/`F11`/`VK_MBUTTON`/`MouseWheel` |
| Chat / IME UTF-8 confiável no Android | **VIÁVEL COM ALTERAÇÕES** | `android_bootstrap.cpp:1620, 6190` não trata completamente `ACTION_MULTIPLE`/UTF-8; requer ajuste ou ponte Java `EditText` |
| `ComboAssistant` semi-assistido | **VIÁVEL COM ALTERAÇÕES** | Requer integração por estado de animação/skill e respeito ao `ComboStateMachine.cs` do DK (nunca macro cego por delay) |
| Inteligência das 16 classes no Android | **VIÁVEL COM ALTERAÇÕES** | `MUGLOK_EXTENDED_CLASSES_16` hoje só compila em `_WIN32` (`Defined_Global.h`); Android roda 7 classes (`PBG_ADD_NEWCHAR_MONK=1`) |
| Duração exata restante de buffs de skill no HUD/`AutoBuff` | **DEPENDENTE DO SERVIDOR** | Pacote `0x07` envia estado ligado/desligado; `BuffTimeControl` usa `::SetTimer` Win32 e só tem tempo para itens `ITEM_ADD_OPTION` |
| Latência (ping ms) exata em tempo real | **DEPENDENTE DO SERVIDOR** | `ReceivePing` (`WSclient.cpp:6884`) apenas ecoa `SendPing()` sem medir RTT; exige protocolo/timestamp ou medição passiva de round-trip |
| Sincronização/cobrança do `MuHelper` oficial (`0xBF 0x51`/`0xAE`) | **DEPENDENTE DO SERVIDOR** | OpenMU já implementa (`MuHelper.cs`), mas o cliente precisa implementar os pacotes e regras de Zen |
| Safe-area / display cutout exato em `NativeActivity` (Android 11+) | **DEPENDENTE DE INVESTIGAÇÃO** | `ANativeActivity` puro não expõe `WindowInsets` sem pequena subclasse Java/JNI; validar em aparelho real com notch |
| `AutoReturn` em mapas especiais/eventos e retomada pós-morte em mapas custom | **DEPENDENTE DE INVESTIGAÇÃO** | Blood/Devil/Chaos Castle, Kalima e mapas custom (`TASK-103`) têm regras próprias de warp/saída e spawn pós-morte |
| Substituir `ZzzPath.h` (`PathFinding2`) por segundo motor de movimento | **NÃO RECOMENDADA** | Duplicaria lógica nativa estável e aumentaria risco de dessincronia e violação de `WalkSpeedValidator` |
| Bot de PvP ou macro de combo infinito por delay fixo | **NÃO RECOMENDADA** | Viola diretriz do projeto, gera rejeições em `SkillHitValidator` e degrada jogabilidade competitiva |
| Banco de dados externo / SQLite para telemetria | **NÃO RECOMENDADA** | Overhead desnecessário; ring-buffer fixo em memória + export local resolve integralmente |
| Replay visual completo nesta etapa | **NÃO RECOMENDADA** | Exige gravação determinística de viewport, animações e efeitos; custo/risco alto sem ganho imediato |
| Reativar `NEW_MUHELPER_ON` legado (`Defined_Global.h:22`) | **NÃO RECOMENDADA** | Código comentado, incompleto e acoplado a Win32; melhor construir `Platform/Automation/` limpo |

---

## 2. Detalhamento das Decisões Críticas

### 2.1 Por que `AutoBuff` é `VIÁVEL`, mas duração exata é `DEPENDENTE DO SERVIDOR`
- No cliente atual, `g_isCharacterBuff(&Hero->Object, eBuff_*)` diz com segurança se o buff está **ativo ou ausente**.
- Isso é suficiente para `AutoBuffController` renovar buffs caídos com segurança (e backoff anti-spam).
- Já exibir *"23s restantes"* no ícone exigiria o servidor enviar a duração restante real no pacote `0x07` (`TASK-190`). Inventar um contador local dessincronizado do servidor seria enganoso.

### 2.2 Por que `Smart Hunt` NÃO deve depender de `NEW_MUHELPER_ON` nem de `HelperSystem`
- `HelperSystem.cpp` / `HelperManager.cpp` / `HelperView.cpp` cuidam apenas de **pets/montarias** via Lua (`CharacterHelper.lua`).
- `NEW_MUHELPER_ON` possui apenas trechos soltos comentados (`Defined_Global.h:22`).
- O domínio `Platform/Automation/` reutiliza diretamente APIs estáveis e testadas do cliente (`PathFinding2`, `Attack`, `SendRequestUse`, `AutoGetItem`, `TownPortalScroll`), mantendo zero acoplamento com código legado quebrado.

### 2.3 Por que as 16 classes no Android ficam isoladas na Etapa E
- Ativar `MUGLOK_EXTENDED_CLASSES_16` no Android envolve revisar `CMakeLists.txt`, `Defined_Global.h`, `Data/` BMD v15 e consumo de RAM em dispositivos móveis.
- Isolar essa entrega em `TASK-184` garante que o jogador mobile receba controles multi-touch, HUD, Combat Engine e Smart Hunt estáveis nas 7 classes clássicas sem risco de regressão de boot.

### 2.4 Por que não há risco estrutural ao `Main.exe`
- Todo o código específico de toque/overlay vive em `Platform/MobileControls/`, que **não entra** em `Main.vcxproj`.
- Qualquer gancho em arquivo compartilhado (`ZzzScene.cpp`, `NewUIMainFrameWindow.cpp`, `NewUIMyInventory.cpp`, `Camera3D.cpp`) fica sob `#if defined(__ANDROID__)`.
- Os domínios `Combat/`, `Automation/` e `Telemetry/` são C++17 puro e opt-in no desktop.

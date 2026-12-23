# Auditoria Técnica do Projeto — MU Combat Engine + Smart Hunt

> **Escopo:** Fase Zero (somente auditoria e documentação, zero alterações de código ou build).
> **Base auditada:** Monorepo `/home/bob/MuGlok` (`client-crossplatform/` + `server-openmu/`).
> **Data:** 2026-12-21.

---

## 1. Resumo da Arquitetura Atual

| Camada | Windows (`Main.exe`) | Android (`libmu_android_bootstrap.so`) | Servidor (`server-openmu/`) |
|---|---|---|---|
| Entry point | `client-crossplatform/source/Winmain.cpp` (`WinMain`, `StartWindow`, `MainLoop`) | `client-crossplatform/android/app/src/main/cpp/android_bootstrap.cpp` (`android_main`, `HandleInput`, `RenderOriginalGameFrame`) | `MUnique/OpenMU` (`.NET 10`) |
| Build | `client-crossplatform/source/Main.vcxproj` (`Global Release\|Win32`, MSVC v143) | `client-crossplatform/android/app/src/main/cpp/CMakeLists.txt` (`arm64-v8a`, NDK/Ninja) + `android/app/build.gradle` | `dotnet build` (`server-openmu/src/`) |
| Renderização | `Platform/RenderBackend.{h,cpp}` (OpenGL) | `Platform/RenderBackend.{h,cpp}` + `OpenGLESRenderBackend.{h,cpp}` (OpenGL ES 2/3) | N/A |
| Classes ativas | **16 classes** (`MUGLOK_EXTENDED_CLASSES_16` / `MUGLOK_ADD_GROWLANCER` em `Defined_Global.h` sob `#if defined(_WIN32)`) | **7 classes clássicas** (`PBG_ADD_NEWCHAR_MONK=1` via `CMakeLists.txt`, sem as 9 classes `#8`–`#16`) | 16 classes configuradas (`SKILLS_16_CLASSES_MAP.md`) |
| Protocolo | `Platform/ProtocolProfile.{h,cpp}` (`openmu_s6`) + `SimpleModulusPortable.cpp` | Mesmo código compartilhado (`openmu_s6`) | OpenMU Season 6 (`44405`/`45901`/`5080`) |

### 1.1 Loop Principal e Ordem de Renderização
Em `client-crossplatform/source/ZzzScene.cpp` (`MainScene`, `LogInScene`, `CharacterScene`, `RenderMainScene`, `MoveMainCamera`, `UpdateSceneState`):
1. Cena 3D: `RenderTerrain` → `RenderCharactersClient` → `RenderItems` → `RenderEffects`.
2. Pass 2D: `BeginBitmap()` → `g_pNewUISystem->Render()` (`ZzzScene.cpp:2335`) → `RenderCursor()` (`ZzzScene.cpp:2350`) → `EndOpengl()`.
- **Ponto de gancho isolado para overlay Android:** imediatamente após `g_pNewUISystem->Render()` e antes de `EndOpengl()`, protegido por `#if defined(__ANDROID__)`.

### 1.2 Sistema de Input e UI
- **Camada compartilhada:** `Platform/GameMouseInput.{h,cpp}` e globais Win32/legadas: `MouseX`, `MouseY`, `MouseLButton`, `MouseLButtonPush`, `MouseLButtonPop`, `MouseRButton`, `MouseRButtonPush`, `MouseRButtonPop`, `MouseRButtonPress`, `MouseWheel`, `MouseOnWindow`.
- **Android (`android_bootstrap.cpp:6430-6500` e `6683-6740`):**
  - `AMOTION_EVENT_ACTION_DOWN`/`MOVE`/`UP` alimentam **apenas** `left_button`/`left_button_push`/`left_button_pop`.
  - `AMOTION_EVENT_ACTION_POINTER_DOWN`/`POINTER_UP` são no-ops (`return 1`) — **não há multi-touch**.
  - **`MouseRButton` (`VK_RBUTTON`) nunca é emitido no Android.**
- **Teclado/IME Android (`android_bootstrap.cpp:1620, 6190` + `Platform/AndroidWin32Compat.{h,cpp}` + `LegacyAndroidUiCompat.{h,cpp}`):**
  - Utiliza `ANativeActivity_showSoftInput` e tradução básica de `AKEY_EVENT`.
  - Não existe botão de **Chat** na tela para acionar `VK_RETURN` e não há ponte dedicada para `ACTION_MULTIPLE`/UTF-8 usada por IMEs modernos (Gboard / emuladores).
- **Janelas e Interface (`SEASON3B`):**
  - `NewUISystem.{h,cpp}` (`CNewUISystem`), `NewUIMainFrameWindow.cpp` (`CNewUIMainFrameWindow`, `CNewUIItemHotKey`, `CNewUISkillList`), `NewUIHotKey.cpp` (`CNewUIHotKey`), `NewUIMyInventory.{h,cpp}` (`CNewUIMyInventory`), `NewUIOptionWindow.cpp` (`CNewUIOptionWindow`), `NewUIChatInputBox.cpp` (`CNewUIChatInputBox`), `NewUIBuffWindow.cpp`.
- **Cursor PC:** `RenderCursor()` (`ZzzScene.cpp:2350`) continua desenhando a luva de mouse do desktop em telas touch.
- **Bug de hover obrigatório:** `CNewUISkillList::UpdateMouseEvent()` (`NewUIMainFrameWindow.cpp:1710-1745`) exige 1 frame prévio de `MouseLButtonPush == false && CheckMouseIn` para ir de `EVENT_NONE` para `EVENT_BTN_HOVER_CURRENTSKILL` antes de aceitar o clique. Em touch não existe hover prévio.

### 1.3 Câmera 3D
- `source/Camera3D.cpp` (`gCamera.Update()`) + `ZzzScene.cpp:1628` (`MoveMainCamera`).
- Atualmente controlada apenas por `F11` (toggle), `F10` (reset), arraste com `VK_MBUTTON` e `MouseWheel` — todos inacessíveis via toque.

---

## 2. Sistemas de Combate (Cliente vs Servidor)

### 2.1 Fluxo Real no Cliente (`source/ZzzInterface.cpp`)
- **`SelectObjects()` (`ZzzInterface.cpp:8151-8310`):**
  - Faz raycast `CollisionDetectLineToOBB(MousePosition, MouseTarget, o->OBB)` definindo `SelectedCharacter`, `SelectedNpc`, `SelectedItem`, `SelectedOperate`.
  - Mantém suporte ao auto-ataque clássico (`g_pOption->IsAutoAttack() && Attacking != -1`), mas **limpa `SelectedCharacter` quando qualquer botão do mouse (`MouseLButton`, `MouseLButtonPush`, `MouseRButton`, `MouseRButtonPush`) está pressionado**.
  - Alterna prioridade `CKind_1` para `KIND_PLAYER` quando a skill ativa é suporte/cura (`AT_SKILL_HEALING..ATTACK`, `AT_SKILL_WIZARDDEFENSE`, `AT_SKILL_RECOVER`, `AT_SKILL_ALICE_THORNS`, `AT_SKILL_TELEPORT_B`, e upgrades Master `AT_SKILL_*_UP`).
  - Verifica `VK_MENU` (`Alt`) para priorizar coleta de item no chão (`SelectItem()`).
- **`Attack(CHARACTER *c)` (`ZzzInterface.cpp:6859-7040+`):**
  - Dispara skills via `MouseRButtonPush || MouseRButton` (ou `MouseRButtonPress` para habilidades carregáveis como `AT_SKILL_BLAST_HELL`), ou `Attacking == 2` no auto-ataque.
  - Bloqueia execução em `eDeBuff_Stun`, `eDeBuff_Sleep`, `eBuff_DuelWatch` e `SafeZone` (exceto buffs permitidos como `AT_SKILL_HEALING`, `AT_SKILL_DEFENSE`, `AT_SKILL_ATTACK`, `AT_SKILL_WIZARDDEFENSE`, `AT_SKILL_VITALITY`, `AT_SKILL_INFINITY_ARROW`, `AT_SKILL_SWELL_OF_MAGICPOWER`).
  - Valida `CheckSkillUseCondition(o, Skill)` (`ZzzInterface.cpp:8452`) e `gSkillManager.DemendConditionCheckSkill(Skill)`.
  - Despacha para handlers específicos: `AttackRagefighter` (`2787`), `AttackElf` (`4796`), `AttackKnight` (`5181`), `AttackWizard` (`5818`), `AttackCommon` (`6532`) (e `DispatchExtendedClassSkill` nas classes estendidas no PC).
- **`MoveHero()` (`ZzzInterface.cpp:7448-8150`):**
  - Gerencia movimento, orientação, `StandTime`, follow (`g_iFollowCharacter`), ataque básico (`MouseLButton` + `CheckAttack()` → `Attacking = 1`, `MOVEMENT_ATTACK`), interação com NPC (`MOVEMENT_TALK`), coleta (`MOVEMENT_GET`), operação de objetos (`MOVEMENT_OPERATE`) e caminhada por terreno (`RenderTerrainTile` → `TerrainWall` → `PathFinding2` → `SendMove`).
  - Invoca `Attack(Hero)` no final do ciclo.
- **Auto-ataque (`TASK-158`):** `CNewUIOptionWindow` persiste `AUTOATTACK_ON` via `SaveOptions()` (`C1 F3 30`), e o servidor define `AUTOATTACK_ON` como padrão em `CreateDefaultKeyConfiguration()`.

### 2.2 `CSkillManager` (`source/SkillManager.{h,cpp}`)
- `FindHeroSkill(ActionSkillType)` — consulta `CharacterAttribute->Skill[0..SkillNumber-1]`.
- `GetSkillInformation(iType, iLevel, name, piMana, piDistance, piSkillMana)` — lê `SkillAttribute[iType]` (`Mana`, `Distance`, `AbilityGuage`/AG).
- `GetSkillInformation_Energy` / `GetSkillInformation_Charisma` / `GetSkillInformation_Damage`.
- `GetSkillDistance(Index, CHARACTER*)` — soma `+2` se montado em Dark Horse (`MODEL_HELPER+4`).
- `CheckSkillDelay(SkillIndex)` / `CalcSkillDelay(time)` — controla `CharacterAttribute->SkillDelay[SkillIndex]`; inclui bypass de `Charisma` fora do Dark Lord sob `MUGLOK_ADD_GROWLANCER`.
- `MasterSkillToBaseSkillIndex(int)` — mapeia upgrades Master para skill base.
- `DemendConditionCheckSkill(WORD)` — checa pré-requisitos de atributos.

### 2.3 Sistema de Buffs (`source/w_Buff*.{h,cpp}`, `source/NewUIBuffWindow.cpp`)
- Consulta binária de buff ativo: `g_isCharacterBuff(&Hero->Object, eBuff_*)` e `g_isCharacterBufflist(...)`.
- **Limitação crítica identificada:** `BuffTimeControl` (`source/w_BuffTimeControl.{h,cpp}`) usa `::SetTimer(g_hWnd, ...)` (API Win32) e só conhece duração quando o item existe em `ITEM_ADD_OPTION.m_Time` ou quando o pacote traz tempo explícito. O pacote comum de buffs do OpenMU (`0x07`) notifica ativação/desativação, **não duração restante em segundos**.

### 2.4 Tabela: Local vs Confirmado pelo Servidor

| Mecânica | Decisão/Validação Local (Cliente) | Validação Autoritativa (OpenMU) |
|---|---|---|
| Seleção de alvo | `SelectObjects()` / `CollisionDetectLineToOBB` | `Target` precisa estar ativo e no viewport (`Observers.Contains`) |
| Alcance | `GetSkillDistance()` + aproximação via `PathFinding2` | `TargetedSkillDefaultPlugin.cs` exige `IsInRange(target.Position, skill.Range + 2)` |
| Mana / AG / Munição | Pré-check visual em `SkillAttribute` / `CheckArrow()` | `TryConsumeForSkillAsync` e `Stats.AmmunitionAmount` em `AttackActionValidator.cs` |
| Cooldown de skill | `SkillDelay[]` em `CSkillManager` | `SkillHitValidator.cs` (`AnimationCounter`, replay window, área e delay) |
| Combo DK | Envio sequencial de skills | `ComboStateMachine.cs` (servidor decide e envia `ShowComboAnimationAsync`) |
| Dano / Morte / XP | Apenas renderiza resposta | `HitAction.cs`, `TargetedSkillDefaultPlugin.cs`, `AreaSkillAttackAction.cs` |
| Poção | `EnableUse` + `SendRequestUse(iIndex, 0)` | `RecoverConsumeHandlerPlugIn.cs` impõe `player.PotionCooldownUntil` |
| Coleta (Loot) | `AutoGetItem()` (`< 300` unidades ≈ 3 tiles) | `PickupItemAction.cs` (`MaximumPickupDistance = 3`, trade, dono, espaço, Zen) |
| Movimento | `PATH::FindPath` / `CheckWall` / `TerrainWall` | `WalkSpeedValidator.cs` (janela deslizante de 15s) |
| Buffs ativos | `g_isCharacterBuff()` (ligado/desligado) | Servidor aplica/remove efeito e dispara pacote `0x07` |

---

## 3. Sistemas de Movimentação e Pathfinding

- **Motor nativo:** `client-crossplatform/source/ZzzPath.h` (`class PATH`, `FindPath`, `PathFinding2`).
- **Grade:** `256 × 256` tiles (`TerrainWall[TERRAIN_INDEX(x, y)]`).
- **Atributos respeitados:** `TW_NOMOVE`, `TW_NOGROUND`, `TW_SAFEZONE`, `TW_CHARACTER`, `TW_ACTION`, `TW_HEIGHT`, `TW_CAMERA_UP`.
- **Fluxo:** `PathFinding2(sx, sy, tx, ty, &c->Path, Distance)` → `SendMove(c, o)` → `MovePath(c)` → `MoveCharacterPosition(c)` → `CheckGate()`.
- **Conclusão:** o pathfinding e a detecção de colisão já são completos e compatíveis com o servidor. **Não há justificativa técnica para substituí-los**; tanto o joystick virtual quanto o Smart Hunt devem apenas calcular destinos caminháveis próximos e delegar para `PathFinding2` + `SendMove`.

---

## 4. Sistemas de Inventário, Poções e Coleta

- **`CNewUIMyInventory` (`source/NewUIMyInventory.{h,cpp}`):**
  - Consulta e busca: `FindItem`, `FindItemByKey`, `FindItemIndex`, `FindItemReverseIndex`, `IsItem`, `GetNumItemByKey`, `GetNumItemByType`, `FindManaItemIndex`.
  - Espaço livre: `FindEmptySlot(int cx, int cy)` e `FindEmptySlot(ITEM*)`.
  - Equipamento e durabilidade: `IsEquipable`, `GetDurabilityPointedItem`, `IsRepairEnableLevel`, `SetRepairMode`, `ToggleRepairMode`.
  - Uso/equipamento por botão direito: depende de `MouseRButtonPush`/`MouseRButtonPop` (`NewUIMyInventory.cpp`).
- **`CNewUIItemHotKey` (`source/NewUIMainFrameWindow.cpp:1120-1210`):**
  - Gerencia atalhos `Q`, `W`, `E`, `R` (`HOTKEY_Q..R`) com resolução automática para poções de HP (`ITEM_POTION+0..3`) e Mana (`ITEM_POTION+4..6`).
  - Bloqueia sobreposição de Secret Potions (`ITEM_POTION+78..82`) verificando `eBuff_SecretPotion1..5`.
  - Dispara consumo via `SendRequestUse(iIndex, 0)` (corrigido em `TASK-014` com decremento por frame de `EnableUse` em `ZzzScene.cpp`).
- **Coleta (`CNewUIHotKey::AutoGetItem`, `source/NewUIHotKey.cpp:467-504`):**
  - Verifica ausência de item no cursor (`GetPickedItem() == NULL`), `VK_SPACE`, foco fora do chat e cursor acima da barra inferior (`429`).
  - Varre `Items[0..MAX_ITEMS-1]` vivos/visíveis com `VectorLength(vDir) < 300` (~3 tiles), define `MOVEMENT_GET`, `ItemKey = i`, `g_bAutoGetItem = true` e chama `Action(Hero, pObj, true)` → `SendRequestGetItem`.

---

## 5. Comunicação Cliente-Servidor e Autoridade OpenMU

### 5.1 Pacotes Principais Auditados (`WSclient.cpp` / `wsclientinline.h`)
- **Envio:** movimento (`0xD4`/`0xDF`), ataque físico (`0x15`/`0xD3`), skill targeted (`0x19`), skill área/contínua (`0x1E`), hit área (`0xDB`), uso de item (`0x26`), coleta (`0x22`), equipar/mover (`0x24`), reparo (`0x35`), warp (`0x8E 0x02` / `/move`), opções/hotkeys (`0xF3 0x30`), resposta de ping (`SendPing` `0x0E`).
- **Recebimento (fontes reais para telemetria):**
  - `ReceiveDamage` (`WSclient.cpp:3087`) e `ReceiveAttackDamage` (`3220`) — dano causado/recebido.
  - `ReceiveDie` (`5791`), `ReceiveDieExp` (`5621`), `ReceiveDieExpLarge` (`5683`) — abates e XP real.
  - `ReceiveCreateItemViewport` (`5855`), `ReceiveDeleteItemViewport` (`5885`), `ReceiveGetItem` (`5904`) — drops e coleta confirmada.
  - `ReceiveMagic` (`3992`), `ReceiveMagicContinue` (`5040`), `ReceiveMagicFinish` (`3737`) — execuções confirmadas.
  - `ReceivePing` (`6884`) — atualmente apenas chama `SendPing()`, **sem calcular RTT no cliente**.

### 5.2 Validações Já Ativas no OpenMU (`server-openmu/src/GameLogic/`)
- `PlayerActions/Skills/AttackActionValidator.cs` — bloqueia `IsStunned`, `IsAsleep`, `IsAtSafezone()`, exige arma se `MovesToTarget`, exige munição e consulta `IsAttackAllowedAsync`.
- `PlayerActions/Skills/TargetedSkillDefaultPlugin.cs` — alvo ativo, `CheckSkillTargetRestrictions`, alcance `skill.Range + 2` (com reenvio `ObjectMovedAsync`), `TryConsumeForSkillAsync`.
- `PlayerActions/Skills/AreaSkillAttackAction.cs` + `SkillHitValidator.cs` — `AnimationCounter` (`1..0x32`), janela anti-replay (`SkillHitCounterReplayWindowMs`), validação espacial de área e `MaxAnimationToHitDelay = 10s`.
- `ComboStateMachine.cs` — validação autoritativa da sequência de combo (`SkillComboDefinition`, `MaximumCompletionTime`).
- `PlugIns/WalkSpeedValidator.cs` — janela deslizante de 15s (`NormalStepDelayMs = 300.0`, `MinStepDelayMs = 50.0`).
- `PlayerActions/Items/PickupItemAction.cs` — `MaximumPickupDistance = 3`, bloqueio em Trade aberto, dono/party do drop, espaço e limite de Zen.
- `PlayerActions/ItemConsumeActions/ItemConsumeAction.cs` + `RecoverConsumeHandlerPlugIn.cs` — impõe `player.PotionCooldownUntil`, recovery em steps e destruição quando durabilidade chega a 0.
- `PlayerActions/ItemConsumeActions/TownPortalScrollConsumeHandlerPlugIn.cs` + `PlayerActions/WarpAction.cs` — retorno à safezone via Town Portal Scroll (`14:10`) e warp via lista (`0x8E 0x02`) com checagem de nível/Zen/requisitos.
- `MuHelper/MuHelper.cs` + `GameServer/MessageHandler/MuHelper/*` — OpenMU já implementa protocolo oficial de MU Helper (`0xBF 0x51` start/stop + cobrança de Zen + `0xAE` persistência).

---

## 6. Auditoria de Classes Existentes

O mapeamento completo de todas as skills encontra-se em [SKILLS_16_CLASSES_MAP.md](file:///home/bob/MuGlok/docs/SKILLS_16_CLASSES_MAP.md).

| Grupo | Classes | Disponibilidade PC (`_WIN32`) | Disponibilidade Android Atual |
|---|---|---|---|
| Clássicas (`#1`–`#7`) | DW, DK, Fairy Elf, MG, DL, Summoner, Rage Fighter | Ativas | Ativas (`PBG_ADD_NEWCHAR_MONK=1`) |
| Estendidas (`#8`–`#16`) | Grow Lancer, Rune Wizard, Slayer, Gun Crusher, White Wizard, Mage (Lemuria), Illusion Knight, Alchemist, Crusader | Ativas (`MUGLOK_EXTENDED_CLASSES_16`) | **Ainda desativadas** no `CMakeLists.txt`/`Defined_Global.h` |

**Impacto arquitetural:** o catálogo de combate por classe deve suportar as 16 classes com base em `SKILLS_16_CLASSES_MAP.md`, mas as Etapas A–D não devem depender de portar `#8`–`#16` para Android (isso é isolado em tarefa dedicada na Etapa E).

---

## 7. Descobertas Críticas — Sistemas Enganosos, Lacunas e Riscos

1. **`HelperSystem.cpp` / `HelperManager.cpp` / `HelperView.cpp` NÃO são o MU Helper de caça.**
   - São apenas o subsistema Lua de renderização de **pets e montarias** (`CharacterHelper.lua`, Fenrir/Dino/Imp).
2. **`NEW_MUHELPER_ON` está desativado e incompleto (`Defined_Global.h:22`).**
   - `//#define NEW_MUHELPER_ON` possui apenas ganchos parciais em `NewUISystem.cpp`, `WSclient.cpp`, `ZzzScene.cpp` e `NewUIHotKey.cpp`. Não deve ser reativado às cegas.
3. **Zero multi-touch e zero `MouseRButton` no Android.**
   - Impede andar + atacar simultaneamente, impede conjurar skills via `Attack()` e impede equipar/usar itens por botão direito no inventário.
4. **Hover-gate em `CNewUISkillList::UpdateMouseEvent()`.**
   - Exige um frame prévio de hover antes do clique, prejudicando seleção direta por toque.
5. **Buffs sem duração restante confiável do servidor (`0x07`).**
   - `BuffTimeControl` depende de `::SetTimer` Win32; o cliente só sabe confiavelmente se o buff está ativo ou inativo (`g_isCharacterBuff`).
6. **RTT/Ping não medido no cliente.**
   - `ReceivePing` (`WSclient.cpp:6884`) apenas ecoa `SendPing()` sem registrar timestamp.
7. **Risco de conflito com `WalkSpeedValidator` e `SkillHitValidator`.**
   - Qualquer movimentação artificial fora de `PathFinding2` ou spam de pacotes de skill/poção será rejeitado pelo servidor ou gerará logs `Probably Hacker`.
8. **Risco de regressão no Windows (`Main.exe`).**
   - Qualquer alteração não isolada por `#if defined(__ANDROID__)` ou módulo opt-in pode quebrar os controles tradicionais de mouse/teclado do PC.

---

## 8. Ativos Reutilizáveis Confirmados

- `PATH::FindPath` / `PathFinding2` / `CheckWall` (`ZzzPath.h`, `ZzzInterface.cpp`)
- `Attack()` / `CheckAttack()` / `CheckSkillUseCondition()` (`ZzzInterface.cpp`)
- `CSkillManager` (`SkillManager.{h,cpp}`)
- `g_isCharacterBuff` / `g_isCharacterBufflist` (`w_Buff.{h,cpp}`)
- `CNewUIMyInventory` (`NewUIMyInventory.{h,cpp}`) e `CNewUIItemHotKey` (`NewUIMainFrameWindow.cpp`)
- `CNewUIHotKey::AutoGetItem()` (`NewUIHotKey.cpp`)
- `SendRequestUse`, `SendRequestGetItem`, `SendRequestMagic`, `SendRequestMagicContinue`, `SendMove`, `SendRequestWarp` (`wsclientinline.h`)
- Handlers `ReceiveDamage`, `ReceiveAttackDamage`, `ReceiveDie`, `ReceiveDieExp*`, `ReceiveGetItem`, `ReceiveMagic*` (`WSclient.cpp`)
- `ProtocolProfile` (`Platform/ProtocolProfile.{h,cpp}`) e `Camera3D` (`Camera3D.cpp`)
- Suporte nativo no OpenMU a `TownPortalScroll`, `WarpAction`, `ComboStateMachine` e (opcionalmente no futuro) `MuHelper` (`0xBF 0x51`/`0xAE`).

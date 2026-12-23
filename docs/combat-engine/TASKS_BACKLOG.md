# Backlog Detalhado — MU Combat Engine + Smart Hunt

> **Continuidade:** segue `PROJECT_MEMORY/BACKLOG.md` (`TASK-158` foi a última task concluída).
> **Escopo:** 31 tasks principais (`TASK-159`–`TASK-189`) + 3 tasks opcionais/servidor (`TASK-190`–`TASK-192`).
> **Estado atual:** todas em `PLANNED` (nenhuma iniciada; aguardando aprovação).

> **Legenda de complexidade relativa:** `XS` (< 2h), `S` (2–4h), `M` (1 dia), `L` (2+ dias).

---

## Etapa A — Fundação Mobile (Android-only)

### `TASK-159` — Tipos base e `MobileTouchRouter` (Multi-touch)
- **Identificação:** Domínio `MobileControls` · Etapa A · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** `android_bootstrap.cpp:6430-6500` e `6683-6740` tratam apenas 1 ponteiro (`left_button`); `ACTION_POINTER_DOWN/UP` retornam `1` sem efeito, impedindo andar + atacar/beber poção ao mesmo tempo.
- **Proposta:** Criar `client-crossplatform/source/Platform/MobileControls/MobileControlsTypes.h` e `MobileTouchRouter.{h,cpp}` com rastreamento por `pointerId` (owner exclusivo: `HudJoystick`, `HudButton`, `NativeUi`, `WorldGesture`, `WorldTap`), prevenção de duplicidade e `ReleaseAllPointers()` para `ACTION_CANCEL`/`APP_CMD_PAUSE`. Conectar em `android_bootstrap.cpp`.
- **Riscos:** Windows `Main.exe`: nenhum (fora de `Main.vcxproj`, `#if defined(__ANDROID__)`). Android: conflito de owner se UI nativa mudar visibilidade no meio de um toque (mitigar com validação no `OnPointerMove`). Servidor/Protocolo: nenhum. Desempenho: zero alocação por evento (array fixo de até 10 ponteiros). Regressão: baixo.
- **Testes:** Unitários (`test/mobile-controls/MobileTouchRouterTests.cpp`: 2–5 dedos simultâneos, cancelamento, pause, perda de owner); integração (`android_bootstrap.cpp`); manual (tocar em 2 áreas no MuMu); regressão (smoke login/char-select Android).
- **Critérios de aceite:** Aprovar quando `pointerId` distintos forem independentes e `ReleaseAllPointers()` liberar 100% dos estados sem travar botão. Rejeitar se houver ponteiro preso após `ACTION_CANCEL`.
- **Dependências:** Nenhuma (primeira task recomendada). Paralelizável com: `TASK-170` (após definição de contratos).

### `TASK-160` — Emissão real de `MouseRButton` + `MobileGestureRecognizer`
- **Identificação:** Domínio `MobileControls` · Etapa A · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** `MouseRButton`/`MouseRButtonPush`/`MouseRButtonPop` nunca são emitidos no Android, quebrando conjuração de skills (`ZzzInterface.cpp:6913`), uso/equipamento de itens (`NewUIMyInventory.cpp`) e `ALT+RButton`.
- **Proposta:** Criar `MobileGestureRecognizer.{h,cpp}` detectando `Tap`, `LongPress` (≈350 ms) e `DoubleTap` (com limiar de movimento para não conflitar com drag) e expor emissão explícita de `MouseRButton` em `android_bootstrap.cpp` / `GameMouseInput`.
- **Riscos:** Windows: nenhum (`#if defined(__ANDROID__)`). Android: disparo acidental de botão direito ao arrastar câmera/mapa (mitigar cancelando timer se deslocamento exceder threshold). Servidor/Protocolo: nenhum. Desempenho: baixo (cálculo O(1)). Regressão: médio se `MouseRButton` ficar preso (usar release garantido no `ACTION_UP`).
- **Testes:** Unitários (long-press, cancelamento por drag, double-tap); integração (conjurar skill e usar poção via long-press); manual no MuMu; regressão de clique esquerdo simples.
- **Critérios de aceite:** Long-press em item/mundo emite ciclo limpo `Push → Hold → Pop` de `MouseRButton`. Rejeitar se arraste disparar `MouseRButton` falso.
- **Dependências:** `TASK-159`.

### `TASK-161` — Remoção de hover-gate em `CNewUISkillList` e ocultação de cursor touch
- **Identificação:** Domínio `MobileControls` / UI · Etapa A · Prioridade `P0` · Complexidade `XS`
- **Diagnóstico:** `NewUIMainFrameWindow.cpp:1710-1745` exige 1 frame com `MouseLButtonPush == false && CheckMouseIn` antes de aceitar clique em skill; `RenderCursor()` (`ZzzScene.cpp:2350`) desenha luva de mouse PC sobre a tela touch.
- **Proposta:** Alterar `CNewUISkillList::UpdateMouseEvent()` e `RenderCursor()` sob `#if defined(__ANDROID__)` (permitir clique direto no primeiro toque em modo touch; ocultar luva quando não houver ponteiro mouse físico).
- **Riscos:** Windows: nenhum (`#if defined(__ANDROID__)`). Android: seleção dupla se toque permanecer ativo por 2 frames (consumir `MouseLButtonPush`). Servidor/Protocolo: nenhum. Desempenho: positivo (1 draw a menos). Regressão: baixo.
- **Testes:** Unitários (n/a — UI legada); integração/manual (abrir barra de skills e trocar skill com 1 toque no MuMu; verificar ausência da luva de mouse); regressão (`Main.exe` mantém hover e cursor).
- **Critérios de aceite:** Troca de skill em 1 toque sem hover prévio e cursor oculto no Android. Rejeitar se afetar PC.
- **Dependências:** `TASK-159`. Paralelizável com: `TASK-160`.

### `TASK-162` — Toque, tooltip e drag-and-drop no `CNewUIMyInventory`
- **Identificação:** Domínio `MobileControls` / UI · Etapa A · Prioridade `P1` · Complexidade `M`
- **Diagnóstico:** No inventário (`NewUIMyInventory.cpp`), tooltips dependem de hover e uso/equipamento dependem de botão direito; tocar para ver status sem arrastar ou equipar acidentalmente exige tratamento touch explícito.
- **Proposta:** Sob `#if defined(__ANDROID__)`, tap curto seleciona item e exibe tooltip, long-press/double-tap dispara uso/equipamento (`MouseRButton` / `SendRequestUse` / `SendRequestEquipmentItem`) e arraste contínuo acima do limiar mantém drag-and-drop nativo.
- **Riscos:** Windows: nenhum. Android: conflito entre drag para mover slot e long-press para usar/consumir joia. Servidor/Protocolo: nenhum (usa pacotes nativos `0x24`/`0x26`). Desempenho: baixo. Regressão: médio (inventário/baú/trade).
- **Testes:** Unitários (estado `Tap`/`Preview`/`Drag`/`LongPress` no recognizer); manual (equipar/desequipar set, beber poção, mover item entre slots e usar joia no MuMu); regressão de trade/baú.
- **Critérios de aceite:** Ver tooltip com 1 toque, equipar/usar com double-tap/long-press e mover slot com drag sem disparo acidental de consumo. Rejeitar se item desaparecer ou duplicar visualmente.
- **Dependências:** `TASK-160`.

### `TASK-163` — Gate de regressão da Etapa A (Android + PC)
- **Identificação:** Domínio `Quality` · Etapa A · Prioridade `P0` · Complexidade `S`
- **Diagnóstico:** Necessário validar a fundação multi-touch e `MouseRButton` antes de construir HUD sobre ela.
- **Proposta:** Executar suíte `test/mobile-controls/` no WSL, compilar APK dev incremental **sem `-WithClientData`** via `tools/build-android-apk-safe.ps1`, validar ao vivo no MuMu Player e rodar check de compilação `MSBuild Main.vcxproj`.
- **Riscos:** Nenhum de código.
- **Testes:** Unitários, integração ao vivo e regressão PC.
- **Critérios de aceite:** 100% testes unitários verdes, `Main.exe` sem erros, APK dev funcional com multi-touch + skill em 1 toque + inventário touch OK. Rejeitar se houver travamento de ponteiro ou regressão no PC.
- **Dependências:** `TASK-159`, `TASK-160`, `TASK-161`, `TASK-162`.

---

## Etapa B — Controles de Combate & HUD Mobile (Android-only)

### `TASK-164` — `MobileVirtualJoystick` sobre `PathFinding2`
- **Identificação:** Domínio `MobileControls` · Etapa B · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** Tap-to-walk no chão é impreciso com o dedo cobrindo o personagem/monstros, mas o jogo já possui `PathFinding2` (`ZzzPath.h`) e `WalkSpeedValidator` no servidor.
- **Proposta:** Criar `MobileVirtualJoystick.{h,cpp}` com zona morta, normalização vetorial, suporte diagonal, sensibilidade configurável e projeção de destino a 2–4 tiles ao redor de `Hero` validando `TerrainWall` antes de chamar `PathFinding2` + `SendMove`. Manter tap-to-walk fora da área do joystick.
- **Riscos:** Windows: nenhum. Android: spam de `SendMove` se enviado todo frame (limitar a intervalo/mudança de direção compatível com `NormalStepDelayMs = 300ms`). Servidor: violar `WalkSpeedValidator` se não respeitar ritmo de passos. Desempenho: baixo (recalcula destino em mudança angular/tile). Regressão: baixo.
- **Testes:** Unitários (deadzone, diagonais, clamp unitário, projeção de tile); integração (`PathFinding2` + `SendMove` com 0 warnings em `/tmp/openmu-live.log`); manual (andar 360° e contornar obstáculos em Lorencia).
- **Critérios de aceite:** Movimento contínuo fluido em 8+ direções, coexistence com tap em NPC/chão, zero `WalkSpeedValidator` violation no servidor. Rejeitar se personagem travar em parede ou teleportar.
- **Dependências:** `TASK-163`.

### `TASK-165` — `MobileHudOverlay` base + layout responsivo / safe area
- **Identificação:** Domínio `MobileControls` · Etapa B · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** Não existe camada visual para controles mobile; telas variam entre `16:9`, `20:9` com notch e tablets, e a overlay não pode aparecer em Login/Seleção de personagem.
- **Proposta:** Criar `MobileHudOverlay.{h,cpp}` renderizado via `RenderBackend` OpenGL ES em um único gancho `#if defined(__ANDROID__)` logo após `g_pNewUISystem->Render()` (`ZzzScene.cpp:2335`), com safe-area configurável, escala/opacidade e auto-ocultação fora de `MAIN_SCENE` ou quando janelas ocuparem toda a tela.
- **Riscos:** Windows: nenhum. Android: sobreposição em janelas nativas (`CNewUIMyInventory`, lojas, baú) e custo de draw calls. Servidor/Protocolo: nenhum. Desempenho: agrupar quads simples em poucos draw calls, zero textura proprietária extra. Regressão: baixo.
- **Testes:** Unitários (cálculo de rects responsivos em `1280x720`, `2400x1080`, `2048x1536`, `3440x1440` e hit-testing); manual (login, char-select, mundo aberto, inventário aberto).
- **Critérios de aceite:** HUD ausente no login/char-select, visível e sem cortes/sobreposição no gameplay, hit-boxes exatamente alinhadas ao visual. Rejeitar se bloquear botão nativo do inventário/menu.
- **Dependências:** `TASK-163`. Paralelizável com: `TASK-164`.

### `TASK-166` — Cluster de combate (Ataque, Alvo, Coleta, 4 Skills, Poções `Q/W/E/R`)
- **Identificação:** Domínio `MobileControls` · Etapa B · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** Poções (`Q/W/E/R`), coleta (`Space` / `AutoGetItem`), ataque com skill (`MouseRButton`) e troca de skill não possuem botões alcançáveis pelo polegar direito.
- **Proposta:** Adicionar ao `MobileHudOverlay` + `MobileTouchRouter`: botão grande **Atacar/Skill** (press/hold dispara `MouseRButton` no alvo atual/próximo), botão **Alvo** (cicla monstro/NPC próximo), botão **Coleta** (dispara `AutoGetItem`), 4 slots rápidos de Skill (troca imediata) e botões `Q/W/E/R` com contagem real via `CNewUIItemHotKey::GetHotKeyItemIndex` / `GetNumItemByType`.
- **Riscos:** Windows: nenhum. Android: conflito de touch simultâneo com joystick se `pointerId` não for isolado. Servidor: respeitar `PotionCooldownUntil` e `SkillDelay`. Desempenho: atualizar contadores de poção por evento ou a cada ≥200 ms, nunca buscando o inventário inteiro por frame. Regressão: baixo.
- **Testes:** Unitários (layout cluster, binding de slots); integração (consumo de poção, coleta, skill hold); manual (andar no joystick + soltar skill + beber poção simultaneamente).
- **Critérios de aceite:** Todos os botões funcionam com o joystick pressionado, contadores de poção refletem estoque real e loot próximo é coletado com 1 toque. Rejeitar se soltar skill cancelar o joystick.
- **Dependências:** `TASK-164`, `TASK-165`.

### `TASK-167` — Barra retrátil de atalhos, Chat/IME UTF-8 e menu contextual de jogador
- **Identificação:** Domínio `MobileControls` · Etapa B · Prioridade `P1` · Complexidade `L`
- **Diagnóstico:** Atalhos `M`, `Tab`, `V`, `C`, `P`, `G`, `D`, `B`, `ESC`, `Alt`, `Ctrl` e `Enter` (chat) existem apenas no teclado; IME Android moderno (`ACTION_MULTIPLE`/UTF-8) tem suporte incompleto em `android_bootstrap.cpp:1620, 6190`; `Alt+RButton` em jogadores é impossível no touch.
- **Proposta:** (1) Barra superior/lateral retrátil no `MobileHudOverlay` acionando os mesmos toggles de `CNewUISystem`/`CNewUIHotKey`; (2) botão **Chat** + melhoria da entrada UTF-8/IME no Android (sem mexer em Win32); (3) menu contextual rápido (Trade/Party/Duel/Follow) ao selecionar/segurar outro jogador.
- **Riscos:** Windows: nenhum. Android: foco travado do teclado virtual ou barra retrátil cobrindo buff window. Servidor/Protocolo: nenhum (reusa comandos/pacotes nativos). Desempenho: baixo. Regressão: médio em entrada de texto login/senha (testar obrigatoriamente).
- **Testes:** Integração/manual (abrir cada janela por 1 toque, enviar `/move` e chat com acentos, abrir Trade/Party em outro personagem no MuMu, login/senha intactos).
- **Critérios de aceite:** 100% dos atalhos acessíveis sem teclado físico, chat envia mensagens UTF-8 e menu de jogador dispara Trade/Party. Rejeitar se quebrar login/senha no Android.
- **Dependências:** `TASK-165`. Paralelizável com: `TASK-166`.

### `TASK-168` — Câmera 3D touch (Pinça, Rotação 2 dedos e Reset)
- **Identificação:** Domínio `MobileControls` · Etapa B · Prioridade `P2` · Complexidade `S`
- **Diagnóstico:** `Camera3D.cpp` / `ZzzScene.cpp:1628` dependem de `F10`/`F11`, `VK_MBUTTON` e `MouseWheel`.
- **Proposta:** Conectar gestos `PinchZoom` e `TwoFingerRotate` do `MobileGestureRecognizer` ao ajuste suave de zoom e ângulo em `Camera3D.cpp` (`#if defined(__ANDROID__)`), além de botão Reset (`F10`) na barra retrátil. Só ativar gesto quando **ambos** os dedos pertencerem à camada `WorldGesture` (nunca joystick/HUD).
- **Riscos:** Windows: nenhum. Android: disparo acidental de movimento ao aproximar 2 dedos ou limites extremos de zoom/ângulo atravessando terreno. Servidor/Protocolo: nenhum. Desempenho: baixo. Regressão: baixo.
- **Testes:** Unitários (pinça e delta angular no recognizer, clamp de zoom); manual (zoom in/out, rotação e reset sem mover o herói).
- **Critérios de aceite:** Zoom e rotação suaves com 2 dedos livres sem mover o personagem; reset restaura ângulo padrão. Rejeitar se conflitar com joystick + ataque simultâneos.
- **Dependências:** `TASK-160`, `TASK-164`.

### `TASK-169` — Gate de validação simultânea da Etapa B
- **Identificação:** Domínio `Quality` · Etapa B · Prioridade `P0` · Complexidade `S`
- **Diagnóstico:** Validar interação conjunta entre joystick, botões de combate, atalhos, chat e câmera no emulador real.
- **Proposta:** Rodar suíte `test/mobile-controls/`, APK dev incremental sem `-WithClientData` e roteiro manual de estresse multi-touch (2–3 dedos, troca de mapa, perda de foco/minimizar app).
- **Riscos:** Nenhum de código.
- **Testes:** Unitários, integração OpenMU (checar ausência de warnings), regressão PC (`MSBuild`).
- **Critérios de aceite:** Sessão contínua de combate em Lorencia/mapa de hunt usando apenas touch sem erro, crash ou warning no servidor. Rejeitar se algum botão travar ou joystick congelar após minimizar.
- **Dependências:** `TASK-164`, `TASK-165`, `TASK-166`, `TASK-167`, `TASK-168`.

---

## Etapa C — Competitive Combat Engine (`Platform/Combat/`)

### `TASK-170` — `CombatTypes.h` e `TargetManager` (Lock, Cycle, Smart Target)
- **Identificação:** Domínio `Combat` · Etapa C · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** `SelectObjects()` (`ZzzInterface.cpp:8151-8310`) depende de raycast sob o cursor e limpa `SelectedCharacter` sempre que um botão do mouse está pressionado, dificultando travamento e troca de alvo no combate.
- **Proposta:** Criar `client-crossplatform/source/Platform/Combat/CombatTypes.h` e `TargetManager.{h,cpp}` (C++17 puro sobre snapshots de entidades) com: seleção manual prioritária, `LockTarget`/`UnlockTarget`, `CycleNextTarget()`, `SelectSmartTarget()` (distância, validade, alcance da skill, filtro `KIND_MONSTER`/`KIND_PLAYER`), limpeza automática na morte ou saída do viewport. Integrar sem alterar o comportamento padrão do PC.
- **Riscos:** Windows: nenhum (opt-in). Android: alvo morto permanecer travado ou travar em NPC por engano. Servidor/Protocolo: nenhum. Desempenho: varredura controlada (≥150 ms ou sob demanda no clique do botão Alvo). Regressão: baixo.
- **Testes:** Unitários (`test/combat/TargetManagerTests.cpp`: prioridade manual, ciclo circular, morte, fora de alcance, filtro PvE/PvP); integração (sincronizar com `CharactersClient`); manual no MuMu.
- **Critérios de aceite:** Trocar/travar/destravar alvo funciona deterministicamente e nunca retira a seleção manual do jogador. Rejeitar se manter lock em alvo morto ou escondido.
- **Dependências:** `TASK-169`.

### `TASK-171` — `SkillController` unificado sobre `CSkillManager`
- **Identificação:** Domínio `Combat` · Etapa C · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** Validações de cooldown, mana, AG, alcance, `Stun`/`Sleep`/`SafeZone` e condição de uso estão espalhadas entre `Attack()` (`ZzzInterface.cpp:6859`) e `CSkillManager` (`SkillManager.cpp`).
- **Proposta:** Criar `SkillController.{h,cpp}` como fachada pura (sem duplicar execução de pacote/animação): recebe `SkillStateSnapshot` + `HeroStateSnapshot` + `TargetSnapshot` e retorna `SkillCastDecision` (`Ready`, `OnCooldown`, `NoMana`, `NoStamina`, `OutOfRange`, `Incapacitated`, `SafeZoneBlocked`, `InvalidTarget`, `MissingAmmo`), delegando o disparo real para os caminhos nativos existentes.
- **Riscos:** Windows: nenhum se mantido como módulo consultivo/opt-in. Android: divergir de `CSkillManager` se copiar fórmulas (sempre ler de `SkillAttribute` / `CSkillManager`). Servidor/Protocolo: nenhum. Desempenho: O(1). Regressão: baixo.
- **Testes:** Unitários (cada motivo de bloqueio, Dark Horse `+2` alcance, mana/AG insuficientes); integração (confrontar decisões com `Attack()`).
- **Critérios de aceite:** Zero execução disparada quando `SkillController` retornar bloqueio e 100% alinhamento com `CheckSkillUseCondition`/`DemendConditionCheckSkill`. Rejeitar se duplicar envio de pacotes.
- **Dependências:** `TASK-170`.

### `TASK-172` — `SkillQueue` limitada e anti-spam
- **Identificação:** Domínio `Combat` · Etapa C · Prioridade `P1` · Complexidade `S`
- **Diagnóstico:** Em combate rápido, tocar numa segunda skill poucos milissegundos antes de a primeira terminar é ignorado, exigindo toques repetidos.
- **Proposta:** Criar `SkillQueue.{h,cpp}` com fila circular fixa (`maxSize = 2` ou `3`), TTL curto (ex.: `600 ms`–`800 ms`), validação pelo `SkillController` no momento do dequeue, e limpeza obrigatória em morte do alvo, morte do herói, troca de mapa ou cancelamento manual.
- **Riscos:** Windows: nenhum. Android: spam de pacotes se não aguardar término/cooldown da skill anterior. Servidor: `SkillHitValidator` (`AnimationCounter` fora de ordem). Desempenho: zero alocação (buffer fixo). Regressão: baixo.
- **Testes:** Unitários (limite, TTL expirado, dequeue só quando `Ready`, limpeza em morte/mapa/cancelamento); integração (verificar 0 warnings `Animation count out of sync` no OpenMU).
- **Critérios de aceite:** Fila nunca ultrapassa capacidade nem dispara comandos expirados/inválidos; limpa em morte/warp. Rejeitar se gerar spam de pacotes.
- **Dependências:** `TASK-171`.

### `TASK-173` — `ComboAssistant` orientado a estado (sem macro cego)
- **Identificação:** Domínio `Combat` · Etapa C · Prioridade `P2` · Complexidade `M`
- **Diagnóstico:** OpenMU já possui `ComboStateMachine.cs` autoritativo (para DK), mas sequências por delay fixo falham sob variação de velocidade/latência e não devem operar como bot de PvP.
- **Proposta:** Criar `ComboAssistant.{h,cpp}` que armazena sequência curta configurada pelo jogador (ex.: 2–3 skills), avança o passo apenas quando o estado da skill anterior foi confirmado/liberado e o jogador mantém ação ativa (PvE/PvP assistido, nunca loop infinito autônomo).
- **Riscos:** Windows: nenhum. Android: depender de delay fixo causa perda de combo em ping variável. Servidor: nenhum bypass (`ComboStateMachine.cs` permanece autoridade). Desempenho: O(1). Regressão: baixo.
- **Testes:** Unitários (avanço por estado, reset por timeout/troca de alvo/morte, validação PvE vs PvP); integração ao vivo com DK no OpenMU (validar `ShowComboAnimationAsync`).
- **Critérios de aceite:** Sequência avança exclusivamente por estado válido e reseta em interrupção/alvo morto; DK executa combo real validado pelo servidor. Rejeitar se usar loop infinito sem input.
- **Dependências:** `TASK-172`.

### `TASK-174` — `CombatProfileStore` (Perfis configuráveis)
- **Identificação:** Domínio `Combat` · Etapa C · Prioridade `P2` · Complexidade `S`
- **Diagnóstico:** Diferentes contextos (PvP, PvE, Arena, Guild War, Castle Siege, Boss Hunt) exigem organização própria de slots rápidos, skills favoritas e preferências de alvo.
- **Proposta:** Criar `CombatProfileStore.{h,cpp}` com serialização texto simples (formato INI/chave-valor determinístico, sem dependências externas) armazenando perfis por personagem/classe e modo.
- **Riscos:** Windows: nenhum. Android: corrupção de arquivo em crash (usar gravação atômica `.tmp` + rename). Servidor/Protocolo: nenhum (local). Desempenho: leitura/escrita apenas no load/save. Regressão: baixo.
- **Testes:** Unitários (round-trip save/load, arquivo ausente/corrompido, fallback padrão, troca entre 6 perfis); manual (reiniciar app e confirmar perfil persistido).
- **Critérios de aceite:** Save/load determinístico e resistente a arquivo malformado. Rejeitar se sobrescrever `client_runtime.ini` perdendo chaves de servidor.
- **Dependências:** `TASK-170`, `TASK-171`.

### `TASK-175` — Indicadores visuais de combate no HUD (dados reais)
- **Identificação:** Domínio `Combat` / `MobileControls` · Etapa C · Prioridade `P1` · Complexidade `S`
- **Diagnóstico:** O jogador precisa ver rapidamente alvo atual, distância estimada, cooldown restante das skills rápidas, buffs/debuffs ativos e estado de execução da skill sem poluir a tela.
- **Proposta:** Adicionar painel compacto ao `MobileHudOverlay` alimentado por `TargetManager`, `SkillController`, `CharacterAttribute->SkillDelay[]` e `g_isCharacterBuff`. Não exibir duração em segundos de buffs comuns de skill (`0x07` não envia esse valor) nem ping falso.
- **Riscos:** Windows: nenhum. Android: poluição visual em telas pequenas. Servidor/Protocolo: nenhum. Desempenho: atualizar strings/números apenas quando valor inteiro mudar. Regressão: baixo.
- **Testes:** Unitários (formatação/throttle de atualização); manual no MuMu (conferir HP/nome/distância do alvo, cooldown real e ícones de buff/debuff).
- **Critérios de aceite:** 100% dos indicadores refletem estado real do cliente/servidor, sem números simulados. Rejeitar se inventar timer de buff ou ping.
- **Dependências:** `TASK-166`, `TASK-170`, `TASK-171`.

---

## Etapa D — Smart Hunt Automation (PvE) (`Platform/Automation/`)

### `TASK-176` — FSM `SmartHuntController` (área, raio, âncora e interrupções)
- **Identificação:** Domínio `Automation` · Etapa D · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** O cliente não possui automação PvE limpa (`NEW_MUHELPER_ON` está comentado/incompleto e `HelperSystem` é apenas pets).
- **Proposta:** Criar `client-crossplatform/source/Platform/Automation/SmartHuntTypes.h` e `SmartHuntController.{h,cpp}` implementando a máquina de estados (`Idle`, `SearchingTarget`, `MovingToTarget`, `Attacking`, `Looting`, `RecoveringSurvival`, `ReturningToAnchor`, `ReturningToTown`, `PausedInterrupted`), âncora `(anchorX, anchorY)`, raio máximo, tick espaçado (`150–250 ms`) e pausa imediata em input manual, morte, troca de mapa ou SafeZone.
- **Riscos:** Windows: nenhum (módulo puro, opt-in). Android: loops infinitos tentando alcançar tile inalcançável (mitigar com timeout/blacklist curta de alvo inacessível). Servidor/Protocolo: nenhum. Desempenho: tick ≥150 ms, zero polling agressivo por frame. Regressão: baixo.
- **Testes:** Unitários (`test/automation/SmartHuntFsmTests.cpp`: todas as transições, input manual, morte, warp, retorno à âncora, alvo inacessível).
- **Critérios de aceite:** Todas as transições válidas testadas e 100% determinísticas; nunca opera em PvP nem fora do raio configurado. Rejeitar se continuar ativo após troca de mapa ou morte sem política.
- **Dependências:** `TASK-171`.

### `TASK-177` — Seleção PvE e `AutoAttack` integrado ao `TargetManager` + `PathFinding2`
- **Identificação:** Domínio `Automation` · Etapa D · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** Durante caça PvE, o personagem precisa selecionar monstros dentro do raio da âncora, aproximar-se respeitando obstáculos via `PathFinding2` e atacar com skills permitidas respeitando `SkillController`.
- **Proposta:** Conectar `SmartHuntController` ao `TargetManager` (filtro estrito `KIND_MONSTER`) e `SkillController`, reusando `PathFinding2` + `SendMove` e os caminhos de ataque nativos.
- **Riscos:** Windows: nenhum. Android: atacar monstros atrás de parede ou gerar excesso de `SendMove`. Servidor: `WalkSpeedValidator` / `AttackActionValidator` (verificar 0 logs `Probably Hacker`). Desempenho: respeitar tick 150–250 ms. Regressão: baixo.
- **Testes:** Unitários (escolha de alvo dentro/fora do raio, fallback para skill básica se mana acabar); integração ao vivo no OpenMU (10 min de hunt em Lorencia/Dungeon/Lost Tower verificando log limpo).
- **Critérios de aceite:** Caça contínua respeitando colisão, raio e alcance, com 0 violações no servidor. Rejeitar se tentar atacar `KIND_PLAYER` ou ignorar obstáculos.
- **Dependências:** `TASK-170`, `TASK-171`, `TASK-176`.

### `TASK-178` — `AutoPotionController` (HP/MP e cooldown do servidor)
- **Identificação:** Domínio `Automation` · Etapa D · Prioridade `P0` · Complexidade `S`
- **Diagnóstico:** OpenMU impõe `player.PotionCooldownUntil` (`RecoverConsumeHandlerPlugIn.cs`); enviar `SendRequestUse` todo frame desperdiça banda e gera rejeições.
- **Proposta:** Criar `AutoPotionController.{h,cpp}` verificando `% HP` e `% MP`, prioridade de sobrevivência (`HP > MP`), estoque real (`CNewUIItemHotKey`/`CNewUIMyInventory`), proteção contra Secret Potions (`ITEM_POTION+78..82`) e intervalo mínimo configurável compatível com o servidor. Parar tentativas quando estoque = 0 e emitir evento de motivo.
- **Riscos:** Windows: nenhum. Android: spam de `0x26` se cooldown não for respeitado. Servidor: `IRequestedItemConsumptionFailedPlugIn`. Desempenho: O(1) usando snapshot de estoque. Regressão: baixo.
- **Testes:** Unitários (thresholds, prioridade HP sobre MP, zero estoque, respeito ao intervalo mínimo, cooldown de Secret Potion); integração ao vivo no MuMu.
- **Critérios de aceite:** Consome poção apenas abaixo do limite e dentro do intervalo seguro; interrompe sem spam ao acabar estoque. Rejeitar se consumir com HP 100%.
- **Dependências:** `TASK-176`.

### `TASK-179` — `AutoBuffController` (via `g_isCharacterBuff`)
- **Identificação:** Domínio `Automation` · Etapa D · Prioridade `P1` · Complexidade `S`
- **Diagnóstico:** Como o pacote `0x07` do OpenMU não envia duração restante de buffs de skill, o cliente só pode reagir com precisão à presença/ausência do buff (`g_isCharacterBuff`).
- **Proposta:** Criar `AutoBuffController.{h,cpp}` com lista de buffs permitidos por classe, verificação `g_isCharacterBuff(&Hero->Object, eBuff_*)`, checagem de mana/cooldown via `SkillController` e pequeno retry-backoff caso o servidor não aplique o buff imediatamente (evitando loop).
- **Riscos:** Windows: nenhum. Android: loop de cast infinito se skill de buff falhar por falta de party/alvo. Servidor: consumo repetido de mana se não houver backoff. Desempenho: baixo. Regressão: baixo.
- **Testes:** Unitários (buff ausente dispara 1x, buff ativo não dispara, backoff após falha, sem mana não dispara); integração ao vivo (Elf/DW/DK/DL/RF).
- **Critérios de aceite:** Renova apenas buffs ausentes com mana/cooldown disponíveis e sem spam em caso de recusa. Rejeitar se exibir timer de duração inventado.
- **Dependências:** `TASK-171`, `TASK-176`.

### `TASK-180` — `AutoLootFilter` (sobre `AutoGetItem` + espaço livre)
- **Identificação:** Domínio `Automation` · Etapa D · Prioridade `P1` · Complexidade `M`
- **Diagnóstico:** `CNewUIHotKey::AutoGetItem()` (`NewUIHotKey.cpp:467`) coleta qualquer item em `< 300` unidades sem filtro nem checagem prévia de espaço no inventário; `PickupItemAction.cs` no servidor exige `MaximumPickupDistance = 3`.
- **Proposta:** Criar `AutoLootFilter.{h,cpp}` filtrando por Zen, categorias (`Jewels`, `Excellent`, `Ancient`, `Equipment`, `Potions`, `Event`), whitelist, blacklist e verificação prévia de `FindEmptySlot(ITEM*)` (Zen ignora espaço). Aproximar até ≤2.5 tiles via `PathFinding2` quando dentro do raio de caça e disparar `SendRequestGetItem` respeitando blacklist curta para drops de outros donos (evitando loop).
- **Riscos:** Windows: nenhum. Android: loop infinito tentando pegar drop de outro jogador (mitigar com cooldown por `dropId` após recusa `ReceiveGetItem`). Servidor: `PickupItemAction` recusa e loga tentativas repetidas. Desempenho: varredura limitada ao tick do Smart Hunt. Regressão: baixo.
- **Testes:** Unitários (filtros Zen/categoria/whitelist/blacklist, inventário cheio bloqueia item mas permite Zen, cooldown pós-recusa); integração ao vivo com drops reais.
- **Critérios de aceite:** Coleta apenas itens permitidos e alcançáveis, para ao encher inventário e não fica preso em drop alheio. Rejeitar se gerar flood de `0x22` no servidor.
- **Dependências:** `TASK-176`.

### `TASK-181` — `AutoReturnPolicy` (Town Portal Scroll / Warp nativo)
- **Identificação:** Domínio `Automation` · Etapa D · Prioridade `P2` · Complexidade `S`
- **Diagnóstico:** OpenMU suporta retorno legítimo à safezone via `TownPortalScroll` (`14:10`, `TownPortalScrollConsumeHandlerPlugIn.cs`) e lista de warp (`0x8E 0x02`, `WarpAction.cs`).
- **Proposta:** Criar `AutoReturnPolicy.{h,cpp}` avaliando condições (inventário cheio, zero poções, morte opcional) e executando retorno seguro: priorizar `TownPortalScroll` (se presente no inventário) ou `WarpAction` válido para cidade configurada. Bloquear em eventos especiais até investigação específica.
- **Riscos:** Windows: nenhum. Android: warp falhar por falta de Zen/nível (pausar Smart Hunt com motivo claro). Servidor/Protocolo: nenhum (usa itens/warps nativos). Desempenho: baixo. Regressão: baixo.
- **Testes:** Unitários (prioridade Scroll → Warp → Pause, falta de Zen, mapa restrito); integração ao vivo em Lorencia/Devias/Noria.
- **Critérios de aceite:** Retorna à safezone de forma legítima e pausa a caça exibindo o motivo real. Rejeitar se usar teleporte não autorizado.
- **Dependências:** `TASK-178`, `TASK-180`.

### `TASK-182` — Interface de configuração e monitoramento real do Smart Hunt
- **Identificação:** Domínio `Automation` / UI · Etapa D · Prioridade `P1` · Complexidade `M`
- **Diagnóstico:** O jogador precisa configurar caça, combate, sobrevivência, coleta e acompanhar estatísticas reais em uma janela organizada e compacta (adaptada a touch).
- **Proposta:** Criar painel mobile/compacto para as 5 seções (Geral, Combate, Sobrevivência, Coleta, Monitoramento) lendo exclusivamente dados reais de `SmartHuntController` e `CombatTelemetry` (estado, abates, itens, Zen, poções, tempo ativo, motivo de interrupção).
- **Riscos:** Windows: nenhum. Android: painel grande demais obstruindo combate (permitir recolher/minimizar em botão compacto). Servidor/Protocolo: nenhum. Desempenho: atualizar texto apenas quando valor mudar ou 1×/s. Regressão: baixo.
- **Testes:** Manual no MuMu (alterar raio/HP/loot, iniciar/parar, verificar estatísticas batendo com abates/drops reais e motivo de pausa).
- **Critérios de aceite:** Todos os controles alteram o comportamento em tempo real e todas as métricas refletem eventos reais. Rejeitar se exibir qualquer número simulado.
- **Dependências:** `TASK-176`, `TASK-177`, `TASK-178`, `TASK-179`, `TASK-180`, `TASK-181`, `TASK-186` (ou stub nulo substituível apenas se `TASK-186` vier depois — preferencialmente ligar contadores básicos aqui e expandir em `TASK-186`).

---

## Etapa E — Inteligência por Classe

### `TASK-183` — `ClassCombatCatalog` (7 classes clássicas)
- **Identificação:** Domínio `Combat` · Etapa E · Prioridade `P1` · Complexidade `M`
- **Diagnóstico:** Cada classe possui skills, alcances, buffs e recursos diferentes (ex.: Elf usa munição/cura/buffs; DL usa Carisma/pets; RF usa skills de garra/combo próprio).
- **Proposta:** Criar `ClassCombatCatalog.{h,cpp}` populado estritamente com dados reais de [SKILLS_16_CLASSES_MAP.md](file:///home/bob/MuGlok/docs/SKILLS_16_CLASSES_MAP.md) para DW, DK, Fairy Elf, MG, DL, Summoner e Rage Fighter (ataque principal, AoE, buffs, cura, mobilidade, compatibilidade Auto Hunt e presets PvE/PvP).
- **Riscos:** Windows: nenhum. Android: incompatibilidade se recomendar skill não aprendida (sempre filtrar por `gSkillManager.FindHeroSkill`). Servidor/Protocolo: nenhum. Desempenho: tabela estática const (zero heap). Regressão: baixo.
- **Testes:** Unitários (`test/combat/ClassCombatCatalogTests.cpp`: todas as 7 classes possuem metadados válidos e sem IDs inexistentes).
- **Critérios de aceite:** Recomendações filtradas pelas skills realmente presentes no personagem. Rejeitar se inventar IDs de skill.
- **Dependências:** `TASK-171`, `TASK-174`.

### `TASK-184` — Paridade opcional de 16 classes no Android + catálogo `#8`–`#16`
- **Identificação:** Domínio `Combat` / Build Android · Etapa E · Prioridade `P2` · Complexidade `L`
- **Diagnóstico:** `Defined_Global.h` só ativa `MUGLOK_EXTENDED_CLASSES_16` / `MUGLOK_ADD_GROWLANCER` em `_WIN32`; Android atual compila com 7 classes (`PBG_ADD_NEWCHAR_MONK=1`).
- **Proposta:** Estender `ClassCombatCatalog` para `#8`–`#16` (GL, RW, SL, GC, WW, LM, IK, AL, CR) **e** (somente após aprovação) avaliar/ativar as flags e assets correspondentes no `CMakeLists.txt`/Android.
- **Riscos:** Windows: baixo. Android: **alto** se ativar classes sem verificar `Data/`/BMD v15/memória no emulador (manter isolado em branch/etapa própria). Servidor: já suporta 16 classes. Desempenho: avaliar RAM extra de texturas/modelos no Android. Regressão: médio/alto.
- **Testes:** Unitários de catálogo (`16/16` classes); build Android + boot + criação/combate de cada classe `#8`–`#16` no MuMu.
- **Critérios de aceite:** Catálogo cobre 16 classes sem erro; ativação Android aprovada apenas após smoke test real sem crash. Rejeitar se comprometer boot do APK.
- **Dependências:** `TASK-183`. (Pode ser adiada sem bloquear Etapas A–D ou F.)

### `TASK-185` — Validação prática por classe (PvE e PvP assistido)
- **Identificação:** Domínio `Quality` · Etapa E · Prioridade `P1` · Complexidade `M`
- **Diagnóstico:** Necessário comprovar em jogo que cada classe ativa conjura, buffa, gerencia mana/munição e utiliza Smart Hunt corretamente.
- **Proposta:** Executar matriz de testes ao vivo para todas as classes ativas no Android (7 clássicas; +9 se `TASK-184` for ativada), ajustando presets no `ClassCombatCatalog`.
- **Riscos:** Nenhum estrutural.
- **Testes:** Manual + log OpenMU (0 warnings de skill/munição/safezone).
- **Critérios de aceite:** 100% das classes ativas executam combate, buff e auto-hunt sem loop de animação nem travamento. Rejeitar se alguma classe falhar em checagem de munição/carisma.
- **Dependências:** `TASK-177`, `TASK-179`, `TASK-183`.

---

## Etapa F — Telemetria, Polimento, Otimização e Release

### `TASK-186` — `CombatTelemetry` + `CombatHistoryRing` (eventos reais)
- **Identificação:** Domínio `Telemetry` · Etapa F · Prioridade `P1` · Complexidade `M`
- **Diagnóstico:** Ainda não há consolidação estruturada de dano, abates, loot, poções, recusas de skill e motivos de parada; `ReceivePing` (`WSclient.cpp:6884`) não mede RTT.
- **Proposta:** Criar `client-crossplatform/source/Platform/Telemetry/TelemetryTypes.h`, `CombatTelemetry.{h,cpp}` e `CombatHistoryRing.{h,cpp}` (ring-buffer fixo de 256 eventos, zero heap churn), alimentados por ganchos leves em `WSclient.cpp` (`ReceiveDamage`, `ReceiveAttackDamage`, `ReceiveDie`, `ReceiveDieExp*`, `ReceiveGetItem`, `ReceiveMagic*`) e por `SkillController`/`SmartHuntController`. Exportação opcional para arquivo texto local.
- **Riscos:** Windows: nenhum (hooks finos e inertes se desabilitado). Android: baixo custo CPU/memória. Servidor/Protocolo: nenhum. Desempenho: O(1) por evento. Regressão: baixo.
- **Testes:** Unitários (`test/telemetry/CombatTelemetryTests.cpp`: wrap do ring-buffer, soma de dano/XP/kills/Zen, reset de sessão); integração ao vivo confrontando valores com tela do jogo.
- **Critérios de aceite:** 100% das métricas derivadas de pacotes/eventos reais, sem vazamento nem alocações em loop. Rejeitar se usar dados fictícios ou banco externo.
- **Dependências:** `TASK-171`, `TASK-176`.

### `TASK-187` — Persistência de preferências mobile e detecção de mouse/teclado físico
- **Identificação:** Domínio `MobileControls` / `Combat` · Etapa F · Prioridade `P2` · Complexidade `S`
- **Diagnóstico:** Usuários em emuladores ou tablets com mouse/teclado físico podem preferir ocultar o overlay touch e manter suas preferências de opacidade/escala/layout salvas.
- **Proposta:** Persistir `MobileHudEnabled`, `MobileHudScale`, `MobileHudOpacity`, `JoystickMode` (fixo/flutuante) e perfil ativo em `client_runtime.ini` (preservando chaves de servidor), com opção de auto-hide ao detectar entrada `AINPUT_SOURCE_MOUSE` / `KEYBOARD` físico.
- **Riscos:** Windows: nenhum. Android: falso positivo de emulador reportando mouse virtual (expor override manual). Servidor/Protocolo: nenhum. Desempenho: nulo. Regressão: baixo.
- **Testes:** Unitários (parser/writer preservando chaves existentes); manual no MuMu e em tablet/celular (quando disponível).
- **Critérios de aceite:** Preferências persistem entre reinícios e override manual sempre funciona. Rejeitar se apagar `ProtocolProfile`/`ConnectServerHost`.
- **Dependências:** `TASK-165`, `TASK-174`.

### `TASK-188` — Auditoria de performance, memória e gate de regressão PC × Android
- **Identificação:** Domínio `Quality` · Etapa F · Prioridade `P0` · Complexidade `M`
- **Diagnóstico:** Validar ausência de regressão de FPS, memória, CPU e comportamento desktop após todas as entregas.
- **Proposta:** Medir tempo de CPU/frame do `MobileHudOverlay` + `SmartHuntController` (meta `< 0.5 ms/frame`), verificar ausência de leaks em sessões de 30 min, checar `/tmp/openmu-live.log` (zero `Probably Hacker` / `Animation count out of sync` / `WalkSpeedValidator`), executar todas as suítes C++17 no WSL e recompilar `Main.exe` (`MSBuild Global Release|Win32`) + smoke test PC.
- **Riscos:** Baixo.
- **Testes:** Performance, integração prolongada, regressão total Windows e Android.
- **Critérios de aceite:** Orçamento de frame cumprido, `Main.exe` 0 erros e comportamento desktop idêntico. Rejeitar se houver degradação visível de FPS ou leak crescente.
- **Dependências:** `TASK-169`, `TASK-175`, `TASK-182`, `TASK-185`, `TASK-186`, `TASK-187`.

### `TASK-189` — Build final APK completo (`-WithClientData`), validação e Release
- **Identificação:** Domínio `Release` · Etapa F · Prioridade `P1` · Complexidade `S`
- **Diagnóstico:** Entregar o APK completo atualizado para instalação limpa e publicação conforme política de release do projeto.
- **Proposta:** Executar `tools/build-android-apk-safe.ps1 -WithClientData`, validar `apksigner verify` + SHA-256 + presença de `libmu_android_bootstrap.so`, testar instalação limpa no MuMu/dispositivo e atualizar `PROJECT_MEMORY/` para publicação `v0.1.0-alpha.N`.
- **Riscos:** Alto uso de RAM no Windows durante empacotamento (seguir limites de `mu-wsl-windows-build`).
- **Testes:** Integridade do APK, smoke boot/login/combate/smart-hunt após instalação limpa.
- **Critérios de aceite:** APK assinado, testado ao vivo e registrado em `PROJECT_MEMORY/`. Rejeitar se build falhar ou não passar em `apksigner verify`.
- **Dependências:** `TASK-188`.

---

## Tasks Opcionais / Investigação / Servidor (Fora do Caminho Crítico)

### `TASK-190` — Duração real restante de buffs de skill no protocolo `0x07`
- **Identificação:** Domínio `Server/Protocol` · Opcional · Prioridade `P2` · Complexidade `M`
- **Diagnóstico:** O pacote `0x07` do OpenMU informa apenas ativação/desativação de buffs de skill comuns; `BuffTimeControl` depende de `::SetTimer` Win32.
- **Proposta:** Avaliar extensão compatível/opcional de pacote (ou pacote complementar) para enviar duração restante real em segundos, substituindo aproximação binária no HUD e `AutoBuff`.
- **Riscos:** Impacto em servidor e cliente PC/Android (mudança de protocolo exige gate formal em `docs/PROTOCOL_GATE_OPENMU.md`).
- **Testes:** Testes unitários de serialização OpenMU + C++ + E2E.
- **Critérios de aceite:** HUD exibe contagem regressiva real fiel ao servidor sem quebrar clientes legados.
- **Dependências:** Decisão explícita de alterar protocolo.

### `TASK-191` — Integração opcional com `MuHelper` oficial do OpenMU (`0xBF 0x51`/`0xAE`)
- **Identificação:** Domínio `Server/Automation` · Opcional · Prioridade `P2` · Complexidade `L`
- **Diagnóstico:** OpenMU já implementa `GameLogic/MuHelper/MuHelper.cs` (start/stop, cobrança periódica de Zen, persistência de configuração).
- **Proposta:** Conectar `SmartHuntController` ao protocolo oficial `0xBF 0x51` (início/parada + cobrança) e `0xAE` (salvar/carregar settings no servidor) caso seja desejada persistência em nuvem/economia por Zen.
- **Riscos:** Impacto em servidor/cliente/economia de Zen; exige cuidado com regras de nível mínimo e desconexão.
- **Testes:** E2E contra OpenMU validando cobrança, persistência pós-relog e stop ao acabar Zen.
- **Critérios de aceite:** Sincronização real com `MuHelperFeaturePlugIn` sem duplicar cobrança nem quebrar o modo local.
- **Dependências:** `TASK-182` e decisão de economia do servidor.

### `TASK-192` — Auditoria de rate-limit e proteção anti-spam no servidor
- **Identificação:** Domínio `Server/Security` · Opcional · Prioridade `P2` · Complexidade `S`
- **Diagnóstico:** Garantir que clientes com Smart Hunt (ou terceiros maliciosos) não sobrecarreguem `PickupItemAction`, `ItemConsumeAction` ou `AreaSkillAttackAction`.
- **Proposta:** Auditar logs/métricas de recusa no OpenMU sob carga de múltiplos clientes usando Smart Hunt e ajustar rate-limits server-side se alguma lacuna for encontrada.
- **Riscos:** Excesso de rigor pode atrapalhar jogadores legítimos com lag.
- **Testes:** Teste de carga/E2E local no OpenMU verificando limites e logs.
- **Critérios de aceite:** Nenhum flood capaz de degradar o loop do GameServer; jogadores legítimos sem bloqueio indevido.
- **Dependências:** `TASK-177`, `TASK-178`, `TASK-180`.

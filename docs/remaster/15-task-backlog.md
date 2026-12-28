# 15 — Backlog Enxuto: MU Season 6 Enhanced (`ENH-001` – `ENH-022`)

> **Escopo:** Tarefas pequenas, independentes e de baixo risco para a **Enhanced v1 (M0–M5)**.  
> **Campos obrigatórios em cada tarefa:** Arquivos envolvidos · Objetivo · Implementação prevista · Dependências · Testes · Critérios de aceitação · Riscos.  
> **Status:** Todas as tarefas aguardam aprovação explícita do usuário antes de iniciar implementação.

---

## EPIC 00 — M0: Baseline de Desempenho

### `ENH-001` — Registrar baseline original (PC de entrada, PC intermediário e Android)
- **Arquivos envolvidos:** `docs/remaster/11-performance-strategy.md` (preenchimento da tabela real).
- **Objetivo:** Documentar o desempenho original (`Remaster=OFF`) antes de qualquer modificação.
- **Implementação prevista:** Executar cenários A (Lorencia praça), B (Lorencia combate) e C (Inventário/janelas abertas) coletando FPS médio, 1% low, frame time (avg/p95), CPU (%), GPU (%), RAM (MB) e VRAM (MB) + screenshots baseline.
- **Dependências:** Nenhuma.
- **Testes:** Conferir consistência em 3 medições de 30s por cenário.
- **Critérios de aceitação:** Tabela em `11-performance-strategy.md` preenchida com valores reais e screenshots salvas fora do Git (`I:\MuGlok-Dev\logs\enhanced-ab\`).
- **Riscos:** Nenhum (somente medição).

### `ENH-002` — Contador leve de FPS / Frame Time (debug opcional)
- **Arquivos envolvidos:** `client-crossplatform/source/ZzzAI.cpp` (leitura de `FPS_AVG`), `client-crossplatform/source/ZzzScene.cpp` (overlay opcional desligado por padrão).
- **Objetivo:** Permitir comparar FPS médio e p95 frame time em tempo real entre `OFF` e `ON`.
- **Implementação prevista:** Buffer circular de 120 frames em memória (zero alocação), exibido apenas quando flag debug estiver ativa.
- **Dependências:** `ENH-001`.
- **Testes:** Teste unitário simples do cálculo de avg/p95 + validação visual rápida PC/Android.
- **Critérios de aceitação:** Custo zero quando oculto; números coerentes com `CalcFPS()` e `dumpsys`/Task Manager.
- **Riscos:** Sobreposição visual no canto superior (posicionar em área livre).

---

## EPIC 01 — M2: Configurações e Feature Flags

### `ENH-003` — Estrutura `EnhancedConfig` + persistência local (PC + Android)
- **Arquivos envolvidos:** Novos: `source/Platform/Enhanced/EnhancedConfig.{h,cpp}`, `test/enhanced/EnhancedConfigTests.cpp`. Existentes: `Platform/GameClientRuntimeConfig.{h,cpp}`, `Platform/MobileControls/MobilePreferencesStore.{h,cpp}`, `Main.vcxproj`, `CMakeLists.txt`.
- **Objetivo:** Criar e persistir as 6 chaves locais (`RemasterEnabled`, `HudStyle`, `FogMode`, `SmokeEnabled`, `ParticlesQuality`, `EquipmentGlowEnabled`).
- **Implementação prevista:** Seção `[Enhanced]` aditiva em `client_runtime.ini` (Win32) e chaves `MobileEnhanced*` em `mobile_hud_prefs.ini`/`SharedPreferences` (Android), preservando todas as chaves de rede/resolução.
- **Dependências:** `ENH-001`.
- **Testes:** `EnhancedConfigTests` (`g++ -std=c++17 -Wall -Wextra -Werror`): round-trip, defaults seguros, clamping e preservação de `[Runtime]`.
- **Critérios de aceitação:** Testes `100% PASS`; MSBuild + NDK `exit 0`; valores sobrevivem ao reiniciar o cliente.
- **Riscos:** Quebrar parser do launcher PC se alterar seção `[Runtime]` (manter seção separada `[Enhanced]`).

### `ENH-004` — Guardas de inicialização zero-overhead quando desativado
- **Arquivos envolvidos:** `source/Platform/Enhanced/EnhancedConfig.h`, pontos de chamada em `ZzzScene.cpp` / `ZzzInterface.cpp`.
- **Objetivo:** Garantir que módulos desativados não inicializem buffers nem executem trabalho por frame.
- **Implementação prevista:** Helpers inline `IsEnhancedActive()`, `IsModernHudActive()`, `IsFogActive()`, `IsSmokeActive()`, `IsParticlesActive()`, `IsEquipmentGlowActive()`.
- **Dependências:** `ENH-003`.
- **Testes:** Teste unitário validando que `RemasterEnabled=false` força todos os sub-helpers para `false`.
- **Critérios de aceitação:** Com `RemasterEnabled=0`, comportamento e FPS idênticos ao baseline M0.
- **Riscos:** Esquecer uma guarda em algum sub-efeito (revisar em code review).

### `ENH-005` — UI de configurações Enhanced no `Options` do Windows
- **Arquivos envolvidos:** `client-crossplatform/source/NewUIOptionWindow.{h,cpp}`.
- **Objetivo:** Permitir ao jogador alternar em tempo real: Remaster ON/OFF, Neblina (`OFF/Simple/Enhanced`), Fumaça ON/OFF, Partículas (`OFF/Low/Medium/High`), Brilho aprimorado ON/OFF e HUD (`Classic/Modern`).
- **Implementação prevista:** Nova aba ou bloco discreto dentro de `Options` preservando as opções clássicas (Auto Attack, Som Whisper, Ajuda, Volume, RenderLevel) e salvando via `EnhancedConfig`.
- **Dependências:** `ENH-003`, `ENH-004`.
- **Testes:** Alternar cada controle ao vivo, fechar/reabrir o jogo e confirmar persistência.
- **Critérios de aceitação:** Todas as 6 opções clicáveis, responsivas e persistentes sem quebrar layout original de `Options`.
- **Riscos:** Janela `Options` ficar pequena demais (usar tabulação limpa `Clássico | Visual`).

### `ENH-006` — UI de configurações Enhanced no `Options` do Android
- **Arquivos envolvidos:** `client-crossplatform/source/NewUIOptionWindow.cpp` (bloco `#if defined(__ANDROID__)`), `Platform/MobileControls/MobileControlsBridge.cpp`.
- **Objetivo:** Paridade de todas as 6 opções Enhanced no celular usando o painel *Obsidian & Antique Gold* já existente (`TASK-220`) e a fonte global (`TASK-224`).
- **Implementação prevista:** Adicionar aba `VISUAL` ou página 2 dentro do modal `OPCOES DO JOGO` com botões táteis grandes e persistência dupla (`mobile_hud_prefs.ini` + `SharedPreferences`).
- **Dependências:** `ENH-003`, `ENH-004`.
- **Testes:** Teste ao vivo em emulador/dispositivo (toque, persistência após fechar/reabrir app).
- **Critérios de aceitação:** Zero sobreposição, texto escalado por `GetScaledMobileFont`, todas as opções persistem.
- **Riscos:** Altura do modal exceder `480v` com `ZOOM UI=1.35` (usar 2 abas `GERAL | VISUAL`).

---

## EPIC 02 — M1: HUD e Interface (*Obsidian & Antique Gold*)

### `ENH-007` — Módulo `EnhancedUiStyle` (tokens *Obsidian & Antique Gold* + helpers leves)
- **Arquivos envolvidos:** Novos: `source/Platform/Enhanced/EnhancedUiStyle.{h,cpp}`, `test/enhanced/EnhancedUiStyleTests.cpp`. Existentes: `Main.vcxproj`, `CMakeLists.txt`.
- **Objetivo:** Centralizar paleta, cores de raridade e helpers simples (`DrawCard`, `DrawButton`, `DrawBar`, `DrawDivider`) reutilizando `RenderBackend` e `RenderColorRadius` (`Alpha=0.0f` após `SetCurrentColor`).
- **Implementação prevista:** Extrair constantes de `04-visual-design-system.md` sem dependências externas nem shaders novos.
- **Dependências:** `ENH-004`.
- **Testes:** `EnhancedUiStyleTests` (mapeamento de cores/raridades, clamping de progresso `0..1`).
- **Critérios de aceitação:** Compila em MSVC + NDK; zero artefato branco de `RenderColorRadius`.
- **Riscos:** Pequenas diferenças visuais de arredondamento entre GL 1.1 e GLES 2.0 (aceitável desde que legível).

### `ENH-008` — HUD principal: barras de Vida, Mana, AG, SD e Experiência
- **Arquivos envolvidos:** `client-crossplatform/source/NewUIMainFrameWindow.cpp`.
- **Objetivo:** Modernizar visualmente as barras/orbes de HP, MP, AG, SD e XP no modo `HudStyle::Modern`, mantendo o modo `Classic` intacto.
- **Implementação prevista:** Desenho via `EnhancedUiStyle` lendo os mesmos valores de `CharacterAttribute`; pulso sutil em HP `< 25%`; números nítidos.
- **Dependências:** `ENH-007`.
- **Testes:** Verificar atualização em tempo real ao tomar dano, usar poção, gastar mana/AG e ganhar XP.
- **Critérios de aceitação:** Zero regressão de atalhos (`Q/W/E/R`, `1-9`) e ícones originais da barra (`TASK-205` no Android).
- **Riscos:** Hitboxes de clique dos ícones inferiores ficarem desalinhadas (reusar exatamente as coordenadas lógicas).

### `ENH-009` — Inventário modernizado (moldura, slots e feedback visual)
- **Arquivos envolvidos:** `client-crossplatform/source/NewUIMyInventory.cpp`, `client-crossplatform/source/NewUIInventoryCtrl.cpp`.
- **Objetivo:** Dar aparência *Obsidian & Antique Gold* ao painel de inventário, slots de equipamento e bordas sutis de raridade (Normal/Excelente/Ancient/Joia).
- **Implementação prevista:** Aplicar `EnhancedUiStyle::DrawCard`/bordas apenas quando `IsModernHudActive()`; highlight verde/vermelho discreto no drag & drop; **zero mudança** nas regras de item/pacotes.
- **Dependências:** `ENH-007`.
- **Testes:** Equipar, desequipar, mover e usar itens no PC e no Android (validar `TASK-216`).
- **Critérios de aceitação:** Drag & drop 100% preservado; itens `+0..+15` e joias claramente visíveis no fundo escuro.
- **Riscos:** Regressão no drag Android se alterar `UpdateMouseEvent` (alterar apenas `Render`).

### `ENH-010` — Tooltips melhorados (contraste, moldura e legibilidade)
- **Arquivos envolvidos:** `client-crossplatform/source/UIControls.cpp` (`RenderTipTextList`), `NewUIItemExplanationWindow.cpp`.
- **Objetivo:** Melhorar moldura escura com borda fina dourada/raridade, espaçamento e contraste dos tooltips sem quebrar as cores clássicas do MU (`TASK-100`).
- **Implementação prevista:** Substituir fundo plano antigo no modo `Modern` por `EnhancedUiStyle::DrawCard` + divisor entre título e atributos + clamping para nunca sair da tela.
- **Dependências:** `ENH-007`.
- **Testes:** Passar mouse/selecionar itens Normais, Excelentes, Ancient, Joias e Asas em `720p`, `1080p` e `3440×1440`.
- **Critérios de aceitação:** Cores semânticas `TASK-100` preservadas; leitura superior ao original; zero corte de borda.
- **Riscos:** Tooltip cobrir item em telas pequenas (manter offset automático).

### `ENH-011` — Botões e molduras comuns reutilizáveis (`NewUIButton` / `NewUICommon`)
- **Arquivos envolvidos:** `client-crossplatform/source/NewUIButton.cpp`, `client-crossplatform/source/NewUICommon.cpp`.
- **Objetivo:** Elevar instantaneamente a consistência visual de botões e caixas comuns no modo `Modern` com baixo esforço.
- **Implementação prevista:** Hooks pontuais de renderização quando `IsModernHudActive()` mantendo áreas de clique idênticas.
- **Dependências:** `ENH-007`.
- **Testes:** Validar hover/press/disabled em menu ESC, confirmações (`OK/Cancel`) e botões de janela.
- **Critérios de aceitação:** Zero regressão de clique; visual consistente sem quebrar `_purecall` fix (`TASK-013`).
- **Riscos:** Afetar muitas janelas de uma só vez (testar janelas críticas imediatamente).

### `ENH-012` — Janelas principais: Character Info (`C`), Baú e Trade
- **Arquivos envolvidos:** `NewUICharacterInfoWindow.cpp`, `NewUIStorageInventory.cpp`, `NewUITrade.cpp`.
- **Objetivo:** Harmonizar as 3 janelas mais usadas no dia a dia com o novo Inventário e HUD.
- **Implementação prevista:** Fundo/borda *Obsidian & Antique Gold* + divisores limpos mantendo posições de botões (`+` stats `TASK-020`, `PEGAR/EQUIPAR` `TASK-215`, Trade `TASK-036`).
- **Dependências:** `ENH-009`, `ENH-011`.
- **Testes:** Distribuir ponto, depositar/sacar Zen, mover itens do Baú e realizar Trade entre 2 contas.
- **Critérios de aceitação:** 100% funcional PC + Android; zero regressão visual ou de pacote.
- **Riscos:** Botões sobrepostos em alguma classe (testar DK, DL e classes estendidas).

### `ENH-013` — Verificação de alternância `Classic` ↔ `Modern` em tempo real
- **Arquivos envolvidos:** `NewUIMainFrameWindow.cpp`, `NewUIMyInventory.cpp`, `NewUICharacterInfoWindow.cpp`, `NewUIStorageInventory.cpp`, `NewUITrade.cpp`.
- **Objetivo:** Garantir que alternar `HudStyle` no `Options` troque entre o visual clássico e o novo imediatamente sem glitch nem necessidade de relogar.
- **Implementação prevista:** Revisar que nenhum estado persistente fique preso entre modos.
- **Dependências:** `ENH-008`–`ENH-012`.
- **Testes:** Alternar `Classic` → `Modern` → `Classic` com inventário, baú e chat abertos.
- **Critérios de aceitação:** Visual `Classic` 100% fiel ao original; zero artefatos ou leak.
- **Riscos:** Baixo.

---

## EPIC 03 — M3: Atmosfera Leve

### `ENH-014` — Neblina simples via `platform::RenderBackend` (`OFF / Simple / Enhanced`)
- **Arquivos envolvidos:** Novos: `source/Platform/Enhanced/EnhancedAtmosphere.{h,cpp}`, `test/enhanced/EnhancedAtmosphereTests.cpp`. Existentes: `ZzzOpenglUtil.cpp`, `ZzzScene.cpp`, `Main.vcxproj`, `CMakeLists.txt`.
- **Objetivo:** Adicionar neblina atmosférica leve (cor/início/fim suaves) aproveitando `ConfigureLinearFogRange` já existente no `RenderBackend` (funciona em **Win32 GL 1.1** e **Android GLES 2.0**).
- **Implementação prevista:** Tabela leve de perfil por mapa (iniciando em **Lorencia**: tom matinal suave); `Simple` suaviza apenas o horizonte (`far*0.65`–`far`); `Enhanced` aproxima levemente para dar profundidade sem atrapalhar visão.
- **Dependências:** `ENH-004`.
- **Testes:** Teste unitário de cálculo `start/end` e clamping; teste visual em `1080p`, `3440×1440` e Android.
- **Critérios de aceitação:** Neblina nunca cobre a UI (`BeginBitmap` desliga fog); zero queda perceptível de FPS.
- **Riscos:** Fog muito densa escondendo monstros (manter `start` conservador).

### `ENH-015` — Fumaça leve com partículas billboard (`SmokeEnabled`)
- **Arquivos envolvidos:** `source/Platform/Enhanced/EnhancedAtmosphere.{h,cpp}`, integração leve em `ZzzEffectParticle.cpp` / `ZzzScene.cpp`.
- **Objetivo:** Adicionar fumaça macia e discreta em fogueiras/braseiros/chaminés usando partículas billboard existentes (baixa contagem, baixa opacidade).
- **Implementação prevista:** Reutilizar texturas de fumaça já presentes em `Data/Effect/`; emitir com teto estrito (`8` `Low` / `16` `Medium` / `24` `High`) apenas próximo ao herói e somente se pool legado estiver `< 80%` ocupado.
- **Dependências:** `ENH-014`.
- **Testes:** Ligar/desligar `SmokeEnabled` ao lado da fogueira de Lorencia; verificar pool sob combate intenso.
- **Critérios de aceitação:** Visual natural sem parecer "borrão cinza" nem derrubar FPS em PC de entrada.
- **Riscos:** Overdraw se sprite for grande demais perto da câmera (clamp de tamanho máximo).

### `ENH-016` — Poeira ambiental e pequenas partículas de luz (`ParticlesQuality`)
- **Arquivos envolvidos:** `source/Platform/Enhanced/EnhancedAtmosphere.{h,cpp}`, integração leve em `ZzzEffectFireLeave.cpp`.
- **Objetivo:** Criar sensação de ar vivo (poeira dourada suspensa e pequenos pontos de luz flutuantes) reaproveitando `ZzzEffectFireLeave.cpp`.
- **Implementação prevista:** Volume cúbico centrado no herói, respawn leve respeitando teto (`0` / `20` / `45` / `80` conforme `ParticlesQuality`), respeitando `MAX_LEAVES` e cedendo em combate pesado.
- **Dependências:** `ENH-014`.
- **Testes:** Teste unitário de budget/spawn rate; validação em Lorencia (`OFF/Low/Medium/High`).
- **Critérios de aceitação:** Movimento suave sem poluir leitura de nomes ou drops no chão.
- **Riscos:** Excessivo em telas pequenas (reduzir padrão Android para `Low`).

---

## EPIC 04 — M4: Equipamentos

### `ENH-017` — Brilho aprimorado de armas (`EquipmentGlowEnabled`)
- **Arquivos envolvidos:** Novos: `source/Platform/Enhanced/EnhancedEquipmentFx.{h,cpp}`, `test/enhanced/EnhancedEquipmentFxTests.cpp`. Existentes: `ZzzBMD.cpp`, `Main.vcxproj`, `CMakeLists.txt`.
- **Objetivo:** Realçar o brilho das armas (`+7` a `+15`, excelentes/especiais) aproveitando os flags `RENDER_CHROME*`, `RENDER_METAL`, `RENDER_BRIGHT` e texturas já existentes.
- **Implementação prevista:** Ajustar curva de cor/pulso suave e faíscas discretas por faixa de nível (`+7..+9`, `+10..+12`, `+13..+15`) via helper puro, sem mexer em `.bmd`.
- **Dependências:** `ENH-004`.
- **Testes:** Teste unitário das curvas de intensidade/faixa; inspeção visual com armas `+0`, `+9`, `+13`, `+15` (incluindo classes `#8`–`#16`).
- **Critérios de aceitação:** Armas mais vibrantes e definidas sem "estourar branco" nem afetar armas `+0..+6`.
- **Riscos:** Misturar cores erradas em `RENDER_CHROME` (limitar multiplicador máximo).

### `ENH-018` — Efeitos aprimorados de armaduras
- **Arquivos envolvidos:** `source/Platform/Enhanced/EnhancedEquipmentFx.{h,cpp}`, `ZzzBMD.cpp`.
- **Objetivo:** Melhorar destaque metálico e acabamento das armaduras `+7..+15` preservando identidade clássica de cada set.
- **Implementação prevista:** Modulação leve de brilho/contraste nas passagens já existentes de `RENDER_CHROME`/`RENDER_METAL` + esporádicos glints discretos em `+13..+15` (respeitando `ParticlesQuality`).
- **Dependências:** `ENH-017`.
- **Testes:** Testar sets clássicos (Dragon, Legendary, Guardian, Dark Master) e sets RealMu.
- **Critérios de aceitação:** Detalhes da armadura continuam nítidos; zero impacto em gameplay/hitboxes.
- **Riscos:** Overdraw em praça cheia com muitos avatares `+15` (desligar glints extras se `visibleActors > 20`).

### `ENH-019` — Efeitos aprimorados de asas e capas
- **Arquivos envolvidos:** `source/Platform/Enhanced/EnhancedEquipmentFx.{h,cpp}`, `ZzzCharacter.cpp` / `ZzzBMD.cpp` (somente render visual).
- **Objetivo:** Dar presença mais viva às asas Lv1/Lv2/Lv3 e capas usando efeitos/partículas já disponíveis.
- **Implementação prevista:** Pulso sutil de luminosidade nas penas/energias e pequenas faíscas ocasionais ao caminhar/parar, respeitando integralmente a decodificação Season 6 de asas (`TASK-016`).
- **Dependências:** `ENH-017`.
- **Testes:** Conferir asas Lv1/Lv2/Lv3 e capas (DL/RF/GL) paradas e em movimento no PC e Android.
- **Critérios de aceitação:** Asas destacam com elegância sem ofuscar o personagem nem quebrar `TASK-016`.
- **Riscos:** Faíscas excessivas em eventos cheios (respeitar teto `ParticlesQuality`).

---

## EPIC 05 — M5: Piloto Visual — Lorencia

### `ENH-020` — Calibração visual completa do piloto Lorencia (`WD_0LORENCIA`)
- **Arquivos envolvidos:** `source/Platform/Enhanced/EnhancedAtmosphere.cpp` (perfil `Lorencia`), `EnhancedEquipmentFx.cpp`.
- **Objetivo:** Integrar HUD Modern + Neblina matinal + Fumaça de fogueiras + Poeira/luzinhas + Brilho de equipamentos em **Lorencia**.
- **Implementação prevista:** Ajuste fino dos parâmetros visuais na praça central, pontes, chaminés/fogueiras e campo aberto fora dos 4 portões.
- **Dependências:** `ENH-013`, `ENH-015`, `ENH-016`, `ENH-019`.
- **Testes:** Percorrer toda Lorencia (PC e Android) alternando todas as 6 configurações em `Options`.
- **Critérios de aceitação:** Visual coeso, quente, nostálgico e nitidamente superior ao original, sem perda de legibilidade.
- **Riscos:** Excesso de neblina ou poeira poluindo a praça (ajustar valores conservadores).

### `ENH-021` — Comparativo visual A/B (antes/depois) em Lorencia
- **Arquivos envolvidos:** `docs/remaster/13-testing-strategy.md` (registro de resultados), screenshots em `I:\MuGlok-Dev\logs\enhanced-ab\`.
- **Objetivo:** Validar visualmente a evolução com pares de screenshots idênticos (`Remaster=OFF` vs. `Remaster=ON`).
- **Implementação prevista:** Capturar `GV-01` (Praça), campo de combate e Inventário/Tooltip na mesma câmera, resolução e personagem em PC e Android.
- **Dependências:** `ENH-020`.
- **Testes:** Revisão visual pelo usuário.
- **Critérios de aceitação:** Aprovação explícita do usuário sobre estética, contraste, nitidez da UI e equipamentos.
- **Riscos:** Ajustes finos de cor/opacidade conforme feedback do usuário.

### `ENH-022` — Benchmark final M5 vs. Baseline M0 + build duplo (PC + Android)
- **Arquivos envolvidos:** `docs/remaster/11-performance-strategy.md` (preencher colunas `Enhanced v1` e deltas).
- **Objetivo:** Comprovar objetivamente que o **MU Season 6 Enhanced v1** cumpre o orçamento leve em PC de entrada, PC intermediário e Android.
- **Implementação prevista:** Repetir medições de FPS médio, 1% low, frame time (avg/p95), CPU, GPU, RAM, VRAM e comparar tamanho do APK antes/depois; validar builds `MSBuild` e `build-android-apk-safe.ps1`.
- **Dependências:** `ENH-021`.
- **Testes:** Suíte C++17 (`test/enhanced/*` + `test/mobile-controls/*`), MSBuild `exit 0`, APK `apksigner` v2 OK, soak test rápido `15 min`.
- **Critérios de aceitação:** Queda de FPS `≤ 5%`, RAM extra `≤ 15 MB`, APK delta `< 2 MB`, `0%` impacto quando `RemasterEnabled=0`.
- **Riscos:** Algum gargalo imprevisto em PC integrado (mitigar reduzindo tetos default de `Low`/`Medium`).

---

## Rastreabilidade: Fora do Escopo Inicial

| Categoria | Itens |
|---|---|
| **Melhorias Futuras (`Enhanced v2+`)** | Perfis atmosféricos leves para Noria, Devias, Dungeon, Lost Tower, Atlans, Tarkan, Icarus, Aida, Kanturu, Crywolf, Valley, Arena, Elbeland, Event Square, Loren Market; tooltips comparativos; cooldown radial; demais janelas secundárias; batching 2D/partículas; áudio ambiental PC / Oboe Android; seção `[Enhanced]` no launcher PC. |
| **Funcionalidades Adiadas** | Novo motor gráfico, Unity/Unreal/SDL GPU, backend Win32 programável GL 3.3+, PBR, Shadow Mapping avançado (PCF 1024/2048), God Rays, Post-Processing FBO (Bloom multi-pass / LUT 3D), pacote de texturas HD pesado. |

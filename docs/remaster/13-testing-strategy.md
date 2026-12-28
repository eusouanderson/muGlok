# 13 — Estratégia de Testes e Qualidade (QA)

> **Regra:** Nenhuma tarefa de remasterização pode ser marcada como `DONE` apenas porque compila. É obrigatória comprovação com testes unitários, validação funcional e evidência visual A/B sem regressões.

---

## 1. Pirâmide de Testes do Remaster

1. **Testes Unitários C++17 Offline (`client-crossplatform/test/remaster/<dominio>/`):**
   - Compilados com `g++ -std=c++17 -Wall -Wextra -Werror` no WSL (zero OpenGL, zero Win32, zero rede).
   - Alvos obrigatórios:
     - `PerformanceManager`: seleção de preset, clamping de budgets e transições do `Crowd LOD Governor`.
     - `UIFramework`: `UiAnchorRect` em `4:3`, `16:9` (`1280×720`, `1920×1080`, `2560×1440`, `3840×2160`), `21:9` (`2560×1080`, `3440×1440`) e `ZOOM UI` (`1.00–1.35`).
     - `AtmosphereEngine`: interpolação de `MapVisualProfile`, combinação distância + altura fog sem `NaN`/clamp inválido.
     - `ParticleEngine`: alocação/liberação O(1) free-list, frustum/distance culling, clamping de overdraw e respeto a budget.
     - `LightingEngine`: seleção `top-N` por influência (`intensity / dist²`), comportamento determinístico com `N=0,4,8,16`.
     - `MaterialEngine`: mapeamento exaustivo de flags `RENDER_*` e upgrades `+0..+15`.
     - `ResourceManager`: resolução em camadas (`Data/Remaster/` -> fallback `Data/`) e evicção LRU.
     - `GraphicsConfig`: round-trip de parsing/serialização da seção `[Graphics]` preservando `ConnectServerHost`/`GameServerHost`.
2. **Testes de Integração (Cliente + OpenMU Local):**
   - Subir OpenMU local (`44405`/`45901`/`5080`) e validar que o cliente com `RemasterEnabled=1` executa exatamente os mesmos fluxos do `RemasterEnabled=0`.
3. **Testes Visuais A/B (Original vs. Remaster):**
   - Protocolo padronizado descrito na Seção 3 abaixo.
4. **Testes de Regressão Win32 + Android:**
   - Gate obrigatório de compilação dupla (`MSBuild Global Release|Win32` + `build-android-apk-safe.ps1`).
   - Teste de fallback forçado (`LegacyOpenGLRenderBackend`) no Windows.
   - Teste de suspensão/retorno de app (`APP_CMD_TERM_WINDOW` → `INIT_WINDOW`) no Android.

---

## 2. Matriz dos 18 Fluxos Obrigatórios de QA (Seção 14)

| # | Fluxo | Windows (`Main.exe`) | Android (APK) | Critério de Aprovação |
|---|---|---|---|---|
| 1 | Inicialização do cliente | ☐ | ☐ | Boot limpo, loga `GL_VERSION`/backend/preset, zero crash |
| 2 | Login (`Remember login`) | ☐ | ☐ | Visual *Obsidian & Antique Gold*, conecta sem falha |
| 3 | Seleção de personagem | ☐ | ☐ | 16 classes visíveis, câmera/iluminação corretas |
| 4 | Entrada em mapas | ☐ | ☐ | Transição sem frame preto/travado, perfil visual carregado |
| 5 | Troca de mapas (`/move`, tecla `M`, portais) | ☐ | ☐ | `AtmosphereEngine` e `ResourceManager` atualizam sem leak |
| 6 | Movimentação | ☐ | ☐ | Clique PC e joystick Android respeitam colisões e animações |
| 7 | Combate (PvE / PvP) | ☐ | ☐ | Dano/alcance/sincronia idênticos; barra HP `0xF3 0xE2` legível |
| 8 | Uso de habilidades (16 classes) | ☐ | ☐ | VFX claros, zero loop infinito ou efeito invisível |
| 9 | Inventário | ☐ | ☐ | Slots, raridade, tooltip comparativo, drag & drop funcionais |
| 10 | Equipamentos (`+0..+15`, asas, montarias) | ☐ | ☐ | Brilho realista sem estourar branco; Fenrir/asas íntegros |
| 11 | Trade | ☐ | ☐ | Layout limpo, troca e confirmação idênticas ao original |
| 12 | Party | ☐ | ☐ | Mini-barras de HP reais e status em tempo real |
| 13 | Guild | ☐ | ☐ | Janela, emblemas e chat de guild legíveis |
| 14 | Quests | ☐ | ☐ | Texto e botões de aceitação/conclusão acessíveis |
| 15 | Eventos (BC/DS/CC/Siege) | ☐ | ☐ | Crowd LOD mantém FPS e clareza em densidade alta |
| 16 | Interface & Modais (Options, CMD, Chat, Auto Helper) | ☐ | ☐ | Regra global de fonte, sem sobreposição ou corte |
| 17 | Resoluções (`720p`, `1080p`, `1440p`, `3440×1440`, `4K`) | ☐ | ☐ | Zero texto ilegível, ancoragem correta, sem borda cortada |
| 18 | Estabilidade prolongada (`≥ 30 min`) | ☐ | ☐ | Sem vazamento crescente de RAM/VRAM, zero crash/flicker |

---

## 3. Protocolo de Testes A/B e Captura de Screenshots

Para comparar objetivamente `RemasterEnabled=0` (**Baseline**) vs `RemasterEnabled=1` (**Remaster**) em cada preset:

### 3.1 Pontos Fixos de Captura (*Golden Views*)
| ID | Mapa | Coordenada Sugerida | O que Valida |
|---|---|---|---|
| `GV-01` | Lorencia (`0`) | Praça central / fonte (`~130, 125`) | Sol quente, fogueiras, água, sombras, HUD completo |
| `GV-02` | Noria (`3`) | Chaos Goblin / árvore central (`~175, 110`) | Vagalumes, névoa verde, glow emissivo |
| `GV-03` | Devias (`2`) | Entrada do castelo (`~215, 45`) | Neve, contraste frio/quente, tonemapping sem estourar branco |
| `GV-04` | Dungeon (`1`) | Corredor com tochas (`~110, 240`) | `LightingEngine` dinâmico, height fog subterrâneo |
| `GV-05` | Atlans (`7`) | Entrada / corais (`~20, 20`) | Bolhas, neblina subaquática, caustics/água |
| `GV-06` | Icarus (`10`) | Ponte de nuvens (`~15, 15`) | Horizonte amplo, God Rays (`ULTRA`), brilho de asas |
| `GV-07` | Crywolf (`34`) / Valley (`30`) | Área de batalha / portão | Crowd LOD com múltiplos avatares e efeitos |
| `GV-08` | Inventário + Tooltip + Opções | Qualquer vila | Nitidez tipográfica, raridade, comparação, escala |

### 3.2 Regras de Captura
- Mesma resolução, mesmo `CameraAngle[2]` / zoom, mesmo personagem e equipamento, mesma hora de referência.
- Nome padronizado: `<GoldenView>_<Platform>_<Resolution>_<Mode>_<Preset>.png` (ex.: `GV-01_win32_1920x1080_remaster_high.png`).
- Anexar `FPS`, `frame ms (avg / p95)`, `draw calls`, `RAM` e `partículas ativas` do overlay de profiling em cada par A/B.
- Screenshots temporárias ficam fora do Git (em `I:\MuGlok-Dev\logs\remaster-ab\`).

---

## 4. Critérios de Bloqueio de Merge (Gates)

Um EPIC ou tarefa é **REJEITADO** automaticamente se ocorrer qualquer um dos itens:
1. Qualquer regressão funcional em login, combate, movimentação, inventário, baú, trade ou `/move`.
2. Queda de FPS `> 10%` no preset `PERFORMANCE` em relação ao baseline (`RemasterEnabled=0`).
3. Quebra de compilação em `Main.vcxproj` (Win32) ou `CMakeLists.txt` (Android).
4. Crash ou tela preta ao perder/restaurar foco/contexto EGL ou ao forçar fallback GL 1.1.
5. Qualquer alteração não autorizada em protocolo de rede ou arquivos `.bmd`/`.att`/`.ozj` originais.

# 06 — Atmosphere Engine, Weather Engine e Particle Engine

> **Aviso de Revisão de Escopo (MU Season 6 Enhanced):** No **Escopo Inicial (`M3`)**, entram apenas **neblina simples via `RenderBackend::ConfigureLinearFogRange`**, **fumaça billboard leve**, **poeira ambiental** e **pequenas partículas de luz** reaproveitando `ZzzEffectParticle`/`ZzzEffectFireLeave` (ver [`05-graphics-architecture.md`](./05-graphics-architecture.md) e [`15-task-backlog.md`](./15-task-backlog.md)). Recursos avançados deste documento (height fog em shader, pool free-list O(1), batching VBO e Particle Atlas) estão classificados como **Melhorias Futuras**.

> **Base real reutilizada:** `ZzzEffectFireLeave.cpp` (`MAX_LEAVES=200`/`400`), `ZzzEffectParticle.cpp` (`MAX_PARTICLES=3000`), `ZzzEffectJoint.cpp` (`MAX_JOINTS=500`), `ZzzEffect.cpp` (`MAX_EFFECTS=200`), `ZzzOpenglUtil.cpp` (`FogEnable`, `FogDensity`, `FogColor`), `Platform/OpenGLESRenderBackend.cpp` (uniforms de fog já existentes no GLSL ES 1.00).

---

## 1. `AtmosphereEngine` — Neblina e Profundidade Espacial

### 1.1 Struct de Perfil por Mapa (`MapVisualProfile`)
Centraliza parâmetros hoje espalhados em `if (World == WD_...)` nos 26 arquivos `GM*.cpp`:

- `world_id`: identificador `WD_*` (`MapManager.h`).
- `fog_mode`: `Linear`, `Exp2` ou `HeightAware`.
- `fog_color[3]`: cor RGB atmosférica (ex.: azul-gelo em Devias, ocre-dourado em Tarkan, verde-musgo em Noria, índigo-abissal em Atlans).
- `fog_start` / `fog_end`: sincronizados ao `CameraViewFar` (`2000` em `PERFORMANCE`, até `2800` em `ULTRA`) para eliminar o corte seco do horizonte em telas widescreen/ultrawide (`3440×1440`, `2560×1080`).
- `height_fog_base_z` / `height_fog_falloff` / `height_fog_density`: névoa rasteira concentrada em vales, pontes, pântanos e masmorras (Dungeon, Swamp of Darkness, Lorencia matinal).
- `mist_layer_count`: planos de névoa horizontal semitransparentes com scroll suave de UV (`0` em `PERFORMANCE`, `1–2` em `HIGH`, `2–3` em `ULTRA`).
- `ambient_tint[3]` e `sun_dir[3]` / `sun_color[3]`: consumidos pelo `LightingEngine`.
- `weather_kind`: `None`, `Leaves`, `Snow`, `Blizzard`, `Rain`, `Fireflies`, `Embers`, `Bubbles`, `SandDust`, `ArcaneMotes`.

### 1.2 Fórmulas de Neblina em Shader (Baixo Custo GPU)
- **Neblina por distância:** `fDist = clamp((viewDist - fogStart) / max(fogEnd - fogStart, 1.0), 0.0, 1.0)` (compatível com o shader GLES2 atual).
- **Neblina por altura (`HIGH`/`ULTRA`):** `fHeight = clamp(exp(-max(worldZ - baseZ, 0.0) * falloff), 0.0, 1.0) * heightDensity`.
- **Combinação final:** `fogFactor = clamp(1.0 - (1.0 - fDist) * (1.0 - fHeight), 0.0, 1.0)`.
- **Região (opcional por tile/sub-área):** interpolação suave (`dt * 0.8`) quando o jogador entra em `TW_SAFEZONE`, área subterrânea ou região de boss (ex.: Lost Tower topo, Kanturu Core), evitando saltos bruscos de cor.

### 1.3 Efeitos Ambientais em Camadas
- **Fumaça ambiental e poeira suspensa:** sprites grandes de baixa opacidade (`alpha 0.08–0.18`), culling estrito contra `overdraw` (máx. 2–3 camadas sobrepostas na tela).
- **Cinzas e brasas (Tarkan / Lost Tower / Vulcanus / Ferea):** drift ascendente com leve turbulência senoidal.
- **Folhas e vento (Lorencia / Aida / Elbeland):** direção de vento compartilhada por mapa para coerência visual.
- **Atmosfera subterrânea (Dungeon / Kalima / Barracks):** névoa rasteira fria contrastando com luz quente de tochas.

---

## 2. `WeatherEngine` — Evolução de `ZzzEffectFireLeave.cpp`

Em vez de duplicar o sistema existente de folhas/neve/bolhas, o `WeatherEngine` envolve `ZzzEffectFireLeave.cpp` com:

1. **Emissão orientada a câmera/herói:** partículas nascem em um volume cúbico em torno de `Hero->Object.Position` (não desperdiça pool em partes fora da tela).
2. **Respawn contínuo sem alocação dinâmica:** reuso de slot morto em O(1) via free-list.
3. **Escalonamento por preset e clima:**

| Preset | Folhas/Neve/Bolhas Máx. | Camadas de Névoa | Poeira/Brasas | Transição de Região |
|---|---|---|---|---|
| `PERFORMANCE` | `80` (`≤ 40%` do pool legado) | `0` | Desligada | Instantânea / linear |
| `HIGH` | `200` | `1–2` | Ativa (`≤ 60`) | Suave (`1.2s`) |
| `ULTRA` | `400` | `2–3` | Ativa (`≤ 120`) | Suave (`1.2s`) + vento dinâmico |

4. **Safezone & Indoor Awareness:** reduz intensidade de nevasca/chuva em áreas cobertas quando identificadas pelos metadados de tile/mapa.

---

## 3. `ParticleEngine` — Pooling, Culling e Controle de Overdraw

### 3.1 Problemas Atuais (`CONFIRMADO`)
- Arrays estáticos separados (`Particles[3000]`, `Joints[500]`, `Sprites[1000]`, `Effects[200]`, `Blurs[100]`) sem orçamento unificado.
- Desenho sem agrupamento por textura/blend mode gera centenas de draw calls e trocas de estado por frame.
- Nenhuma proteção adaptativa contra excesso de overdraw em Castle Siege ou aglomerações.

### 3.2 Arquitetura Proposta do `ParticleEngine`
1. **Object Pooling Estruturado:**
   - Free-list O(1) (índice inteiro) evitando busca linear nos `3000` slots a cada `CreateParticle()`.
   - Zero `new`/`delete` durante gameplay.
2. **Frustum & Distance Culling:**
   - Reaproveita `TestFrustrum2D` (com margem de raio da partícula) antes de atualizar/emitir draw call.
   - Corte por distância conforme prioridade: `Ambient` (900u), `Secondary` (1300u), `SkillCore` (1800u), `Boss/Alert` (sempre visível dentro do frustum).
3. **Ordenação e Batching:**
   - Agrupar por `(texture_id, blend_mode)` em dois passes:
     - **Alpha-blended** (fumaça, névoa, poeira): ordenado grosso back-to-front por bucket de distância.
     - **Additive (`RENDER_BRIGHT`)** (fogo, raio, magia, energia, brilho): não depende de ordem — batching puro em VBO dinâmico único (reduz drasticamente draw calls).
4. **Controle de Overdraw & Limites de Memória:**
   - Clamping do tamanho em tela de partículas de fumaça/névoa para evitar que um único sprite próximo ocupe `100%` da tela (principal causa de queda em GPUs integradas e mobile).
   - Limite de textura: reutilização de um **Particle Atlas** único (`.OZT` 1024×1024) para novas partículas do remaster (fumaça macia, brasa, faísca, gota, floco, bolha, anel de onda de choque, glow radial), sem remover as texturas legadas usadas pelas skills clássicas.
5. **Atualização Seletiva:**
   - Partículas puramente ambientais atualizam física em `30 Hz` com interpolação visual quando fora de `ULTRA`, liberando CPU no Android e em cenas lotadas.

---

## 4. Critérios de Aprovação Técnica (Seção 4.1 e 4.3)

- Zero alocação dinâmica no hot loop de atualização/render de partículas.
- Redução mensurável de draw calls de partículas (`≥ 40%` em cenas de combate intenso em `HIGH`/`ULTRA` com batching).
- Nenhum estouro de pool nem artefato visual de "quadrado branco/preto" ao trocar de mapa ou retornar de background no Android.
- Em `RemasterEnabled=0`, o comportamento de `ZzzEffect*` e `ZzzEffectFireLeave` é idêntico ao cliente original.

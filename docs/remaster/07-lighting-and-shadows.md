# 07 — Lighting Engine, Shadow Engine, Material Engine e Post-Processing

> **Aviso de Revisão de Escopo (MU Season 6 Enhanced):** Este documento é preservado apenas como **referência técnica futura/adiada**. **PBR, Shadow Mapping avançado (PCF 1024/2048), God Rays, Post-Processing em FBO (Bloom multi-pass / LUT 3D) e LightingEngine em shader foram ADIADOS** e **não** fazem parte do escopo inicial (`M0`–`M5`). Na versão Enhanced v1 (`M4`), o brilho de armas, armaduras e asas reaproveita exclusivamente `ZzzBMD` (`RENDER_CHROME*`/`METAL`/`BRIGHT`) e texturas existentes.

> **Objetivo (futuro/adiado):** Elevar radicalmente a percepção de profundidade, volume e material metálico/mágico do MU Season 6 preservando os modelos `.bmd` originais e garantindo fallback estável em hardware limitado.

---

## 1. `LightingEngine` — Iluminação Atmosférica e Dinâmica

### 1.1 Diagnóstico Atual (`CONFIRMADO`)
- `ZzzLodTerrain.cpp` mantém `PrimaryTerrainLight` (`256×256` RGB em CPU), somado frame a frame por `AddTerrainLight()`.
- `ZzzBMD.cpp` aplica vertex lighting simples em CPU usando `BodyLight` e `g_Luminosity`.
- Não há direção solar/lunar coerente por mapa, nem luzes pontuais per-pixel em armaduras/paredes, nem emissividade seletiva.

### 1.2 Estratégia de Evolução (Camada Híbrida)
1. **Iluminação Ambiente + Direcional por Mapa (via `MapVisualProfile`):**
   - Hemisphere ambient leve: cor do céu (`skyColor`) para normais apontando para cima (`+Z`), cor do chão (`groundColor`) para baixo (`-Z`).
   - Luz direcional única (`sunDir`, `sunColor`, `sunIntensity`) — ex.: sol dourado inclinado em Lorencia, luar azulado em Crywolf, luz zenital fria filtrada pela água em Atlans.
   - Mantém `PrimaryTerrainLight` multiplicado como AO/lightmap estático de base (preserva exatamente a sombra pintada nos mapas clássicos!).
2. **Fila de Luzes Locais Dinâmicas (`PointLightQueue`):**
   - Sempre que o jogo chama `AddTerrainLight(x, y, color, range)` (tochas, fogueiras, skills de fogo/raio, portais, joias dropadas), um hook opcional submete a luz também à `PointLightQueue`.
   - Ordenação por influência visual (`intensity / (dist² + 1)`) selecionando apenas o **top-N**:
     - `PERFORMANCE`: `0` no shader (usa somente `PrimaryTerrainLight` existente).
     - `HIGH`: até **`8`** luzes dinâmicas no Win32 / **`4`** no Android.
     - `ULTRA`: até **`16`** luzes dinâmicas no Win32 / **`8`** no Android.
3. **Emissividade Seletiva:**
   - Runas, olhos de monstros, chamas de armas `+13..+15`, cristais, fogueiras e portais marcados para não sofrerem escurecimento excessivo pela luz ambiente de mapas sombrios (Dungeon, Lost Tower, Swamp of Darkness).

---

## 2. `ShadowEngine` — Estratégia Realista Sem Reconstrução Total

### 2.1 Comparativo Técnico

| Técnica | Qualidade | Custo CPU | Custo GPU | Compatibilidade | Recomendação |
|---|---|---|---|---|---|
| **Stencil Shadow Volumes** (`ShadowVolume.cpp` atual) | Bordas duras, sujeito a artefatos | Alto | Alto (fillrate) | Somente Win32 | **Descontinuar** nos presets novos; manter apenas em fallback legado |
| **Blob Shadow Suave + Projeção Plana** | Suave, ancora o personagem no chão | Muito baixo | Muito baixo | Win32 GL 1.1 + Android GLES2 | **`PERFORMANCE` (padrão mobile/PC fraco)** |
| **Shadow Map 2D Ortográfico (PCF 2×2)** | Sombras nítidas/suaves em personagens, monstros e árvores/estruturas próximas | Baixo–Médio | Médio | Win32 GL 2.1+/FBO e Android GLES2 (se `OES_depth_texture`) | **`HIGH` (`1024×1024`)** |
| **Shadow Map 2D Ortográfico (PCF 3×3 + bias adaptativo)** | Maior alcance e definição | Médio | Médio–Alto | Win32 GL 2.1+/FBO | **`ULTRA` (`2048×2048`)** |

### 2.2 Detalhes de Implementação do Shadow Map (Futuro EPIC 10)
- **Caixa ortográfica ancorada ao herói** (`texel snapping` para evitar "shimmering" / serrilhado dançando quando a câmera anda).
- **Alcance:** raio de `~1400` unidades em `HIGH` e `~2000` em `ULTRA` (onde o jogador realmente enxerga).
- **Somente casters relevantes:** herói, jogadores/monstros dentro do raio, árvores/pilares principais (com budget máx. de casters em multidões: `40` em `HIGH`, `80` em `ULTRA`).
- **Blend ambiental:** força da sombra controlada por `MapVisualProfile` (suave em Dungeon/Atlans; mais marcada em Lorencia/Tarkan/Devias).

---

## 3. `MaterialEngine` — Evolução dos Flags `RENDER_*` do `.bmd`

Sem modificar nenhum arquivo `.bmd`, o `MaterialEngine` traduz os flags já existentes em `ZzzBMD.h` (`CONFIRMADO`):

| Flag BMD Existente | Comportamento Atual | Melhoria no `MaterialEngine` (Shader) |
|---|---|---|
| `RENDER_TEXTURE` | Difusa simples | Difusa + iluminação direcional/ambiente + fog distância/altura |
| `RENDER_CHROME` / `CHROME2..7` | UV esférica simples | Specular metálico + **Fresnel de borda** suave + tint por nível de upgrade (`+7..+15`) |
| `RENDER_METAL` | Reflexo metálico estático | Roughness aparente reduzida + highlight especular nítido direcional |
| `RENDER_BRIGHT` | Additive blend simples | Emissivo puro (alimenta o threshold do Bloom em `HIGH`/`ULTRA`) |
| `RENDER_WAVE` / `WAVE_EXT` | Deslocamento UV em CPU | Scroll de UV + distorção normal simulada em shader |
| `RENDER_OIL` | Brilho escorregadio | Iridescência controlada (sem efeito arco-íris exagerado) |
| `RENDER_DOPPELGANGER` | Overlay fantasmagórico | Fresnel espectral translúcido elegante |
| **Água (`CSWaterTerrain.cpp`)** | Grid CPU + textura animada | Normal procedural dual-scroll + reflexo Fresnel do céu/neblina + espuma sutil nas margens |
| **Superfícies molhadas (Devias/Atlans/Dungeon)** | Não existe | Leve aumento de especularidade por região/mapa no `ULTRA` |

> **Regra de fidelidade:** nenhum material deve apagar a cor clássica do set (ex.: Dragon continua vermelho-escuro com bordas metálicas douradas; Legendary continua azul-aço brilhante; Grand Soul continua translúcido energético).

---

## 4. `PostProcessing` — Cadeia FBO Contida e Elegante

Executada **somente** quando `RenderBackend` suporta FBOs e o preset é `HIGH` ou `ULTRA` (desligada automaticamente em `PERFORMANCE` e no fallback GL 1.1):

1. **Scene Color FBO:** renderiza o mundo 3D em textura `RGBA8` (ou `RGBA16F` se suportado no Win32 GL 3.x). **A UI/HUD é sempre desenhada DEPOIS do post-processing** para manter texto e ícones 100% nítidos!
2. **Bloom Leve (2 níveis, 1/2 ou 1/4 resolução):**
   - Luminância threshold (`~0.85`) captura apenas áreas emissivas (`RENDER_BRIGHT`, fogo, joias, magias, armas `+13..+15`).
   - Blur Gaussiano separável (horizontal + vertical).
   - Composição aditiva moderada (`intensity: 0.18–0.28` — nunca ofuscar o cenário).
3. **Tonemapping + Color Grading (Passe Final Único):**
   - ACES filmic aproximado (barato em GLSL) evita branco estourado quando múltiplas magias se sobrepõem.
   - Tint/contraste/saturação por `MapVisualProfile` (ou LUT 2D `256×16` carregada pelo `ResourceManager` com fallback para matriz 3×3 barata).
   - Vinheta extremamente sutil (`≤ 0.10` nos cantos em `ULTRA`).
4. **God Rays (Raios Solares — Exclusivo `ULTRA` Desktop):**
   - Radial blur screen-space leve (`8–12` taps) em mapas externos ensolarados (Lorencia, Noria, Icarus, Elbeland, Aida) quando a direção do sol estiver favorecida.
   - Desligado em Android por custo de fillrate/bateria.

---

## 5. Estratégia de Fallback Automático

Se qualquer etapa falhar no boot (compilação de shader, criação de FBO, driver sem extensão):
1. Logar motivo exato em `MuError.log` (PC) / `logcat` (Android).
2. Rebaixar **apenas** o subsistema afetado (ex.: desativa `PostProcessing` ou `ShadowMap`) mantendo os demais recursos estáveis.
3. Nunca impedir o usuário de logar e jogar.

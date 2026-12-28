# 02 — Auditoria Profunda de Renderização

> **Objetivo:** Documentar o pipeline gráfico real do cliente atual (Windows e Android), suas limitações exatas e a viabilidade técnica de shaders, FBOs, iluminação, sombras e pós-processamento.

---

## 1. Comparativo dos Backends Atuais (`platform::RenderBackend`)

A interface comum em `client-crossplatform/source/Platform/RenderBackend.h` (`CONFIRMADO`) define o contrato atual:

- **Projeção e Pilha de Matrizes:** `SetViewport`, `PushPerspectiveScene` (inclui parâmetros de `fog_enabled`, `fog_density`, `fog_color`), `PushOrthoScene`, `PushOrthoSceneViewport`, `PushModelView`, `RotateModelView`, `TranslateModelView`, `CopyModelViewMatrix`.
- **Estado Gráfico:** `SetDepthTestEnabled`, `SetCullFaceEnabled`, `SetDepthMaskEnabled`, `SetTextureEnabled`, `SetAlphaTestEnabled`, `SetBlendState`, `SetDepthFunction`, `SetAlphaFunction`, `SetFogEnabled`, `ConfigureLinearFog`, `ConfigureLinearFogRange`, `SetTextureCombineMode` (`Modulate`/`Add`), `SetCurrentColor`, `GetCurrentColor`.
- **Primitivas:** `DrawQuad2D`, `DrawTriangleFan2D`, `DrawQuad3D`, `DrawTriangleList3D`, `DrawLineList3D`, `DrawPrimitiveArray3D`.

| Capacidade | Windows: `LegacyOpenGLRenderBackend` (`RenderBackend.cpp`) | Android: `OpenGLESRenderBackend` (`OpenGLESRenderBackend.cpp`) |
|---|---|---|
| **API Subjacente** | OpenGL 1.1 Fixed-Function (`opengl32.lib`, `glu32.lib`, `glprocs.lib`) | EGL + OpenGL ES 2.0 (`GLESv2`) |
| **Shaders Programáveis** | **Não possui** (usa pipeline fixo) | **Possui** (`ShaderProgramState`, GLSL ES 1.00) |
| **Uniforms Atuais** | N/A | `projection_matrix`, `model_view_matrix`, `texture_sampler`, `current_color`, `alpha_ref`, `texture_enabled`, `use_vertex_color`, `alpha_test_enabled`, `fog_enabled/mode/density/start/end/color`, `texture_combine_mode` |
| **VAO / VBO Persistentes** | Não (immediate mode / client-side arrays) | Não (envio por draw call via atributos `0/1/2`) |
| **FBO / Render-to-Texture** | Não | Não |
| **Fog em Hardware/Shader** | `GL_FOG` linear/exp legado | Sim, em fragment shader GLSL ES 1.00 |
| **Shadow Volumes** | `GL_STENCIL_TEST` (`ShadowVolume.cpp`) — alto custo CPU/GPU | Parcial/desabilitado na prática por custo e stencil |
| **Extensão Dinâmica** | `wglGetProcAddress` já é utilizado (`ZzzOpenglUtil.cpp:843,893`) | EGL / GLES2 nativo (pode sondar `GL_OES_depth_texture`, `OES_packed_depth_stencil`, `OES_vertex_array_object` ou GLES3) |
| **Classificação** | `CONFIRMADO` | `CONFIRMADO` |

---

## 2. Fluxo Real de um Frame (`MainScene`)

```mermaid
flowchart TD
    A["RenderScene(hDC) — ZzzScene.cpp"] --> B["CalcFPS() + UpdateSceneState()"]
    B --> C["MainScene() — Clear Color/Depth"]
    C --> D["BeginOpengl() / PushPerspectiveScene() (FOV 55, Near 20, Far 2000)"]
    D --> E["Terreno (ZzzLodTerrain.cpp) + Água (CSWaterTerrain.cpp)"]
    E --> F["Objetos Estáticos & Cenário (ZzzObject / GM*.cpp)"]
    F --> G["Personagens, Monstros e NPCs (ZzzCharacter / ZzzBMD CPU Skinning)"]
    G --> H["Sombras (ShadowVolume Stencil ou Projeção Plana RENDER_SHADOWMAP)"]
    H --> I["Partículas, Joints, Blurs, Folhas/Clima (ZzzEffect*)"]
    I --> J["EndOpengl() / PopScene()"]
    J --> K["BeginBitmap() / PushOrthoScene(WindowWidth, WindowHeight)"]
    K --> L["NewUIManager::Render() (88 janelas NewUI*)"]
    L --> M["Overlays: MobileHudOverlay (Android) / Win32AutoHelperUi (PC)"]
    M --> N["RenderInfomation() / Tooltips / Mensagens / Cursor"]
    N --> O["PresentCurrentFrame() / SwapBuffers"]
```

> **Ponto de atenção crítico (`CONFIRMADO`):** O `ShadowVolume.cpp` e diversas funções em `ZzzBMD.cpp` e `ZzzOpenglUtil.cpp` ainda misturam chamadas diretas OpenGL (`glColor3fv`, `glEnable(GL_STENCIL_TEST)`, `glPolygonMode`, `glMatrixMode`) com chamadas ao `platform::RenderBackend`. Antes de ativar um pipeline com FBO ou shader no Windows, essas chamadas precisam ser auditadas e roteadas ou isoladas.

---

## 3. Auditoria dos Gargalos e Limitações Técnicas

### 3.1 Draw Calls e Trocas de Estado
- **Situação (`CONFIRMADO`):** tanto o terreno, os BMDs (`MAX_MESH=50`), as partículas (`MAX_PARTICLES=3000`) quanto os botões de UI disparam muitos draw calls pequenos individuais com alterações frequentes de textura/blend/color.
- **Impacto:** gargalo de CPU em cenas cheias (Lorencia praça, Castle Siege, eventos), especialmente em Android e em resoluções altas (`2560×1440`, `3440×1440`, `3840×2160`) por overdraw de partículas aditivas.

### 3.2 Skinning e Iluminação 100% em CPU
- **Situação (`CONFIRMADO`):** `ZzzBMD.cpp` transforma todos os vértices (`MAX_BONES=200`) na CPU a cada frame, e `ZzzLodTerrain.cpp` atualiza `PrimaryTerrainLight` (grid `256×256` RGB) via `AddTerrainLight()`.
- **Impacto:** cada personagem adicional com asa, arma brilhante (`+15`) e aura aumenta custo linear de CPU. Não há luz direcional per-pixel nem especular Fresnel nos materiais metálicos.

### 3.3 Pools Estáticos de Efeitos
Valores exatos (`CONFIRMADO` em `_define.h` e `ZzzEffectBlurSpark.cpp`):

| Pool | Constante | Valor Atual | Arquivo |
|---|---|---|---|
| Partículas | `MAX_PARTICLES` | `3000` | `_define.h:463` |
| Efeitos (objetos VFX) | `MAX_EFFECTS` | `200` | `_define.h:459` |
| Joints (raios/fitas/trilhas) | `MAX_JOINTS` | `500` | `_define.h:507` |
| Sprites | `MAX_SPRITES` | `1000` | `_define.h:462` |
| Folhas/Clima | `MAX_LEAVES` / `MAX_LEAVES_DOUBLE` | `200` / `400` | `_define.h:464,466` |
| Blurs de armas | `MAX_BLURS` | `100` | `ZzzEffectBlurSpark.cpp:18` |

> **Conclusão:** aumentar esses limites às cegas derrubaria o FPS em cenas lotadas e aumentaria overdraw. A estratégia correta é **culling por distância/frustum + object pooling ordenado + budgets dinâmicos por preset**.

### 3.4 Neblina e Distância de Câmera
- **Situação (`CONFIRMADO` em `ZzzOpenglUtil.cpp:21-37`):** `CameraFOV=55.f`, `CameraViewNear=20.f`, `CameraViewFar=2000.f`, `FogEnable=false` por padrão global (ativado localmente por mapa/efeito), `FogDensity=0.0004f`.
- **Problema em Widescreen/Ultrawide:** `3440×1440` e `2560×1080` expõem bordas abruptas do terreno quando `CameraViewFar=2000.f` sem neblina linear suave cobrindo os últimos 20–30% do frustum.
- **Solução planejada:** manter `CameraViewNear=20.f` (preserva precisão Z-buffer e picking), escalar `CameraViewFar` apenas por preset (`2000`–`2800` em `HIGH`/`ULTRA` testado contra `TestFrustrum2D`) e aplicar neblina por distância **+ altura** em shader.

### 3.5 Sombras
- **Situação (`CONFIRMADO`):** `ShadowVolume.cpp` calcula volumes extrudados em CPU e escreve stencil buffer. Bordas são duras, custosas e sujeitas a artefatos de auto-interseção. No Android/GPUs móveis, stencil volumes têm custo de fillrate desproporcional.
- **Alternativa viável:**
  - `PERFORMANCE`: sombras de contato/blob suave sob pés + projeção plana existente otimizada.
  - `HIGH` / `ULTRA`: Shadow Map ortográfico 2D único em FBO (1024×1024 `HIGH`, 2048×2048 `ULTRA`) com filtro PCF 2×2/3×3 leve centrado na câmera do jogador — somente em backend programável.

### 3.6 Texturas e Memória de Vídeo
- **Situação (`CONFIRMADO`):** `GlobalBitmap.cpp` aceita apenas `.OZJ` (JPEG com header 24 bytes) e `.OZT` (TGA). Não lê PNG/WebP/DDS/KTX diretamente.
- **Impacto:** texturas de UI em 1080p/4K ou mapas de ruído/LUT para shaders exigem ou conversão para `.OZT` (suporta canal alpha, descomprimido na VRAM) ou adição opcional de loader isolado em `ResourceManager` (ex.: `stb_image` apenas se aprovado no ADR-006 — **não obrigatório na Fase 1**).

### 3.7 Pós-Processamento e Transparência
- **Situação (`CONFIRMADO`):** sem FBO, não é possível fazer bloom real, tonemapping, correção de cor (LUT/color grading) ou god rays de tela.
- **Viabilidade:**
  - **Win32:** viável com OpenGL 2.1 + `EXT_framebuffer_object` (ou OpenGL 3.0+ core/compat). Requer `glGenFramebuffers`, `glBindFramebuffer`, `glFramebufferTexture2D` carregados via `wglGetProcAddress` com checagem de NULL e fallback automático.
  - **Android:** FBO nativo existe no OpenGL ES 2.0 (`glGenFramebuffers`), mas o fillrate de GPUs mobile em `1080p/1440p` é sensível: **bloom em FBO 1/4 de resolução apenas em `HIGH`/`ULTRA` opcional**, desligado por padrão em `PERFORMANCE`.

### 3.8 Compatibilidade de `RenderColorRadius` e Alpha
- **Nota de engenharia (`CONFIRMADO` no histórico do MuGlok):** em `ZzzOpenglUtil.cpp`, passar `Alpha > 0` em `RenderColorRadius` substitui a cor atual por branco/preto sólido. Novos componentes de UI (`UIFramework`) devem sempre configurar cor via `SetCurrentColor` e passar `Alpha = 0.0f` ou usar quad texturizado / shader de borda arredondada (SDF 2D em shader, zero aliasing em qualquer resolução).

---

## 4. Veredicto de Viabilidade Técnica

| Recurso | Windows (GL 2.1+/3.3 Compat) | Windows Fallback (GL 1.1) | Android (GLES 2.0) | Esforço |
|---|---|---|---|---|
| **Fog distância + altura (shader)** | Viável | Somente fog linear fixo | Viável (extender shader existente) | Baixo |
| **Luz direcional + ambiente por mapa** | Viável | Tint de `PrimaryTerrainLight` | Viável | Médio |
| **Luzes dinâmicas locais (top 8–16)** | Viável (uniform array) | `AddTerrainLight` existente | Viável (top 4–8) | Médio |
| **Materiais Fresnel / Specular / Emissivo** | Viável | `RENDER_CHROME`/`METAL` atual | Viável (shader leve) | Médio |
| **Batching de Partículas / Quads 2D** | Viável (VBO dinâmico) | Arrays em memória | Viável (reduz muito CPU) | Médio |
| **Shadow Map 2D PCF** | Viável (`1024`/`2048`) | Blob/planar | Somente `ULTRA` (se `OES_depth_texture`) | Alto |
| **Bloom meia/quarto resolução** | Viável | Desligado (sprites glow) | Opcional `1/4 res` | Médio |
| **Tonemapping + Color Grading (LUT)** | Viável | Desligado (tint simples) | Viável no passe final | Baixo–Médio |
| **God Rays (screen-space radial blur)** | Viável (`ULTRA`) | Desligado | Desligado (custo/bateria) | Médio |
| **Água reflexiva/normal simulada** | Viável (shader `CSWaterTerrain`) | Textura animada atual | Versão leve (Fresnel+scroll) | Médio |
| **HUD SDF / Alta Resolução** | Viável | Texturas `.OZT` | Viável | Baixo–Médio |

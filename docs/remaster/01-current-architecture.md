# 01 — Auditoria da Arquitetura Atual

> **Escopo:** Levantamento factual dos 20 sistemas exigidos na Seção 2 do plano de remaster, baseado diretamente no código-fonte de `/home/bob/MuGlok`.  
> **Nota:** Nenhuma modificação foi feita no projeto durante esta auditoria.

---

## 1. Visão Macro da Arquitetura Atual

```mermaid
flowchart TD
    subgraph Platforms["Camadas de Plataforma"]
        Win32["Windows Win32 (Main.vcxproj / MSVC v143 / x86)"]
        Android["Android (CMakeLists.txt / NDK Clang / arm64-v8a)"]
        Launcher["Launcher PC (launcher-pc / Electron + TS)"]
    end

    subgraph Core["Cliente C++ Compartilhado (client-crossplatform/source/)"]
        Loop["Loop Principal & Cenas (ZzzScene.cpp / Winmain.cpp / android_bootstrap.cpp)"]
        Net["Rede & Protocolo (WSctlc / WSclient / ProtocolProfile / SimpleModulus)"]
        World["Mundo & Entidades (ZzzLodTerrain / CSWaterTerrain / ZzzCharacter / MapManager)"]
        Assets["Assets & Modelos (GlobalBitmap / ZzzTexture / ZzzBMD / BmdLea256)"]
        VFX["Efeitos & Partículas (ZzzEffect* / ShadowVolume / ZzzEffectFireLeave)"]
        UI["Interface NewUI (88 classes) + Pré-jogo (CWin) + Overlays"]
        Audio["Áudio (DSPlaySound + wzAudio Win32 / AudioAndroidStub)"]
        Render["platform::RenderBackend (RenderBackend.h)"]
    end

    subgraph Backends["Backends Gráficos Atuais"]
        GL11["LegacyOpenGLRenderBackend (OpenGL 1.1 Fixed-Function)"]
        GLES2["OpenGLESRenderBackend (EGL + GLES 2.0 / GLSL ES 1.00)"]
    end

    subgraph Server["Backend Compartilhado (server-openmu/)"]
        OpenMU["MUnique/OpenMU (.NET 10 / C# / MIT)"]
    end

    Win32 --> Loop
    Android --> Loop
    Launcher -->|patch + INI| Win32
    Loop --> Net
    Net <-->|TCP 0xC1..0xC4 + SimpleModulus| OpenMU
    Loop --> World
    Loop --> VFX
    Loop --> UI
    Loop --> Audio
    World --> Assets
    VFX --> Assets
    World --> Render
    VFX --> Render
    UI --> Render
    Render --> GL11
    Render --> GLES2
```

---

## 2. Auditoria Completa dos 20 Sistemas

| # | Sistema | Arquivo / Módulo Principal | Responsabilidade | Funcionamento Atual | Dependências | Limitações | Possibilidade de Extensão | Riscos de Modificação | Status |
|---|---|---|---|---|---|---|---|---|---|
| 1 | **Linguagens** | Monorepo (`client-crossplatform/`, `server-openmu/`, `launcher-pc/`) | Implementação de cliente, servidor e launcher | Cliente em C++ (MSVC v143 Win32 / Clang C++17 Android); Servidor em C# (.NET 10); Launcher em TypeScript/Electron; Java mínimo (`MuNativeActivity.java`). | Toolchains MSVC, NDK/Gradle, .NET 10, Node.js | Código legado C++ mistura padrões antigos (macros, globais, Win32) com módulos `Platform/` modernos. | Alta: novos módulos C++17 limpos dentro de `source/Platform/Remaster/`. | Quebrar compatibilidade MSVC x86 vs Clang LP64 se não seguir tipos portáveis. | `CONFIRMADO` |
| 2 | **Engine / Framework Gráfico** | `client-crossplatform/source/Platform/RenderBackend.{h,cpp}` | Abstração própria de renderização (não usa Unity/Unreal/Godot/SDL) | Engine customizada Webzen Season 5.2/6 com camada de abstração `platform::RenderBackend` criada no MuGlok. | `opengl32.lib`/`glu32.lib` (Win32) e `EGL`/`GLESv2` (Android) | Sem scene graph moderno, sem render graph, sem instancing nem multi-pass FBO. | Alta: estender `RenderBackend` preservando o backend legado como fallback. | Alto se alterar semânticas de matrizes/blend usadas por `Zzz*` e `NewUI*`. | `CONFIRMADO` |
| 3 | **API Gráfica** | `Platform/RenderBackend.cpp`, `Platform/OpenGLESRenderBackend.cpp` | Comunicação com GPU | Windows: **OpenGL 1.1** fixed-function (`glBegin`, client arrays). Android: **EGL + OpenGL ES 2.0**. | Drivers OpenGL Win32 / GLES2 Android | Sem shaders programáveis no Windows; sem GLES3/FBO/MRT configurados ainda. | Alta: adicionar `OpenGLProgrammableRenderBackend` (GL 2.1/3.3 compat) via `wglGetProcAddress` (já usado em `ZzzOpenglUtil.cpp:843,893`). | Drivers antigos/VMs sem GL 2.1+; obrigatório manter fallback GL 1.1. | `CONFIRMADO` |
| 4 | **Versão Gráfica Exata** | `Main.vcxproj` (`opengl32.lib`, `glu32.lib`, `glprocs.lib`), `CMakeLists.txt` (`GLESv2`) | Contrato de versão de API | Win32 não solicita contexto Core/Compat moderno via `wglCreateContextAttribsARB` (`OpenGL` default). Android solicita EGL ES 2.0 (`GLESv2`). | `Utilities/Log/ErrorReport.cpp:245` loga `GL_VERSION` em runtime | Recursos de GL 3.0+/4.x e GLES 3.0 ainda não são consultados/ativados. | Média-Alta: sondar extensões e versão real via `glGetString(GL_VERSION)` e `wglGetProcAddress` no boot. | Crashes em GPUs integradas antigas se exigir versão sem checar extensão. | `CONFIRMADO` |
| 5 | **Sistema de Renderização** | `ZzzScene.cpp`, `ZzzOpenglUtil.cpp`, `Platform/RenderBackend.cpp` | Loop de frame, projeções e dispatch 2D/3D | `RenderScene` -> `MainScene` -> terreno, objetos, personagens, efeitos, `ShadowVolume`, `BeginBitmap()` orto e `NewUI`. | Globais `CameraFOV`, `WindowWidth`, `WindowHeight`, `g_fScreenRate_x/y` | Mistura chamadas diretas GL e chamadas via `RenderBackend`; muitos draw calls pequenos e trocas de estado. | Alta: inserir hooks de render pass (`PreWorld`, `PostOpaque`, `PostTransparent`, `PostProcess`, `PreUI`). | Quebra de ordem de transparência (overdraw/alpha sorting) ou Z-fighting. | `CONFIRMADO` |
| 6 | **Gerenciamento de Texturas** | `GlobalBitmap.{h,cpp}`, `ZzzTexture.{h,cpp}`, `Platform/TextureUploadCompat.h` | Carregamento, decodificação e cache em GPU | `.OZJ` (JPEG com header de 24 bytes duplicado) e `.OZT` (TGA com header). Upload via OpenGL `glTexImage2D`. | `jpeglib.lib` (Win32) / decoder portável, índices em `_TextureIndex.h` | **JPG/PNG puros falham** no `OpenJpeg`; sem suporte nativo a mipmaps avançados, compressão ASTC/BCn ou normal/roughness maps. | Média-Alta: `ResourceManager` opcional paralelo para texturas extras (HUD HD, LUT, máscaras emissivas/ruído). | Esgotamento de VRAM ou índices de textura colidindo com `_TextureIndex.h`. | `CONFIRMADO` |
| 7 | **Sistema de Modelos 3D** | `ZzzBMD.{h,cpp}`, `Platform/BmdLea256.{h,cpp}` | Leitura, geometria e skinning de `.bmd` | `MAX_BONES=200`, `MAX_MESH=50`. Skinning esquelético 100% em CPU (`TransformPosition`). Suporta BMD v15 (LEA-256 ECB). | `GlobalBitmap`, `RenderBackend`, flags `RENDER_CHROME*`, `RENDER_METAL`, `RENDER_BRIGHT`, `RENDER_WAVE` | Sem VBOs persistentes nem GPU skinning; flags de material são emulados de forma simples em CPU. | Média: manter leitura `.bmd` intacta e mapear flags `RENDER_*` para materiais em shader. | Alto se alterar layout binário ou `TransformPosition` (quebra armas/efeitos/wings anexados). | `CONFIRMADO` |
| 8 | **Sistema de Animações** | `ZzzBMD.cpp`, `ZzzCharacter.cpp`, `ZzzAI.cpp` (`CalcFPS`, `FPS_ANIMATION_FACTOR`) | Interpolação esquelética e temporização | Animações baseadas em `REFERENCE_FPS` (`25` FPS) escaladas por `FPS_ANIMATION_FACTOR`; `kMaxAnimSpeed = 300` (TASK-044/045). | `g_WorldTime`, `b->Actions[act].PlaySpeed` | Animações abaixo de 25 FPS sofrem clamp (`minf(..., 1.0f)`); acoplamento entre ação visual e timing de skill. | Média: suavizar apenas efeitos visuais secundários/partículas sem alterar `PlaySpeed` nem hit frames. | Dessincronia de ataque ou loop de animação (ex.: incidente RF TASK-082). | `CONFIRMADO` |
| 9 | **Sistema de Partículas** | `ZzzEffect.cpp`, `ZzzEffectParticle.cpp`, `ZzzEffectJoint.cpp`, `ZzzEffectFireLeave.cpp`, `ZzzEffectBlurSpark.cpp` | Efeitos de magia, ambiente, clima, rastros e folhas | Pools estáticos fixos: `MAX_PARTICLES=3000`, `MAX_EFFECTS=200`, `MAX_JOINTS=500`, `MAX_SPRITES=1000`, `MAX_LEAVES=200/400`, `MAX_BLURS=100`. | `GlobalBitmap`, `ZzzLodTerrain`, `FPS_ANIMATION_FACTOR` | Sem distance culling sistemático, sem budget por preset, sem ordenação de transparência dedicada nem instancing. | Alta: encapsular camada adicional `ParticleEngine` e aplicar budgets/culling sobre pools existentes. | Estouros de array estático ou queda severa de FPS em Castle Siege/eventos cheios. | `CONFIRMADO` |
| 10 | **Sistema de Iluminação** | `ZzzLodTerrain.{h,cpp}` (`PrimaryTerrainLight`, `AddTerrainLight`), `ZzzBMD.cpp` | Iluminação de terreno, personagens e luzes dinâmicas | Terreno 256×256 com mapa de luz RGB em CPU (`PrimaryTerrainLight`) somado por `AddTerrainLight()` (magias, tochas). Vertex lighting simples nos BMDs. | `TerrainLight`, `g_Luminosity`, `ZzzOpenglUtil` | Sem iluminação direcional per-pixel, sem normal maps, sem emissividade seletiva, sem bloom/tonemapping/HDR. | Alta: manter `AddTerrainLight` alimentando uma lista limitada de luzes locais passadas a shaders (`LightingEngine`). | Estouro de brilho (washout) ou contraste ruim em mapas escuros (Dungeon/Lost Tower). | `CONFIRMADO` |
| 11 | **Sistema de Câmera** | `ZzzOpenglUtil.cpp` (`CameraFOV=55`, `CameraViewNear=20`, `CameraViewFar=2000`), `CameraMove.{h,cpp}` | Projeção perspectiva, frustum e câmera de cenas | Câmera isométrica clássica (`CameraAngle[3]`), frustum 2D (`TestFrustrum2D`), sem suporte nativo avançado de far plane dinâmico por mapa. | `RenderBackend::PushPerspectiveScene`, `Widescreen` | `CameraViewFar=2000` corta horizonte em telas widescreen/ultrawide quando `fog` não suaviza o corte. | Alta: acoplar `FogStart`/`FogEnd` e distância adaptativa por preset (`ULTRA` maior) sem quebrar picking (`CreateScreenVector`). | Alterar `CameraFOV`/`Near`/`Far` descuidadamente pode afetar seleção de monstros/NPCs e frustum culling. | `CONFIRMADO` |
| 12 | **Sistema de Áudio** | `DSPlaySound.{h,cpp}`, `DSwaveIO.{h,cpp}`, `Platform/AudioAndroidStub.cpp` | SFX 2D/3D (`.wav`) e música de fundo (`.mp3`) | Win32: **DirectSound** (`dsound.lib`) para WAV + `wzAudio.lib` para MP3. Android: **stub no-op** (`AudioAndroidStub.cpp`). | `Main.vcxproj` (`dsound.lib`, `wzAudio.lib`) | Android está completamente sem som no build atual; Windows usa DirectSound legado sem mixer ambiental/crossfade moderno. | Média: no Windows usar canais DirectSound dedicados para ambiência; no Android integrar Oboe/OpenSL ES (fora do caminho crítico gráfico). | Bloqueio de thread no load de WAV ou incompatibilidade de codec MP3 no Android. | `CONFIRMADO` (Win32) / `PARCIALMENTE CONFIRMADO` (Android stub) |
| 13 | **Sistema de Interface** | 88 arquivos `NewUI*.cpp`, `NewUIManager`, `NewUISystem.{h,cpp}`, `UIControls.cpp` | HUD, inventário, lojas, social, eventos e modais | Canvas virtual fixo de `480px` de altura (`g_fScreenRate_y = height/480`) + largura variável `CWideScreen`. Renderização via texturas `Data\Interface\*.OZJ/.OZT` e `g_pRenderText`. | `Widescreen.{h,cpp}`, `_TextureIndex.h`, `GlobalBitmap` | Coordenadas pixel-fixas no canvas `640×480` histórico; tooltips sem comparação; Android exige overrides `#if defined(__ANDROID__)` (ex.: `MobilePreGameUi`, `MobileHudOverlay`). | Alta: criar `UIFramework` compartilhado (tokens *Obsidian & Antique Gold*, ancoragem por borda/centro, escala independente). | Regressão de hit-testing de clique/drag em inventário/baú ou quebra de telas `NewUI*` existentes. | `CONFIRMADO` |
| 14 | **Janelas, Menus e Pré-jogo** | `LoginWin`, `ServerSelWin`, `CharSelMainWin`, `CharMakeWin`, `SysMenuWin`, `MsgWin`, `NewUIWindowMenu`, `NewUIOptionWindow` | Telas fora de jogo e menus de sistema | Pré-jogo usa arquitetura `CWin` fora do `NewUI`. Android já possui redesign *Obsidian & Antique Gold* (`MobilePreGameUi.{h,cpp}`). Win32 possui `Win32AutoHelperUi.{h,cpp}` na mesma paleta. | `UIMng.cpp`, `ZzzScene.cpp`, `MobilePreferencesStore` | Visual inconsistente entre pré-jogo Android moderno, `Win32AutoHelperUi` e janelas clássicas Season 6. | Alta: unificar gradualmente pelo Design System `04-visual-design-system.md`. | Bloquear fluxo de login/criação de personagem (16 classes) ou fechamento de modais. | `CONFIRMADO` |
| 15 | **Gerenciamento de Memória** | Código legado `new`/`delete`, arrays estáticos globais, `SAFE_DELETE` | Alocação de entidades, meshes, texturas e efeitos | Estruturas globais pré-alocadas (`CharactersClient`, `Items`, `Particles`, `Joints`, `Effects`); `GlobalBitmap` gerencia ciclo de texturas. | CRT Win32 x86 (limite ~2–4 GB address space) e Bionic Android `arm64-v8a` | Win32 x86 tem teto apertado de memória virtual (~2 GB sem LAA); risco de vazamento ao recarregar recursos em troca de mapa/contexto EGL. | Média: `ResourceManager` com contadores/orçamentos de VRAM e caches LRU + zero alocação por frame em partículas/HUD. | OOM em Win32 x86 ou crash em `APP_CMD_TERM_WINDOW` no Android se texturas/FBOs não forem restaurados. | `CONFIRMADO` |
| 16 | **Carregamento de Mapas** | `MapManager.{h,cpp}`, `w_MapHeaders.h`, `ZzzLodTerrain.cpp`, `GM*.cpp` (26 arquivos) | Carga de terreno, objetos, texturas, música e regras visuais por mapa | `MapManager` + 26 classes/arquivos `GM*` (ex.: `GMAida`, `GMKarutan1`, `GM_Raklion`, `GMCrywolf1st`, `GMUnitedMarketPlace`). 81 definições no OpenMU / 50 warps em `docs/MAPS_AND_MOVES.md`. | `Terrain*.att`, `Terrain*.map`, `Data/World*/`, `Data/Object*/` | Lógica visual de cada mapa está espalhada em `if (World == WD_...)` dentro de vários `.cpp` monolíticos. | Alta: centralizar parâmetros atmosféricos/luz/clima em catálogo data-driven por `WorldActive` (`MapVisualProfile`). | Quebra de colisão (`TerrainWall`), portais ou telas de loading se alterar ordem de carga. | `CONFIRMADO` |
| 17 | **Gerenciamento de Recursos** | `Platform/GameAssetPath.{h,cpp}`, `GlobalBitmap.cpp`, `tools/patch-server.js` | Resolução de caminhos case-insensitive e atualização PC | Android resolve assets em `Data/` case-insensitive; PC lê `Data/` local atualizado pelo patcher HTTP (`8088`). | `client-crossplatform/android/app/src/main/assets/`, `I:\MuExemploComData\Data` | Assets de `Data/` somam ~1,27 GB (APK full). Não existe camada de override `Data/Remaster/` formalizada ainda. | Alta: criar resolução em camadas (`Data/Remaster/` -> fallback `Data/`) no `ResourceManager` sem tocar nos originais. | Duplicar assets sem controle inflamaria o APK Android além do aceitável. | `CONFIRMADO` |
| 18 | **Integração Cliente–Servidor** | `WSctlc.{h,cpp}`, `WSclient.{h,cpp}`, `Platform/ProtocolProfile.{h,cpp}`, `server-openmu/` | Comunicação TCP criptografada e autoritativa | TCP com `TCP_NODELAY` (TASK-219), `SimpleModulusPortable`, perfil `openmu_s6`. OpenMU envia `0xF3 0xE2` para HP real de monstros (`MonsterHealthBarStore`). | Portas `44405` (CS), `45901` (GS), `5080` (Admin) | Nenhum pacote carrega clima global/hora do dia do servidor nem duração real de buffs (`TASK-190`). | Baixa necessidade de mudança: o remaster visual é 99% client-side. | Nunca misturar efeitos visuais com envio/validação de pacotes de gameplay. | `CONFIRMADO` |
| 19 | **Sistema de Configuração** | `Platform/GameClientRuntimeConfig.{h,cpp}`, `MobilePreferencesStore.{h,cpp}`, `Win32AutoHelperConfig.h` | Persistência de resolução, modo janela, rede e preferências | PC: `client_runtime.ini` (presets `0..17`), `config.ini` (opções clássicas/login), `auto_helper.ini`. Android: `mobile_hud_prefs.ini` + `SharedPreferences`. | Launcher PC (`launcher-pc/client-settings/`) | Não há seção unificada de qualidade gráfica (`PERFORMANCE`/`HIGH`/`ULTRA`) nem controles de bloom/sombras/partículas/escala UI Win32. | Alta: adicionar seção `[Graphics]` retrocompatível em `client_runtime.ini` e chaves em `MobilePreferencesStore`. | Quebrar parser do launcher ou sobrescrever `ConnectServerHost` no patcher (evitar `client_runtime.ini` no manifesto). | `CONFIRMADO` |
| 20 | **Build e Distribuição** | `client-crossplatform/Main.vcxproj`, `CMakeLists.txt`, `tools/build-android-apk-safe.ps1`, `launcher-pc/` | Compilação adaptativa e entrega de releases | Win32: MSBuild `Global Release|Win32` (`Main.exe`). Android: Gradle + NDK `arm64-v8a` (`.apk` assinado v2). Releases manuais via `gh release` (GitHub Actions desabilitado na conta). | `I:\MuGlok-Dev\`, VS 2022 Build Tools, JDK 21, Android SDK/NDK | Qualquer novo `.cpp` precisa ser registrado manualmente em **ambos** `Main.vcxproj` e `CMakeLists.txt`. | Alta: manter novos módulos `Platform/Remaster/` compiláveis em MSVC e Clang C++17 com testes unitários offline em `test/`. | Esquecer arquivo em um dos build systems ou quebrar build upstream. | `CONFIRMADO` |

---

## 3. Sistemas Pesquisados e **NÃO IDENTIFICADOS** (ou Ausentes)

| Item | Situação Real | Classificação |
|---|---|---|
| **Shading programável (GLSL/HLSL) no Windows** | Não existe em `LegacyOpenGLRenderBackend`. Somente `OpenGLESRenderBackend` (Android) possui shaders. | `CONFIRMADO` (ausente no Win32) |
| **Framebuffers (FBO) / Post-Processing / Bloom** | Não há criação de FBO, render-to-texture, bloom, tonemapping ou color grading em nenhuma plataforma. | `CONFIRMADO` (ausente) |
| **Áudio real no Android** | `Platform/AudioAndroidStub.cpp` é apenas stub no-op. | `PARCIALMENTE CONFIRMADO` (stub existe; engine real ausente) |
| **Ranking Global Geral (além de Gens)** | Existe `NewUIGensRanking`; ranking global de nível/reset/guild dedicado não existe no cliente nativo. | `NÃO IDENTIFICADO` |
| **Banner Unificado de Notificação de Eventos** | Existem apenas janelas individuais (`BloodCastle`, `DevilSquare`, `ChaosCastle`, etc.). | `NÃO IDENTIFICADO` |
| **Clima / Ciclo Dia-Noite sincronizado pelo Servidor** | OpenMU não envia hora do dia/clima global no protocolo padrão S6. | `NÃO IDENTIFICADO` (client-side only no remaster) |

---

## 4. Resumo dos Principais Pontos de Alavancagem

1. **`platform::RenderBackend` já existe e funciona nas duas plataformas** — elimina a necessidade de reescrever o motor inteiro.
2. **A identidade *Obsidian & Antique Gold* já foi validada** em `MobilePreGameUi`, `MobileHudOverlay` e `Win32AutoHelperUi` — basta elevá-la a um Design System compartilhado.
3. **`ZzzEffectFireLeave.cpp` e `AddTerrainLight()` já existem** — servem como ponto de integração natural para atmosfera, clima e luzes dinâmicas.
4. **O OpenMU já suporta pacotes estendidos controlados** (ex.: `0xF3 0xE2` de HP de monstros) sem precisar quebrar compatibilidade com o protocolo Season 6.

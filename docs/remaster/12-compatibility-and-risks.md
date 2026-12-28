# 12 — Compatibilidade, Matriz de Riscos e Referências Técnicas

> **Regra fundamental:** Nenhuma melhoria visual ou de interface pode quebrar protocolos, saves, dados, regras de gameplay ou builds Windows/Android existentes.

---

## 1. Garantias de Compatibilidade (Seção 11)

| Domínio | Contrato Preservado | Mecanismo de Proteção |
|---|---|---|
| **Protocolo & Rede** | `openmu_s6`, pacotes `0xC1/0xC2/0xC3/0xC4`, `SimpleModulusPortable`, `0xF3 0xE2` | Nenhum módulo em `Platform/Remaster/` inclui headers de rede nem envia pacotes |
| **Autenticação & Login** | `LoginWin`, `ServerSelWin`, `CharSelMainWin`, `CharMakeWin` (16 classes) | Reaproveitamento integral dos fluxos atuais + `Lembrar login` intacto |
| **Movimentação & Colisão** | `PathFinding2`, `TerrainWall`, `MobileVirtualJoystick` | `MapVisualProfile` jamais altera `.att` ou `TerrainWall` |
| **Combate & Hitboxes** | `SkillManager`, `CheckSkillDelay`, `kMaxAnimSpeed=300`, `Attacking` | `CombatVfxBridge` é somente leitura (read-only hooks) |
| **Inventário, Trade & Baú** | `NewUIInventoryCtrl`, `SendRequestEquipmentItem`, drag Android `TASK-216` | Apenas camada visual/feedback; pacotes e validação intactos |
| **Guild, Party, Quests & Eventos** | Todas as janelas e fluxos `NewUI*` existentes | Migração janela a janela sob feature flag |
| **Persistência & Saves** | `client_runtime.ini` (presets `0..17`), `config.ini`, `auto_helper.ini`, `mobile_hud_prefs.ini` | Novas chaves em seção `[Graphics]` aditiva; chaves existentes preservadas |
| **Formatos de Arquivo** | `.bmd` (incl. v15 LEA-256), `.ozj`, `.ozt`, `.att`, `.map`, `.obj`, `.wav`, `.mp3` | Overrides opcionais em `Data/Remaster/` com fallback imediato para `Data/` |

---

## 2. Matriz de Riscos

| ID | Risco | Probabilidade | Impacto | Mitigação | Plano de Rollback |
|---|---|---|---|---|---|
| `R-01` | Drivers OpenGL antigos / VMs sem suporte a GL 2.1/FBO no Windows | Média | Alto | Sondar `GL_VERSION` + extensões via `wglGetProcAddress`; fallback automático para `LegacyOpenGLRenderBackend` | `RemasterEnabled=0` ou fallback silencioso automático |
| `R-02` | Crash / tela preta no Android após `APP_CMD_TERM_WINDOW` (perda de contexto EGL) | Média | Alto | Todos os shaders/VBOs/FBOs marcam `gpu_dirty` e são recriados de forma idempotente (complementando `AndroidEglWindow`) | Desativar `PostProcessing`/`ShadowMap` em resume com falha |
| `R-03` | Quebra de `NewUI*` hit-testing em resoluções ultrawide (`3440×1440`) ou 4K (`3840×2160`) | Média | Alto | `UiAnchorRect` testado com suíte unitária cobrindo `4:3`, `16:9`, `21:9` e `ZOOM UI` | Reverter janela específica para layout legado |
| `R-04` | Queda severa de FPS em multidões (Castle Siege / Lorencia praça) | Alta | Alto | `Crowd LOD Governor` automático + culling por distância + batching de partículas | Forçar preset `PERFORMANCE` via `client_runtime.ini` |
| `R-05` | Estouro de memória virtual em Win32 x86 (`~2 GB` sem LAA) | Baixa–Média | Alto | Budget VRAM/RAM rígido + LRU no `ResourceManager` + zero texturas 4K desnecessárias | `ResourceManager::EvictUnused()` + desligar overrides HD |
| `R-06` | Vazamento de memória/recursos GPU em trocas frequentes de mapa | Média | Médio | Ownership explícito RAII de handles GL + contador de recursos vivos em modo debug | Rebuild/cleanup total em `ChangeMap` |
| `R-07` | Regressão de transparência/Z-order por mistura de chamadas GL diretas (`ShadowVolume`, `ZzzBMD`) e `RenderBackend` | Alta | Médio | Isolar chamadas diretas GL em `EPIC 01` antes de ligar FBOs | Manter render direto no backbuffer em caso de falha |
| `R-08` | Incompatibilidade visual de cores em `RenderColorRadius` (`Alpha > 0` pinta branco sólido) | Baixa | Baixo | Padrão obrigatório: `SetCurrentColor` + `Alpha=0.0f` ou shader SDF no `UIFramework` | Testes visuais A/B |
| `R-09` | Excesso de brilho/bloom prejudicando leitura de drops, textos ou PvP | Média | Médio | Bloom sempre **antes** da UI, threshold alto (`0.85`), intensidade `≤ 0.28` e ACES tonemapping | Slider/toggle `BloomEnabled=0` em Options |
| `R-10` | Inflare tamanho do APK Android com novos assets HD | Média | Médio | Shaders/atlas compactos (`< 5 MB`); assets HD opcionais somente no PC ou pacote separado | Não embutir overrides HD no APK base |
| `R-11` | Race condition ao carregar texturas/áudio em background | Baixa | Alto | Manter upload OpenGL/EGL estritamente na thread gráfica (main thread); sem multithreading GL | Carregamento síncrono seguro |
| `R-12` | Esquecer arquivo `.cpp` novo em `Main.vcxproj` ou `CMakeLists.txt` | Média | Baixo | Checklist obrigatório de PR/commit + gate de build duplo (MSBuild + Android NDK) | Corrigir registro imediatamente |
| `R-13` | Violação de licença ao consultar projetos de referência ou adicionar áudio ambiental | Baixa | Alto | Proibido copiar código de projetos sem licença OSI limpa; áudio somente CC0/MIT ou próprio | Remover asset/trecho questionado |

---

## 3. Auditoria de Referências Técnicas (Seção 12)

| Referência | Link | Tecnologia | Técnicas Interessantes | Possibilidade de Aproveitamento | Limitações | Licença | Riscos de Integração |
|---|---|---|---|---|---|---|---|
| **MUnique/OpenMU** | https://github.com/MUnique/OpenMU | C# / .NET 10, EF Core, plugins, packet XML | Arquitetura autoritativa modular, geração tipada de pacotes, suporte a pacotes estendidos controlados | **Já integrado em `server-openmu/`**. Mantém zero impacto de protocolo; serve como fonte de eventos reais (ex.: `0xF3 0xE2`) | Foco exclusivo no servidor; não contém renderizador de cliente | **MIT** (clean-room) | Nenhum para o remaster (desde que lógica visual fique 100% no cliente) |
| **MuMain** (forks comunitários ex.: `Mutizens/MuMain`) | https://github.com/MuMain | C++, evolução de OpenGL legado para `IMuRenderer` / SDL GPU (Vulkan/Metal/D3D12), shaders, FSR 1 | Padrão de abstração de renderizador, GPU skinning, shader-based fog/bloom/upscaling FSR 1 (EASU/RCAS) | **Apenas referência conceitual** — já temos `platform::RenderBackend` próprio | Não é drop-in; migrar para SDL GPU inteiro exigiria refatoração massiva de `Main.vcxproj` e Android NDK | **Zona cinzenta** no core cliente (sem licença OSI padrão no root); utilitários como FSR são **MIT** | **Alto se copiar código.** Implementar camada limpa própria em `Platform/Remaster/` |
| **OpenGL 2.1/3.3 Compat & GLES 2.0 Spec** | Padrões Khronos | GLSL / GLSL ES 1.00, FBOs, VBOs dinâmicos, PCF Shadow Maps | Pipelines portáveis entre desktop e mobile sem reescrever o motor inteiro | **Direta** — já usado parcialmente no `OpenGLESRenderBackend.cpp` | Sem compute shaders nem SSBOs em GLES 2.0 (não necessários para nosso escopo) | Aberta (Khronos) | Baixo se mantiver fallback automático para GL 1.1 |
| **Google Oboe** *(opcional, EPIC 18)* | https://github.com/google/oboe | C++ Android low-latency audio (AAudio + OpenSL ES fallback) | Substituir `AudioAndroidStub.cpp` por áudio real em `arm64-v8a` | Alta (somente se aprovado o `EPIC 18`) | Requer biblioteca externa no CMake + teste de codecs/MP3 | **Apache 2.0** | Baixo se isolado atrás da interface `DSPlaySound.h` |
| **Técnicas de UI Escalável (9-slice + SDF Rounded Rect)** | Conceito padrão de game UI | Fragment shader SDF 2D ou quads 9-slice | Cantos arredondados nítidos em `720p` até `4K` sem inflar texturas | **Direta** no `UIFramework` | SDF exige shader; fallback usa `RenderColor`/9-slice `.OZT` | Conceito livre | Muito baixo |
| **Particle Pooling / Free-list & Crowd LOD** | Conceito padrão MMORPG | Pool fixo O(1), frustum culling, batching additive | Estabilidade em Castle Siege / eventos lotados | **Direta** no `ParticleEngine` e `PerformanceManager` | Nenhum | Conceito livre | Muito baixo |

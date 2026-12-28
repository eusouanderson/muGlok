# 05 — Arquitetura Técnica Enxuta: MU Season 6 Enhanced

> **Revisão de Escopo:** Substitui a proposta anterior de 11 engines/multi-pass FBO por **4 módulos internos leves** em `client-crossplatform/source/Platform/Enhanced/`, construídos diretamente sobre o **`platform::RenderBackend`** já existente.  
> **Garantia de hardware:** Funciona **100%** no `LegacyOpenGLRenderBackend` (Windows OpenGL 1.1) e no `OpenGLESRenderBackend` (Android GLES 2.0) — **zero GPU dedicada exigida, zero FBO, zero novo backend, zero dependências externas**.

---

## 1. Estrutura de Diretórios (Enxuta)

```text
client-crossplatform/source/Platform/Enhanced/
├── EnhancedConfig.h / .cpp        # Opções ON/OFF, qualidade, persistência local (INI / SharedPreferences)
├── EnhancedUiStyle.h / .cpp       # Tokens Obsidian & Antique Gold + helpers de barras/cards/botões/tooltips + Classic/Modern
├── EnhancedAtmosphere.h / .cpp    # Neblina simples (RenderBackend fog) + billboards fumaça/poeira/luzinhas sobre ZzzEffect*
└── EnhancedEquipmentFx.h / .cpp   # Refinamento de brilho/cor/faíscas de armas, armaduras e asas sobre ZzzBMD/ZzzEffect*
```

Testes unitários offline (sem OpenGL, sem Win32, sem rede) em:
```text
client-crossplatform/test/enhanced/
├── EnhancedConfigTests.cpp
├── EnhancedUiStyleTests.cpp
├── EnhancedAtmosphereTests.cpp
└── EnhancedEquipmentFxTests.cpp
```

---

## 2. Diagrama de Arquitetura (Reaproveitamento Total)

```mermaid
flowchart TD
    Config["EnhancedConfig<br/>(Remaster, HUD, Fog, Smoke, Particles, Glow)"]

    subgraph Modules["Módulos Leves — source/Platform/Enhanced/"]
        Ui["EnhancedUiStyle<br/>(Obsidian & Antique Gold)"]
        Atm["EnhancedAtmosphere<br/>(Neblina + Billboards + Luzinhas)"]
        Eq["EnhancedEquipmentFx<br/>(Brilho Armas / Armaduras / Asas)"]
    end

    subgraph Existing["Arquitetura Existente (Preservada)"]
        UI["NewUI* (MainFrame / Inventory / Tooltips / Windows)"]
        FX["ZzzEffectParticle + ZzzEffectFireLeave"]
        BMD["ZzzBMD (RENDER_CHROME* / METAL / BRIGHT)"]
        RB["platform::RenderBackend"]
        GL11["LegacyOpenGLRenderBackend (Win32 GL 1.1)"]
        GLES2["OpenGLESRenderBackend (Android GLES 2.0)"]
    end

    Config -->|if enabled| Ui
    Config -->|if enabled| Atm
    Config -->|if enabled| Eq

    Ui --> UI
    Atm --> FX
    Atm --> RB
    Eq --> BMD
    Eq --> FX

    UI --> RB
    FX --> RB
    BMD --> RB
    RB --> GL11
    RB --> GLES2
```

---

## 3. Regra de Custo Zero Quando Desativado

Todo módulo em `source/Platform/Enhanced/` obedece ao padrão de **lazy init + early-return**:

- Se `RemasterEnabled == false`:
  - **Não** aloca buffers extras.
  - **Não** carrega texturas adicionais.
  - **Não** executa lógica de atualização ou desenho por frame (apenas 1 leitura `bool` inline).
  - O cliente executa exatamente o caminho clássico original.
- Cada sub-recurso também possui guarda individual:
  - `HudStyle == Classic` → ignora `EnhancedUiStyle`.
  - `FogMode == OFF` → não altera parâmetros de `RenderBackend::SetFogEnabled` / `ConfigureLinearFogRange`.
  - `SmokeEnabled == false` → não emite billboards de fumaça.
  - `ParticlesQuality == OFF` → não emite poeira/luzinhas extras.
  - `EquipmentGlowEnabled == false` → mantém renderização original de `ZzzBMD`.

---

## 4. Detalhamento dos 4 Módulos do Escopo Inicial

| Módulo | Responsabilidade | O que Reaproveita | Fallback | Impacto Esperado |
|---|---|---|---|---|
| **`EnhancedConfig`** | Armazenar/carregar/salvar `RemasterEnabled`, `HudStyle`, `FogMode`, `SmokeEnabled`, `ParticlesQuality`, `EquipmentGlowEnabled`. | `GameClientRuntimeConfig` (`client_runtime.ini` `[Enhanced]`), `MobilePreferencesStore` (`mobile_hud_prefs.ini` + `SharedPreferences`). | Default seguro `OFF` (ou `Classic`) se INI corrompido. | CPU: 0 / RAM: < 1 KB |
| **`EnhancedUiStyle`** | Centralizar tokens *Obsidian & Antique Gold* e helpers leves para barras (HP/MP/AG/SD/XP), cards, botões, slots e tooltips. | `MobileHudStyle.h`, `MobilePreGameUi`, `Win32AutoHelperUi`, `g_pRenderText`, `RenderColorRadius` (sempre `Alpha=0.0f` após `SetCurrentColor`). | `HudStyle::Classic` mantém sprites e layout originais. | CPU: Baixo / GPU: Baixo / RAM: < 1 MB |
| **`EnhancedAtmosphere`** | Configurar neblina linear por mapa (inicialmente **Lorencia**) e emitir billboards suaves de fumaça, poeira ambiental e pequenas partículas de luz com limite baixo. | `RenderBackend::ConfigureLinearFogRange`, `ZzzEffectFireLeave.cpp` (`MAX_LEAVES=200`), `ZzzEffectParticle.cpp` (`MAX_PARTICLES=3000`). | `FogMode::OFF`, `SmokeEnabled=false`, `ParticlesQuality::OFF`. | CPU: Muito baixo / GPU: Baixo / RAM: < 2 MB |
| **`EnhancedEquipmentFx`** | Refinar intensidade/cor/faíscas de armas, armaduras e asas de acordo com nível (`+7..+15`) sem tocar nos arquivos `.bmd`. | Flags `RENDER_CHROME*`, `RENDER_METAL`, `RENDER_BRIGHT` em `ZzzBMD.cpp` e partículas/sparks já carregadas em `ZzzEffect*`. | `EquipmentGlowEnabled=false` mantém renderização original. | CPU: Muito baixo / GPU: Baixo / RAM: < 1 MB |

> **Impacto no tamanho do APK Android:** próximo de **`0 MB`** (reaproveita texturas já presentes em `Data/` — nenhum pacote HD externo adicionado).

---

## 5. Separação: Arquitetura Futura vs. Adiada

| Componente | Classificação | Motivo |
|---|---|---|
| Expansão de `EnhancedAtmosphere` para outros mapas (Noria, Devias, Dungeon, Atlans...) | **Melhoria Futura** | Somente após validar piloto de **Lorencia (M5)**. |
| `UiAnchorRect` completo para ultrawide/4K e tooltips comparativos | **Melhoria Futura** | Mantém M1 pequeno e de baixo risco. |
| Pool free-list O(1) / batching dinâmico de partículas e UI | **Melhoria Futura** | Implementar apenas se o benchmark M5 mostrar necessidade real. |
| Áudio ambiental (PC) e áudio Android (Oboe) | **Melhoria Futura** | Desacoplado do escopo visual inicial. |
| Novo backend Win32 programável (`OpenGLProgrammableRenderBackend` GL 2.1/3.3+) | **Adiada** | Não é necessário para M1–M5 e adiciona risco de driver/compatibilidade. |
| `LightingEngine` per-pixel / PBR / normal & roughness maps | **Adiada** | Fora das restrições do Enhanced v1. |
| `ShadowEngine` avançado (Shadow Mapping PCF 1024/2048) | **Adiada** | Alto custo e complexidade desnecessários na v1. |
| `PostProcessing` (FBO Bloom multi-pass / LUT 3D / God Rays) | **Adiada** | Exige FBO e pesa em PCs de entrada e Android. |

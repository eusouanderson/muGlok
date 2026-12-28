# 00 — Visão Geral do Projeto: MU Season 6 Enhanced (Escopo Revisado)

> **Estado deste documento:** `PLANEJAMENTO REVISADO` (nenhuma implementação iniciada).  
> **Escopo:** Cliente cross-platform MuGlok (`client-crossplatform/` — **Windows `Main.exe`** e **Android `arm64-v8a`**) sobre servidor `MUnique/OpenMU` (`server-openmu/`, Season 6 Ep. 3).  
> **Objetivo:** Entregar a primeira versão **Enhanced** do MU Season 6 — modernização visual **leve, incremental, de baixo risco e fácil implementação**, aproveitando ao máximo a arquitetura existente (`platform::RenderBackend`, `ZzzOpenglUtil`, `ZzzEffectParticle`, `ZzzEffectFireLeave` e `ZzzBMD`), **sem** exigir hardware moderno nem criar um novo motor gráfico.

---

## 1. Separação Explícita de Escopo

| Camada | O que Entra |
|---|---|
| **Escopo Inicial (`Enhanced v1`: M0–M5)** | **M0** Baseline de desempenho (`Remaster=OFF`); **M2** Configurações locais (`Remaster ON/OFF`, `Fog`, `Smoke`, `Particles`, `Equipment Glow`, `HUD Classic/Modern`); **M1** HUD principal, barras (Vida/Mana/AG/XP/SD), inventário, tooltips, janelas e botões em **Obsidian & Antique Gold**; **M3** Atmosfera leve (neblina linear via `RenderBackend`, fumaça billboard, poeira ambiental e pequenas partículas de luz); **M4** Equipamentos (brilho de armas, efeitos de armaduras e asas com texturas/flags existentes); **M5** Piloto visual em **Lorencia** com comparativo antes/depois e métricas reais. |
| **Melhorias Futuras (`Enhanced v2+`, pós-Lorencia)** | Expansão de perfis ambientais leves para outros mapas (Noria, Devias, Dungeon, Atlans, Lost Tower, Tarkan, Icarus, etc.), tooltips comparativos avançados, barra de cooldown radial, migração das janelas secundárias restantes, batching 2D/partículas, `UiScale` avançado em ultrawide/4K e áudio ambiental opcional. |
| **Funcionalidades Adiadas / Fora do Escopo Inicial** | Novo motor gráfico, migração para Unity/Unreal/SDL GPU, novo backend Win32 com shaders obrigatórios (GL 3.3+), **PBR**, normal/roughness maps, **Shadow Mapping avançado** (PCF 1024/2048), **God Rays**, **Post-Processing pesado em FBO** (Bloom multi-pass / LUT 3D), dependências externas novas e pacotes de texturas HD pesados que inflem o APK. |

---

## 2. As 12 Restrições Obrigatórias do Escopo Inicial

1. Não criar um novo motor gráfico.
2. Não migrar para Unity ou Unreal.
3. Não implementar PBR.
4. Não implementar Shadow Mapping avançado.
5. Não implementar God Rays inicialmente.
6. Não adicionar dependências externas sem necessidade.
7. Não alterar gameplay.
8. Não alterar protocolos.
9. Não modificar servidor OpenMU.
10. Não comprometer Windows ou Android.
11. Não exigir GPU dedicada.
12. Não aumentar significativamente o tamanho do APK.

---

## 3. O Que Muda vs. O Que Permanece Intocado

| Camada | Permanece Intocado | Alterado na v1 Enhanced (Opcional via Flag) |
|---|---|---|
| **Motor & Renderizador** | `platform::RenderBackend` (`LegacyOpenGLRenderBackend` Win32 GL 1.1 e `OpenGLESRenderBackend` Android GLES 2.0) | Nenhum motor novo. Apenas uso limpo de `ConfigureLinearFogRange`, `DrawQuad*`, flags `RENDER_*` e partículas existentes. |
| **Rede & Servidor** | `WSclient`, `WSctlc`, `ProtocolProfile`, `server-openmu` | Nada alterado. |
| **Gameplay & Formatos** | Combate, hitboxes, pathfinding, inventário, `.bmd`, `.ozj`, `.ozt`, `.att`, `.map` | Nada alterado. |
| **UI / HUD** | Fluxos, atalhos, regras de clique/drag, `CNewUIManager` | Tema opcional **Obsidian & Antique Gold** (`HUD Classic/Modern`). |
| **Atmosfera & Efeitos** | `ZzzEffectFireLeave`, `ZzzEffectParticle`, `ZzzBMD` (quando flags `OFF`, zero processamento extra) | Neblina simples, fumaça billboard leve, poeira, luzinhas e refinamento de brilho de armas/armaduras/asas. |

---

## 4. Legenda de Classificação de Evidências

- **`CONFIRMADO`**: verificado diretamente em código-fonte, arquivo de build ou documentação atual do repositório.
- **`PARCIALMENTE CONFIRMADO`**: há indícios parciais no repositório, mas faltam detalhes de runtime ou cobertura completa.
- **`NÃO IDENTIFICADO`**: não foi encontrado no projeto atual; exige investigação adicional ou extensão futura.

---

## 5. Índice dos Documentos (`docs/remaster/`)

| # | Documento | Papel no Escopo Revisado |
|---|---|---|
| `00` | [00-project-overview.md](./00-project-overview.md) | **Ativo (Enhanced v1)** — Visão simplificada, 3 camadas de escopo e 12 restrições |
| `01` | [01-current-architecture.md](./01-current-architecture.md) | **Referência Auditada** — Mapeamento factual dos 20 sistemas atuais |
| `02` | [02-rendering-audit.md](./02-rendering-audit.md) | **Referência Auditada** — Detalhes de `RenderBackend`, Win32 GL 1.1 e Android GLES 2.0 |
| `03` | [03-hud-and-ui-audit.md](./03-hud-and-ui-audit.md) | **Ativo (M1)** — Inventário real das janelas `NewUI*`, pré-jogo e resoluções |
| `04` | [04-visual-design-system.md](./04-visual-design-system.md) | **Ativo (M1)** — Tokens *Obsidian & Antique Gold*, tipografia e componentes |
| `05` | [05-graphics-architecture.md](./05-graphics-architecture.md) | **Ativo (Enhanced v1)** — Arquitetura enxuta (`source/Platform/Enhanced/`, 4 módulos leves) |
| `06` | [06-atmosphere-and-particles.md](./06-atmosphere-and-particles.md) | **Referência (M3 parcial + Futuras)** — Partes de fog/billboards/poeira no M3; pool O(1)/atlas no futuro |
| `07` | [07-lighting-and-shadows.md](./07-lighting-and-shadows.md) | **Adiado / Futuro** — Catálogo técnico de referência (PBR, Shadow Map, Bloom, God Rays adiados) |
| `08` | [08-maps-remaster-plan.md](./08-maps-remaster-plan.md) | **M5 (Lorencia) + Futuro (demais 15 mapas)** |
| `09` | [09-combat-effects-plan.md](./09-combat-effects-plan.md) | **Referência Futura** — VFX avançados por categoria pós-piloto |
| `10` | [10-character-remaster-plan.md](./10-character-remaster-plan.md) | **M4 (brilho/armas/armaduras/asas) + Futuro (áudio/upgrades avançados)** |
| `11` | [11-performance-strategy.md](./11-performance-strategy.md) | **Ativo (M0 & M5)** — Baseline obrigatório (FPS, frame time, CPU, GPU, RAM, VRAM) |
| `12` | [12-compatibility-and-risks.md](./12-compatibility-and-risks.md) | **Referência Ativa** — Compatibilidade, matriz de riscos e referências (`OpenMU`, `MuMain`) |
| `13` | [13-testing-strategy.md](./13-testing-strategy.md) | **Referência Ativa** — Fluxos de QA e protocolo A/B |
| `14` | [14-roadmap.md](./14-roadmap.md) | **Ativo (Enhanced v1)** — Roadmap enxuto (6 EPICs: M0–M5) + Futuras + Adiadas |
| `15` | [15-task-backlog.md](./15-task-backlog.md) | **Ativo (Enhanced v1)** — Backlog de tarefas pequenas (`ENH-001`–`ENH-022`) |
| `16` | [16-decisions-and-assumptions.md](./16-decisions-and-assumptions.md) | **Ativo (Enhanced v1)** — ADRs revisados, premissas, questões abertas e aprovação |

> **Docs existentes preservados (não modificados):** [`../ARCHITECTURE.md`](../ARCHITECTURE.md), [`../BASELINE.md`](../BASELINE.md), [`../CLIENT_RESOLUTION.md`](../CLIENT_RESOLUTION.md), [`../MAPS_AND_MOVES.md`](../MAPS_AND_MOVES.md), [`../PROTOCOL_GATE_OPENMU.md`](../PROTOCOL_GATE_OPENMU.md), [`../SKILLS_16_CLASSES_MAP.md`](../SKILLS_16_CLASSES_MAP.md), [`../UI_DESIGN_START_KIT.md`](../UI_DESIGN_START_KIT.md).

# 14 — Roadmap Revisado: MU Season 6 Enhanced

> **Escopo enxuto:** 6 EPICs pequenos para entregar a primeira versão **Enhanced** (Baseline + M1–M5), sem criar novo motor gráfico e sem exigir GPU dedicada.  
> **Ordem lógica:** **M0 (Baseline)** → **M2 (Configurações)** → **M1 (HUD/UI)** → **M3 (Atmosfera)** → **M4 (Equipamentos)** → **M5 (Piloto Lorencia + A/B + Benchmark)**.  
> *(Implementar M2 antes de M1/M3/M4 garante que toda mudança visual já nasça com chave ON/OFF e rollback instantâneo.)*

---

## 1. Grafo de Dependências — Escopo Inicial (`Enhanced v1`)

```mermaid
flowchart TD
    E00["EPIC 00 — M0: Baseline de Desempenho<br/>(ENH-001..ENH-002)"]
    E01["EPIC 01 — M2: Configurações & Flags<br/>(ENH-003..ENH-006)"]
    E02["EPIC 02 — M1: HUD & Interface Obsidian/Gold<br/>(ENH-007..ENH-013)"]
    E03["EPIC 03 — M3: Atmosfera Leve<br/>(ENH-014..ENH-016)"]
    E04["EPIC 04 — M4: Equipamentos<br/>(ENH-017..ENH-019)"]
    E05["EPIC 05 — M5: Piloto Lorencia & Benchmark<br/>(ENH-020..ENH-022)"]

    E00 --> E01
    E01 --> E02
    E01 --> E03
    E01 --> E04
    E02 --> E05
    E03 --> E05
    E04 --> E05
```

---

## 2. Bloco 1 — Escopo Inicial (`Enhanced v1`: M0 a M5)

| EPIC | Marco | Nome | Tarefas | Resultado Verificável |
|---|---|---|---|---|
| **`EPIC 00`** | **M0** | Baseline de Desempenho | `ENH-001`–`ENH-002` | Tabela real de FPS, frame time, CPU, GPU, RAM e VRAM antes de qualquer mudança + overlay debug simples |
| **`EPIC 01`** | **M2** | Configurações & Feature Flags | `ENH-003`–`ENH-006` | `EnhancedConfig` (`Remaster`, `Fog`, `Smoke`, `Particles`, `Glow`, `HUD Classic/Modern`), persistência local e UI em `Options` (PC + Android) |
| **`EPIC 02`** | **M1** | HUD e Interface (*Obsidian & Antique Gold*) | `ENH-007`–`ENH-013` | Tokens/helpers `EnhancedUiStyle`, barras HP/MP/AG/SD/XP, inventário, tooltips, botões e janelas principais (`CharInfo`, `Baú`, `Trade`, `Options`) |
| **`EPIC 03`** | **M3** | Atmosfera Leve | `ENH-014`–`ENH-016` | Neblina simples via `RenderBackend`, fumaça billboard macia, poeira ambiental e pequenas partículas de luz reaproveitando `ZzzEffect*` |
| **`EPIC 04`** | **M4** | Equipamentos | `ENH-017`–`ENH-019` | Brilho refinado de armas, efeitos de armaduras e efeitos de asas reaproveitando `ZzzBMD` e texturas existentes |
| **`EPIC 05`** | **M5** | Piloto Visual: Lorencia | `ENH-020`–`ENH-022` | Calibração completa em Lorencia, screenshots A/B (antes/depois) e comparativo de métricas contra o baseline M0 |

---

## 3. Bloco 2 — Melhorias Futuras (`Enhanced v2+`, pós-aprovação do M5)

Itens **fora da v1**, candidatos naturais assim que o piloto de Lorencia for aprovado:

1. **Outros mapas com atmosfera leve:** Noria, Devias, Dungeon, Lost Tower, Atlans, Tarkan, Icarus, Aida, Kanturu, Crywolf, Valley of Loren, Arena, Elbeland, Event Square, Loren Market (catálogo em `08-maps-remaster-plan.md`).
2. **UI secundária & qualidade de vida:** tooltips comparativos (`+Def`/`-Dmg`), cooldown radial nos slots de skill, demais janelas secundárias (`Guild`, `Party`, `Quest`, `Master Tree`, `Events`), `UiScale` desktop em `3440×1440`/`4K`.
3. **Combate visual leve:** weapon trails aprimorados e hierarquia de números de dano (`09-combat-effects-plan.md`).
4. **Otimizações sob demanda:** batching de quads 2D/partículas, state caching e Crowd LOD Governor se o benchmark de Castle Siege exigir.
5. **Áudio opcional:** ambiência por mapa no Windows e áudio real Android via Oboe/OpenSL ES (`10-character-remaster-plan.md` §3).
6. **Seção gráfica no `launcher-pc`:** expor toggles de `client_runtime.ini` `[Enhanced]` também no launcher.

---

## 4. Bloco 3 — Funcionalidades Adiadas (Fora do Horizonte Curto)

| Funcionalidade | Motivo do Adiamento |
|---|---|
| Novo motor gráfico / migração para Unity, Unreal ou SDL GPU | Desnecessário; alto custo e risco de quebrar Windows/Android. |
| Novo backend Win32 com shaders obrigatórios (GL 2.1/3.3+) | O escopo inicial roda nativamente no `platform::RenderBackend` existente. |
| **PBR** (Physically Based Rendering) e normal/roughness maps | Exigiria pipeline de shaders e reautoria de texturas de milhares de assets. |
| **Shadow Mapping avançado** (PCF 1024/2048 em FBO) | Alto custo GPU e complexidade (shadow acne, shimmering). |
| **God Rays** (screen-space radial blur) | Exige FBO e GPU dedicada; baixo retorno vs. risco. |
| **Post-Processing pesado** (Bloom multi-pass / LUT 3D) | Exige FBOs e impacta PCs de entrada e Android. |
| Pacote de texturas HD 2K/4K | Aumentaria muito RAM/VRAM e o tamanho do APK. |

---

## 5. Sequência Recomendada de Início (Quando Aprovado)

1. **`ENH-001` + `ENH-002`** (medir baseline real em Lorencia — `Remaster=OFF`).
2. **`ENH-003` → `ENH-006`** (criar `EnhancedConfig` + toggles em `Options`, validando zero custo quando desligado).
3. **`ENH-007` → `ENH-009`** (tokens `EnhancedUiStyle` + HUD principal HP/MP/AG/SD/XP + Inventário/Tooltips).
4. **`ENH-014` → `ENH-016`** (neblina simples + fumaça billboard + poeira/luzinhas).
5. **`ENH-017` → `ENH-019`** (brilho de armas, armaduras e asas).
6. **`ENH-020` → `ENH-022`** (piloto **Lorencia**, comparativo visual antes/depois e relatório de métricas vs. M0).

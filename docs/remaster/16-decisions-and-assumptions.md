# 16 — Decisões Arquiteturais (ADRs), Premissas e Questões Abertas (Revisado — Enhanced)

> **Revisão de Escopo:** Os ADRs abaixo substituem a abordagem pesada anterior pelo escopo **MU Season 6 Enhanced** — leve, incremental, compatível com hardware de entrada e construído sobre o `platform::RenderBackend` existente.

---

## 1. Architecture Decision Records (ADRs Revisados)

### ADR-001 — Reaproveitar `platform::RenderBackend` sem criar novo motor gráfico
- **Status:** `PROPOSTO` (aguardando aprovação)
- **Decisão:** Implementar apenas **4 módulos leves** internos em `client-crossplatform/source/Platform/Enhanced/` (`EnhancedConfig`, `EnhancedUiStyle`, `EnhancedAtmosphere`, `EnhancedEquipmentFx`), rodando diretamente sobre `LegacyOpenGLRenderBackend` (Win32 GL 1.1) e `OpenGLESRenderBackend` (Android GLES 2.0).
- **Justificativa:** Menor risco, implementação rápida, zero migração para Unity/Unreal/SDL GPU e suporte total a PCs sem GPU dedicada.

### ADR-002 — Sem PBR, Shadow Mapping avançado, God Rays ou FBO no escopo inicial
- **Status:** `PROPOSTO` (aguardando aprovação)
- **Decisão:** Adiar formalmente novo backend Win32 GL 3.3+, PBR, Shadow Mapping PCF, God Rays e Post-Processing pesado (Bloom/LUT) para além do Enhanced v1.
- **Justificativa:** Esses recursos exigem FBOs/shaders modernos e aumentam muito o risco de compatibilidade e queda de FPS em máquinas modestas e Android.

### ADR-003 — Identidade Visual Oficial *Obsidian & Antique Gold* com modo `Classic / Modern`
- **Status:** `PROPOSTO` (aguardando aprovação)
- **Decisão:** Adotar a paleta *Obsidian & Antique Gold* (já validada no pré-jogo Android e no `Win32AutoHelperUi`) para o modo `HudStyle::Modern`, preservando o modo `HudStyle::Classic` intacto.
- **Justificativa:** Entrega modernização visível com opção de voltar ao clássico instantaneamente.

### ADR-004 — Módulos desativados têm inicialização e custo zero
- **Status:** `PROPOSTO` (aguardando aprovação)
- **Decisão:** Todas as 6 opções (`RemasterEnabled`, `HudStyle`, `FogMode`, `SmokeEnabled`, `ParticlesQuality`, `EquipmentGlowEnabled`) usam lazy init e early-return. Se desligadas, não alocam buffers nem processam por frame.
- **Justificativa:** Permite uso seguro em qualquer hardware, testes A/B limpos e rollback instantâneo.

### ADR-005 — Baseline de desempenho obrigatório ANTES da implementação (`M0`)
- **Status:** `PROPOSTO` (aguardando aprovação)
- **Decisão:** Registrar FPS, frame time, CPU, GPU, RAM e VRAM do cliente original em `11-performance-strategy.md` antes de implementar M1–M4, e re-medir ao final do piloto de Lorencia (`M5`).
- **Justificativa:** Evita regressões silenciosas e comprova numericamente que o Enhanced v1 continua leve.

### ADR-006 — Zero dependências externas novas e impacto mínimo no APK
- **Status:** `PROPOSTO` (aguardando aprovação)
- **Decisão:** Não adicionar bibliotecas externas nem pacotes pesados de texturas HD no escopo inicial. Reaproveitar texturas de fumaça/glow/partículas já presentes em `Data/`.
- **Justificativa:** Mantém build simples (MSVC + NDK) e APK com variação `< 2 MB`.

### ADR-007 — Piloto focado em Lorencia (`M5`) antes de expandir para outros mapas
- **Status:** `PROPOSTO` (aguardando aprovação)
- **Decisão:** Validar HUD + Config + Neblina + Fumaça + Poeira + Luzinhas + Brilho de Equipamentos primeiro em **Lorencia (`WD_0LORENCIA`)**. Demais mapas ficam em **Melhorias Futuras**.
- **Justificativa:** Ciclos curtos de feedback visual e de desempenho com baixo risco.

### ADR-008 — Referências técnicas (`OpenMU` MIT, `MuMain` conceitual)
- **Status:** `PROPOSTO` (aguardando aprovação)
- **Decisão:** Manter `server-openmu` (MIT) sem alterações de protocolo. Não copiar código do `MuMain` (zona cinzenta de licença no core); usá-lo apenas como inspiração conceitual.
- **Justificativa:** Segurança jurídica e isolamento total de rede/gameplay.

---

## 2. Separação Final: Escopo Inicial × Melhorias Futuras × Adiadas

| Faixa | Resumo |
|---|---|
| **Escopo Inicial (`Enhanced v1`: M0–M5)** | Baseline (M0) · Configurações locais ON/OFF e qualidades (M2) · HUD/Barras/Inventário/Tooltips/Janelas/Botões *Obsidian & Antique Gold* com `Classic/Modern` (M1) · Neblina linear + fumaça billboard + poeira + pequenas partículas de luz (M3) · Brilho de armas, armaduras e asas com texturas/flags existentes (M4) · Piloto Lorencia + A/B + Benchmark (M5). |
| **Melhorias Futuras (`Enhanced v2+`)** | Outros mapas leves (Noria, Devias, Dungeon, Atlans, etc.), tooltips comparativos, cooldown radial, demais janelas `NewUI*`, batching 2D/partículas, `UiScale` ultrawide/4K, seção `[Enhanced]` no launcher PC e áudio opcional. |
| **Funcionalidades Adiadas** | Novo motor gráfico, Unity/Unreal/SDL GPU, backend GL 3.3+, PBR, Shadow Mapping avançado, God Rays, Post-Processing FBO (Bloom multi-pass / LUT 3D) e texturas HD pesadas. |

---

## 3. Premissas Explícitas

1. **P-01:** Zero alteração de gameplay, hitboxes, alcance, dano, movimentação ou protocolos (`server-openmu` intocado).
2. **P-02:** Compatibilidade mantida com Windows (`Main.exe`, incluindo vídeo integrado) e Android (`arm64-v8a`).
3. **P-03:** Formatos originais `.bmd`, `.ozj`, `.ozt`, `.att`, `.map` e `.obj` em `Data/` permanecem inalterados.
4. **P-04:** As 16 classes ativas (`MUGLOK_ACTIVE_CLASS_COUNT=16`) e a tabela de resoluções `0..17` permanecem intactas.
5. **P-05:** Nenhum código de produção será alterado até aprovação explícita do usuário.

---

## 4. Questões Abertas (Para Validação Antes de `ENH-001`)

| ID | Questão | Status | Impacto |
|---|---|---|---|
| `Q-01` | Quais máquinas exatas serão usadas para medir o **PC de entrada** e o **PC intermediário** no baseline M0? | `ABERTA` | Define a tabela real de `11-performance-strategy.md`. |
| `Q-02` | Qual deve ser o valor padrão inicial de `SmokeEnabled` e `ParticlesQuality` no **Android** (`OFF`/`Low` vs. `ON`/`Medium`)? | `ABERTA` | Recomendação: `SmokeEnabled=OFF` e `ParticlesQuality=Low` no Android para poupar bateria/fillrate. |
| `Q-03` | Na janela `Options` (Windows e Android), prefere adicionar uma aba **`Visual`** ou um botão/seção expansível **`Enhanced`**? | `ABERTA` | Recomendação: aba `Clássico | Visual` para manter `Options` enxuta e legível. |
| `Q-04` | Quando concluirmos `ENH-022` (Lorencia), qual deve ser o próximo mapa na fila de *Melhorias Futuras*? | `ABERTA` | Sugestão: Noria → Devias → Dungeon → Atlans. |

---

## 5. Checklist de Aprovação Explícita

Para liberar o início da implementação (`ENH-001` — Baseline M0), confirme:
- [ ] Aprova o escopo enxuto **MU Season 6 Enhanced (M0–M5)** e a separação de *Melhorias Futuras* / *Funcionalidades Adiadas*?
- [ ] Aprova os **4 módulos leves** em `source/Platform/Enhanced/` (`ADR-001`–`ADR-008`) sobre `platform::RenderBackend`?
- [ ] Confirma as respostas rápidas para `Q-01`, `Q-02` e `Q-03` (ou aceita as recomendações acima)?
- [ ] Autoriza iniciar **apenas** a medição de baseline (`M0`) e as tarefas `M2` (`ENH-003`–`ENH-006`) como primeiro passo?

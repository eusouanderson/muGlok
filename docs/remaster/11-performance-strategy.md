# 11 — Estratégia de Desempenho e Baseline (MU Season 6 Enhanced)

> **Regra de ouro (M0 → M5):** Nenhum efeito visual entra sem **baseline medido antes** e **comparativo depois** nas mesmas condições de câmera, mapa e resolução.

---

## 1. Protocolo Obrigatório de Baseline (M0 — ANTES de Implementar)

Antes de escrever qualquer código de M1–M4, registrar o estado original (`RemasterEnabled=OFF`, código atual) em uma tabela preenchida com dados reais:

### 1.1 Cenários de Teste
1. **Cenário A — Lorencia Praça (parado):** centro da vila (`~130, 125`), câmera padrão.
2. **Cenário B — Lorencia Movimento/Combate (fora da cidade):** saindo pelo portão com monstros e skills ativas.
3. **Cenário C — Inventário/Janelas abertas:** painel de inventário + tooltip + opções.

### 1.2 Perfis de Hardware Alvo
- **PC de Entrada** (ex.: vídeo integrado Intel HD / notebook modesto, `1280×720` ou `1366×768`).
- **PC Intermediário** (ex.: desktop atual de testes, `1920×1080` e/ou `3440×1440`).
- **Android** (emulador / dispositivo físico `arm64-v8a`).

### 1.3 Métricas Obrigatórias (Template de Registro M0 vs. M5)

| Cenário / Máquina | Versão | FPS Médio | FPS 1% Low | Frame Time (ms avg / p95) | CPU (%) | GPU (%) | RAM (MB) | VRAM (MB) | Observações |
|---|---|---|---|---|---|---|---|---|---|
| A — Lorencia Praça (PC Entrada) | Baseline | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `Remaster=OFF` |
| A — Lorencia Praça (PC Interm.) | Baseline | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `Remaster=OFF` |
| B — Lorencia Combate (PC Interm.) | Baseline | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `Remaster=OFF` |
| C — Inventário/UI (PC Interm.) | Baseline | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `Remaster=OFF` |
| A — Lorencia Praça (Android) | Baseline | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `Remaster=OFF` |
| *(Repetir linhas acima após M5)* | Enhanced v1 | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | `_medir_` | Delta vs Baseline |

> **Como medir sem adicionar dependências externas:**
> - **FPS / Frame Time:** contador leve já existente em `ZzzAI.cpp` (`CalcFPS`, `FPS_AVG`) + log/overlay simples em `ENH-002` (média e p95).
> - **CPU / GPU / RAM / VRAM:** Gerenciador de Tarefas / Monitor de Recursos do Windows (PC) e `adb shell dumpsys meminfo` / Android Studio Profiler (Android).

---

## 2. Orçamento Estrito do Escopo Inicial (Enhanced v1)

Para rodar liso em computadores de entrada **sem GPU dedicada** e em Android:

| Métrica | Meta Delta (`Enhanced v1` vs. `Baseline`) | Ação se Ultrapassar |
|---|---|---|
| **FPS (com `RemasterEnabled=OFF`)** | **`0%` de diferença** (early-return absoluto) | Bloquear merge |
| **FPS (com `Enhanced` completo em Lorencia)** | Queda **`≤ 5%`** (meta ideal: neutro) | Reduzir contagem de billboards/partículas |
| **Frame Time (p95)** | Aumento **`≤ 1.0 ms`** (PC) / **`≤ 2.0 ms`** (Android) | Cortar poeira/fumaça secundária |
| **CPU (%)** | Aumento **`≤ 3%`** | Reduzir taxa de spawn ambiental |
| **GPU (%)** | Aumento **`≤ 8%`** (sem FBO/PBR) | Reduzir tamanho/overdraw de billboards |
| **RAM adicional** | **`≤ 15 MB`** | Não alocar caches grandes nem texturas extras |
| **VRAM adicional** | **`≤ 8 MB`** | Reaproveitar texturas já existentes em `Data/` |
| **Tamanho do APK Android** | Aumento **`< 2 MB`** | Proibido adicionar pacotes HD no escopo inicial |

---

## 3. Controles de Qualidade Disponíveis ao Jogador (M2)

Em vez de 3 presets pesados de renderizador com FBO/ShadowMap, o Enhanced v1 expõe **controles diretos e compreensíveis**:

| Opção | Valores | Padrão Inicial | Impacto de Performance |
|---|---|---|---|
| `RemasterEnabled` | `OFF` / `ON` | `ON` *(após M5; `OFF` durante dev)* | Chave mestra (zero custo quando `OFF`) |
| `HudStyle` | `Classic` / `Modern` | `Modern` | Negligenciável |
| `FogMode` | `OFF` / `Simple` / `Enhanced` | `Simple` | Negligenciável (hardware linear fog) |
| `SmokeEnabled` | `OFF` / `ON` | `ON` (PC) / `OFF` (Android fraco) | Baixo (poucos billboards macios) |
| `ParticlesQuality` | `OFF` / `Low` / `Medium` / `High` | `Medium` (PC) / `Low` (Android) | Baixo–Moderado (teto fixo baixo) |
| `EquipmentGlowEnabled` | `OFF` / `ON` | `ON` | Negligenciável (reaproveita `ZzzBMD`) |

### Tetos Leves de Partículas Extras (Lorencia v1)
- `OFF`: `0` partículas extras.
- `Low`: até `20` poeira/luzinhas + até `8` fumaças billboard.
- `Medium`: até `45` poeira/luzinhas + até `16` fumaças billboard.
- `High`: até `80` poeira/luzinhas + até `24` fumaças billboard.

> **Nota sobre limites legados (`CONFIRMADO`):** `MAX_PARTICLES=3000` e `MAX_LEAVES=200/400` nunca são ultrapassados — as partículas extras cedem espaço automaticamente se o pool legado estiver `> 80%` ocupado (ex.: combate intenso).

---

## 4. Itens de Otimização Futuros / Adiados
- **Melhoria Futura:** Batching de quads 2D/partículas, state cache em `RenderBackend`, Crowd LOD Governor completo para Castle Siege.
- **Adiada:** Budgets de FBO Bloom, Shadow Maps `1024`/`2048` e God Rays (ver `07-lighting-and-shadows.md`).

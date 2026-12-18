# MASTERIES SYSTEM — Árvore de Maestria (planejamento completo)

> **Natureza:** documento de planejamento (missão 2026-12-18). Nenhuma implementação autorizada por este documento.
> Tasks de execução em `PROJECT_MEMORY/BACKLOG.md` (TASK-108–156, por EPIC). Este arquivo reúne os DOC 01–10 pedidos na missão.
> Decisões marcadas **[APROVAÇÃO]** precisam de decisão explícita do utilizador antes da implementação correspondente.

---

## DOC 01 — Especificação do produto

**Nome no jogo:** Árvore de Maestria · **Sistema:** MASTERIES SYSTEM
**Promessa:** *"Desperte conhecimentos ancestrais, desenvolva seu personagem e desbloqueie poderes que irão transformar sua jornada pelo continente de MU."*

Camada de progressão **adicional e permanente** sobre a tradicional (nível, resets, Master Level, equipamentos, skills, eventos, farm):
desbloqueios permanentes organizados em **6 especializações** com ramificações, dependências e nós lendários. Objetivos de longo prazo para
iniciantes e veteranos; **nunca** substituir o balanceamento base — bônus são incrementais, com tetos por habilidade e globais, autoridade total do servidor.

Fora do escopo para sempre: bônus decididos pelo cliente, recompensa duplicável, vantagem PvP vinda de economia/farm,
interface que descaracterize a identidade MU.

## DOC 02 — Arquitetura técnica (proposta + evidências do projeto real)

### Investigado e confirmado (evidências)
- **Cliente:** C++ (fork RoxGaming 5.2 adaptado), janelas **NewUI** (`client-crossplatform/source/NewUI*.cpp`, 88 arquivos; `NewUIManager` registra/abre/fecha/atualiza; render por slots de textura em `_TextureIndex.h`), fontes legadas (`CreateFont.cpp`, `CGFxFontConfigParser`), texturas `.OZJ/.OZT` (`GlobalBitmap.cpp`), canvas virtual 480h (`docs/CLIENT_RESOLUTION.md`, skill `mu-multiplatform-project`).
- **Servidor:** OpenMU (C#/.NET), lógica server-authoritative em `server-openmu/src/GameLogic`; atributos/bônus via **AttributeSystem** (`Stats.*` + `AttributeRelationship`s configurados na inicialização — regra do projeto em `server-openmu/docs/CODING_RULES.md` §3); drop por `IDropGenerator`/`DefaultDropGenerator.cs`; persistência EF Core sobre a entidade `Character` (`src/DataModel/Entities/Character.cs`) + migrations (não executar migration sem task aprovada);
  demo atual roda em memória via initializers (mastery em demo exige initializer espelho p/ testes — mesma limitação das contas `eusou`/`herois`).
- **Protocolo:** cliente e servidor são **nossos** (fork + OpenMU), perfis S6 já validados (login→jogo, warps, comércio). Pacote novo é viável **nos dois lados**, mas exige desenho de compatibilidade e testes E2E (gate de protocolo do AGENTS.md).

### A confirmar na EPIC 01 (pendências explícitas — TASK-108/109)
Fórmula exata de dano/defesa/regen no servidor; ponto exato de cálculo/seleção de drop (por mapa/monstro/evento); limites de tamanho dos pacotes S6 reutilizáveis; se `Master Level` 200 atual limita a nova camada; como `LevelUpPoint`/pontos são persistidos hoje (para espelhar o padrão).

### Arquitetura proposta (alinhada ao existente, sem reescrita)
1. **Servidor (núcleo):** novo plug-in/módulo de GameLogic `Masteries` — dono único das regras: catálogo de nós (configuração na inicialização, como skills/orbs atuais), saldo de Essência, validações, aplicação de bônus e auditoria.
2. **Bônus por AttributeSystem:** cada nó desbloqueado vira `AttributeRelationship`/modificador temporário recalculado no login e a cada desbloqueio/respec — **nunca** somar direto no atributo base persistido (rollback = remover o nó).
3. **Drop:** modificadores aplicados **dentro** do `DefaultDropGenerator` (e geradores de evento correlatos) como multiplicador/chance adicional calculados a partir dos nós ativos, com teto duro configurável por tabela de joia; chances base intactas.
4. **Persistência:** entidades dedicadas por personagem (DOC 06) via migration planejada; saldo de Essência **não** é item de inventário **[APROVAÇÃO D1]** (evita dupe/venda/mercado).
5. **Protocolo:** par de mensagens novo dedicado (DOC 06/EPIC 07) com validação server-side total; cliente apenas exibe/pede.
6. **Cliente:** uma janela NewUI (`NewUIMasteryWindow`) registrada no `NewUIManager`, seguindo o padrão das demais (Render + mouse/teclado), arte em slots próprios (DOC 04).

## DOC 03 — Game Design (especializações, nós, custos, limites)

Seis árvores; cada nó: `ID único · nome · especialização · descrição · ícone · categoria · nível máximo · custo/nível · requisitos · dependências · tipo de bônus · valor/nível · condições (PvE/PvP/boss/evento) · regra de acumulação · estado`. Grafo com nós iniciais → básicos → intermediários → especializados → **lendários** (exigem investimento mínimo na própria árvore). Tipos previstos: **passivo**, **progressivo** (multi-nível), **especializado**, **de desafio** (objetivo cumprível), **lendário**; **ativo** fica fora da v1 **[APROVAÇÃO D2]** (custo/benefício e risco de hotkey/cooldown).

| Árvore | Foco | Nós propostos (v1) | Aplicação |
|---|---|---|---|
| **Fortuna** | economia/farm | Lucky Hunter I/II · Jewel Seeker I/II (+ por joia: Bless/Soul/Chaos/Life/Creation) · Blessing/Soul/Chaos/Creation/Life Hunter · Golden Touch · Treasure Hunter · Ancient Fortune · Jewel Master · Wealth Blessing | drop/joias/zen — **zero efeito em combate** |
| **Destruição** | ataque PvE | Brutal Force · Critical Instinct · Excellent Mastery · Berserker · Monster Slayer · Boss Executioner · Deadly Precision | dano/crítico/excelente/velocidade **PvE**; PvP desligado por padrão **[APROVAÇÃO D3]** |
| **Resistência** | defesa | Vitality I/II · Iron Skin · Shield Mastery · Ancient Protection · Regeneration · Last Stand | HP/defesa/SD/regen/redução **limitada** |
| **Arcana** | magia | Mana Flow · Arcane Power · Energy Mastery · Mana Regeneration · Skill Efficiency · Magical Precision | MP/dano mágico/regen/custo de skill, avaliado por classe |
| **Ascensão** | progressão | Experience Hunter · Fast Learner · Master of Training · Reset Knowledge · Evolution · Ancient Wisdom | XP/bônus de mapa/atividade — teto baixo anti-inflação de XP |
| **Caçador** | monstros/eventos | Boss Hunter · Monster Knowledge · Event Champion · Golden Predator · Invasion Hunter · Ancient Slayer | dano/recompensa vs boss/golden/ancient/invasão — **não** vs jogadores |

**Custos (curva inicial proposta, a simular na TASK-153):** nível I=1, II=3, III=6, IV=10, V=15 Essências (5 níveis ≈ 35/skill).
**Limites globais propostos [APROVAÇÃO D4]:** teto de pontos investidos por árvore e teto global de pontos; lendário exige X pontos na árvore;
bônus percentuais com teto duro por sistema (ex.: drop adicional de joia ≤ +X% por tabela, XP ≤ +Y%). Requisitos combinados: nível mínimo,
resets mínimos (só nos nós avançados/lendários), pré-requisitos do grafo e desafios (ex.: abater N bosses) apenas nos nós de desafio.
**Reconfiguração:** Pedra de Reconfiguração — recomendação: consumível obtido por evento + custo em zen, confirmação dupla na UI,
cooldown curto, respec **da árvore inteira** ou **de um nó** conforme nível **[APROVAÇÃO D5]**.

## DOC 04 — UI/UX e identidade MU (design system)

**Direção:** dark fantasy medieval místico — nunca sci-fi/mobile/neon. Paleta inicial **[APROVAÇÃO D6 — ajustar com o utilizador/designer]**:

| Cor | HEX | Uso |
|---|---|---|
| Preto grafite | `#14161A` | fundos da janela |
| Pedra escura / marrom | `#2A2320` / `#3B2A20` | painéis/texturas |
| Bronze | `#8C6A3F` | bordas secundárias, separadores |
| Dourado envelhecido | `#C9A227` | molduras principais, títulos, foco |
| Azul arcano | `#3E7CB1` | árvore Arcana, energia |
| Verde | `#4C9A4C` | desbloqueado/disponível |
| Vermelho | `#B03A2E` | bloqueio/erro/requisito faltante |
| Roxo | `#7D4FA6` | raros e lendários |

**Janela principal:** cabeçalho MASTERIES SYSTEM · especialização selecionada · dados do personagem · saldo de Essência e pontos ·
área da árvore com nós conectados · painel de detalhes (nome, ícone ampliado, descrição, nível atual/máx, benefício atual/próximo,
custo, requisitos, dependências) · botão desbloquear (com confirmação de custo) · progresso da especialização ·
botão reconfiguração · fechar. **Navegação:** abas das 6 árvores + pan/zoom limitados e scroll compatíveis com o canvas 480h e mouse/teclado do cliente
(`docs/UI_DESIGN_START_KIT.md`). **Estados dos nós:** bloqueado, disponível, desbloqueado, maximizado, selecionado, sem requisitos, sem recursos —
ícone individual + moldura por raridade + brilho/hover/seleção + indicador de nível. Componentes do design system (botões primário/secundário/
bloqueado/confirmação/cancelar, tooltips, molduras, barras, abas, alertas, confirmações) especificados na TASK-114 antes de qualquer arte.

## DOC 05 — Catálogo de habilidades (SKILL TREE CATALOG)

Catálogo detalhado por nó (ficha §13 da missão: ID, nome, especialização, descrição, tipo, nível máx., custo/nível,
requisitos, dependências, benefício/nível, limite, aplicação PvE/PvP/boss/evento, impacto, complexidade) será produzido nas
**TASK-121/122** (8–12 nós por especialização, sem redundância). A lista de nomes/benefícios aprovada para a v1 é a da tabela do DOC 03;
valores numéricos finais dependem da simulação (TASK-153) e dos pontos de integração confirmados (TASK-109).

## DOC 06 — Dados e rede (especificação)

**Persistência (por personagem) — proposta, sem migration nesta etapa:**
- `CharacterMasterySkill`: `CharacterId` (FK), `MasterySkillId` (catálogo), `Level`, `UpdatedAtUtc` — chave única (personagem, skill).
- `CharacterMasteryState`: `CharacterId` (único), `AncestralEssence` (saldo), `TotalPointsSpent`, `LastRespecAtUtc`, `RowVersion`/concorrência otimista.
- `CharacterMasteryAudit`: `CharacterId`, `SkillId`, `Action` (unlock/evolve/respec/grant), `EssenceDelta`, `CreatedAtUtc` — trilha imutável.
- Índices: `(CharacterId, MasterySkillId)` único; `(CharacterId, CreatedAtUtc)` no audit. Backup/migração: seguir o padrão EF atual do projeto + plano de rollback por migration (TASK-126).

**Protocolo (proposta — EPIC 07):** mensagens dedicadas: `RequestMasteryData` (C→S), `MasteryData` (S→C: saldo, pontos, nós por especialização),
`UnlockMasterySkill` (C→S: skillId), `MasteryUnlockResult` (S→C: ok/erro tipado), `EvolveMasterySkill`, `RespecMastery` (com Pedra),
`MasteryResourceUpdate`. Regras: servidor valida saldo/requisitos/dependências/estado **na transação de desbloqueio**; cliente nunca decide posse de recurso;
limites de tamanho respeitando o pipeline S6 existente; desconexão no meio = operação atômica (aplica tudo ou nada).

## DOC 07 — Backlog de tasks

Registrado em `PROJECT_MEMORY/BACKLOG.md`: **TASK-108–156** (EPIC 01–10, formato §15 adaptado ao padrão do backlog:
EPIC/FASE/PRIORIDADE/TIPO no cabeçalho de status, objetivo/contexto, escopo, regras, dependências, arquivos, critérios, testes, riscos, complexidade, definição de pronto).

## DOC 08 — Roadmap (ordem e paralelismo)

```text
Fase A (fundação)      EPIC 01 auditoria/arquitetura ──► decisões D1–D6
Fase B (design)        EPIC 02 visual + EPIC 03 progressão + EPIC 04 economia (paralelo após A; catálogo fecha o GDD)
Fase C (backend)       EPIC 05 persistência ──► EPIC 06 bônus (regras da EPIC 03/04 obrigatórias antes)
Fase D (integração)    EPIC 07 protocolo ──► EPIC 08 UI cliente (só após spec visual EPIC 02 aprovada)
Fase E (qualidade)     EPIC 09 testes (contínuo a partir da Fase C; gate final)
Fase F (lançamento)    EPIC 10 simulação → ajuste → config produção → rollout faseado → manutenção
```
Bloqueios duros: UI não começa sem EPIC 02 aprovada; bônus não começam sem regras de balanceamento (EPIC 03/04) e integração de drop confirmada (EPIC 01).

## DOC 09 — Plano de testes (EPIC 09)

Unitários (regras de desbloqueio/custo/requisito/persistência/cálculos), integração cliente×servidor e servidor×BD,
desconexão no meio da operação, sincronização no login, bônus por sistema (drop por joia, zen, XP, dano PvE×PvP por classe),
segurança (pacote manipulado, replay de desbloqueio, compra sem saldo, duplicação), performance (recalc de atributos com árvore cheia),
regressão (combate/drop/lojas atuais sem a árvore), resoluções (800×600 → 3440×1440) e Android (mesma janela via NewUI).
Nenhuma fase fecha só porque compila.

## DOC 10 — Dúvidas, decisões pendentes e riscos

**Decisões [APROVAÇÃO]:** D1 Essência como saldo persistido (recomendado) × item; D2 nós ativos fora da v1;
D3 Destruição/Caçador estritamente PvE (sem PvP); D4 tetos por árvore/global e custo total; D5 Pedra de Reconfiguração
(custo/cooldown/escopo); D6 paleta/identidade final com o designer.
**Dúvidas técnicas (EPIC 01):** pontos exatos de drop/dano/defesa/regen; limites de pacote S6; persistência demo × produção; Master Level interagindo com a nova camada.
**Riscos:** inflação de joias/zen/XP; desequilíbrio PvP; dupe por replay/desconexão; regressão de combate ao recalcular atributos;
incompatibilidade de protocolo se pacote novo não for testado E2E; escopo visual grande para o cliente legado (mitigar com EPIC 02 antes da EPIC 08).

---

*Fim do planejamento. Nenhuma implementação está autorizada por este documento — aguardar autorização explícita, tarefa a tarefa (governança TASK-080).*

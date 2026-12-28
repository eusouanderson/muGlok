# 09 — Plano de Remasterização de Combate e Habilidades

> **Referência obrigatória:** [`../SKILLS_16_CLASSES_MAP.md`](../SKILLS_16_CLASSES_MAP.md) (decodificação real de `Skill_eng.bmd` Season 6 Ep. 3 88B + mapeamento das 16 classes).  
> **Regra inviolável:** Melhorias 100% visuais. **Nenhuma** hitbox, alcance, dano, custo de mana/stamina, velocidade de ataque, delay (`CheckSkillDelay`), `PlaySpeed` ou pacote de rede pode ser alterado.

---

## 1. Inventário e Categorização (10 Categorias)

| Categoria | Exemplos Reais Confirmados no Projeto | Estratégia Visual Remaster |
|---|---|---|
| **1. Fogo** | Fireball, Meteorite, Flame, Hellfire, Inferno, Fire Burst, Fire Scream, Phoenix Shot (`270`) | Núcleo laranja-branco quente (`RENDER_BRIGHT`), brasas secundárias, luz dinâmica curta na `PointLightQueue` |
| **2. Gelo** | Ice, Ice Arrow, Ice Storm, Ice Blast, Freezing effects | Fragmentos cristalinos azul-claro, névoa fria ao impacto, highlight branco-ciano suave |
| **3. Eletricidade** | Lightning, Evil Spirit (variação escura/raio), Chain Lightning, Electric Spark, Lighting Storm | Arcos finos (`Joints`) com halo discreto + flash curto de luz local azul-violeta |
| **4. Energia** | Energy Ball, Power Wave, Energy Bolt, Soul Barrier, Energy orbs | Pulsação limpa com trilha suave e decaimento sem sobrecarregar alpha |
| **5. Magia / Arcano** | Evil Spirit, Decay, Nova, Drain Life, Pollution, Red Storm, Dark/Arcane spells (#8–#16) | Camadas de névoa/runas com bordas suaves e cores fiéis à classe |
| **6. Ataques Físicos** | Slash, Falling Slash, Twisting Slash, Death Stab, Rageful Blow, Triple Shot, Dragon Roar, Killing Blow (`260`–`268`) | Weapon trails (`BlurSpark`) mais limpos e contínuos + arco de faíscas metálicas no impacto |
| **7. Explosões** | Meteorite impact, Hellfire, Inferno, Explosion, Nova burst | Onda de choque (`ring` expandindo no chão) + fumaça radial curta + luz pontual com decay rápido |
| **8. Invocações** | Summon Goblin/Stone Golem/Bali/Soldier/Dark Raven/Dark Horse/Valkyrie/Spirits | Círculo rúnico no spawn + partículas de materialização curtas e limpas |
| **9. Auras e Buffs** | Greater Defense/Damage, Swell Life, Soul Barrier, Critical Damage, Berserker, Reflection | Auras per-frame leves ao redor dos pés/torso com baixo overdraw (nunca tampar o modelo da armadura!) |
| **10. Efeitos de Impacto & Morte** | Hit sparks, Critical/Excellent hit, Death dissolve/burst de monstros | Micro-hit spark direcional, hierarquia clara nos números flutuantes (`ZzzEffectPoint.cpp`), dissipação limpa na morte de monstros |

---

## 2. Arquitetura de Hook (Desacoplada da Lógica)

```mermaid
flowchart LR
    Logic["Lógica de Skill / Rede<br/>(WSclient / SkillManager / ZzzInterface)<br/>INTOCADA"]
    Hook["CombatVfxBridge<br/>(Eventos somente leitura)"]
    Part["ParticleEngine<br/>(Rastros, Impactos, Ondas)"]
    Light["LightingEngine<br/>(Flash Temporário Top-N)"]

    Logic -->|onSkillCast / onHit / onMonsterDie| Hook
    Hook --> Part
    Hook --> Light
```

- Se `RemasterEnabled=0`, `CombatVfxBridge` é um no-op absoluto (custo zero).
- Nenhum código de VFX pode alterar `AttackTime`, `CurrentAction`, `AnimationFrame`, `TargetCharacter` ou enviar pacotes.
- **Proteção de Combate Intenso:** quando há `> 12` jogadores/monstros lutando próximos, `PerformanceManager` aplica automaticamente:
  - Corte de partículas secundárias de aliados (`50%` em `HIGH`, `20%` em `PERFORMANCE`).
  - Redução do limite de flashes de luz simultâneos (`2–4` mais próximos).
  - Preservação total dos efeitos do próprio jogador e de chefes/PvP crítico.

---

## 3. Efeitos Prioritários de Alta Percepção de Qualidade

1. **Weapon Trails (Rastros de Espada/Lança/Machado):** suavizar interpolação em `ZzzEffectBlurSpark.cpp` com alpha gradiente limpo e cor metálica/elemental fiel à arma (ex.: fogo/gelo/energia para armas especiais).
2. **Ondas de Choque no Solo:** anel 2D alinhado ao terreno (`RequestTerrainHeight`) para impactos fortes (Rageful Blow, Meteorite, Hellfire, Dragon Roar, Nova).
3. **Hierarquia Visual de Números de Dano (`ZzzEffectPoint.cpp`):**
   - Normal: marfim limpo.
   - Crítico: azul/ciano destacado + leve escala inicial.
   - Excelente: verde-esmeralda nítido.
   - Ignore/Double/Reflect: cores semânticas clássicas preservadas com sombra escura fina para leitura sobre neve/areia.
4. **Feedback de Morte de Monstros:** breve flash/dissolução + liberação de fumaça/brasas conforme tipo elemental do monstro (esquelo → poeira; fogo → brasas; gelo → estilhaços).
5. **Compatibilidade com Skills das Classes Estendidas (`#8`–`#16`):** respeitar integralmente os fixes das `TASK-042`–`TASK-047` e `TASK-082` (`kMaxAnimSpeed=300`, sem mexer no loop de animação de Rage Fighter).

---

## 4. Critérios de Aprovação

- Zero divergência de dano, alcance, tempo de cast ou sincronização cliente–servidor em teste A/B.
- Todos os efeitos respeitam o teto de partículas do preset ativo em cenas de Castle Siege / Arena lotada.
- Nenhuma skill fica invisível ou piscando quando `PostProcessing` ou `ShadowMap` é desligado.

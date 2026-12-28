# 08 — Plano de Remasterização dos Mapas

> **Verificação factual (`CONFIRMADO` em `docs/MAPS_AND_MOVES.md` e `MapManager.h`):** Todos os **16 mapas representativos** solicitados existem no projeto (`server-openmu` + cliente). O servidor Season 6 possui **81 definições de mapas** e **50 warps**.  
> **Nota de risco aberta:** `Elveland` (51) e alguns warps da `TASK-104` ainda exigem validação final de gate/servidor (registrado em `16-decisions-and-assumptions.md`).

---

## 1. Planejamento Individual dos 16 Mapas Principais

Cada mapa usa **1 perfil `MapVisualProfile`** (100% client-side, sem alterar `.att`, colisão ou spawns).

### 1.1 Lorencia (`WD_0LORENCIA = 0`)
1. **Identidade:** Vila medieval viva, praça acolhedora ao entardecer/manhã dourada, campos abertos de aventura inicial.
2. **Paleta:** Verde-oliva quente, pedra cinza-bege, madeira âmbar, céu dourado-claro.
3. **Iluminação:** Sol inclinado quente (`sunColor #FFE1B0`), sombras suaves, luz quente real nas fogueiras da vila e lampiões.
4. **Neblina:** Névoa matinal leve distância (`1400–2500`) + fina névoa rasteira perto do rio/pontes.
5. **Partículas:** Folhas ao vento, poeira dourada suspensa, brasas saindo das fogueiras/tochas.
6. **Ambiente:** Pássaros/folhagem balançando sutilmente, fumaça de chaminés da cidade.
7. **Água:** Riachos e fonte da praça com scroll normal leve e reflexo sutil do céu.
8. **Clima:** Ensolarado calmo (brisa leve).
9. **Materiais:** Pedra/paralelepípedo com leve variação de contraste; armaduras de jogadores destacam no sol.
10. **Desempenho:** **Médio** (muitos jogadores na praça — crowd LOD governor ativo para partículas/sombras).
11. **Dependências:** `AtmosphereEngine`, `WeatherEngine`, `LightingEngine`, `ShadowEngine`.
12. **Critérios de aprovação:** FPS estável `≥ 60` (`HIGH` PC) / `≥ 30–60` (Android) com 20+ players; zero corte brusco no horizonte em `3440×1440`; fogueiras claramente legíveis sem bloom estourado.

### 1.2 Noria (`WD_3NORIA = 3`)
1. **Identidade:** Floresta élfica encantada, luminosa e orgânica.
2. **Paleta:** Verde-esmeralda, musgo luminoso, dourado pálido, toques ciano/violeta sutis.
3. **Iluminação:** Luz filtrada suave esverdeada-dourada; árvores e altares com realce emissivo delicado.
4. **Neblina:** Névoa esverdeada mística (`1200–2400`) com height fog suave no solo.
5. **Partículas:** Vagalumes luminosos, esporos/partículas mágicas flutuantes, folhas/borboletas (evoluindo `ZzzEffectFireLeave`).
6. **Ambiente:** Luzes pontuais pulsando lentamente nos cristais élficos e Chaos Goblin.
7. **Água:** Lago/riacho cristalino com reflexo verde-claro.
8. **Clima:** Brisa mágica constante.
9. **Materiais:** Folhagens com backlight suave; Chaos Machine com brilho emissivo contido.
10. **Desempenho:** **Baixo–Médio**.
11. **Dependências:** `AtmosphereEngine`, `WeatherEngine`, `ParticleEngine`, `PostProcessing` (bloom leve).
12. **Critérios de aprovação:** Vagalumes e névoa legíveis sem poluir combate; Chaos Goblin facilmente identificável.

### 1.3 Devias (`WD_2DEVIAS = 2`)
1. **Identidade:** Fortaleza nórdica congelada, fria e imponente.
2. **Paleta:** Branco-gelo, azul-aço, cinza-ardósia, laranja quente apenas em tochas/castelo (contraste térmico).
3. **Iluminação:** Sol pálido frio (`#CBE0FF`), contraste marcante contra luz quente de lareiras e entradas.
4. **Neblina:** Neblina fria branca-azulada (`1000–2200`), mais densa durante rajadas de vento.
5. **Partículas:** Neve contínua em 2 camadas (perto/longe) + vapor gelado rasteiro.
6. **Ambiente:** Rajadas periódicas de vento; contraste acolhedor dentro da taverna/igreja.
7. **Água:** Sem água corrente aberta; superfícies de gelo com especular Fresnel suave.
8. **Clima:** Nevasca leve a moderada (reduzida em `PERFORMANCE`).
9. **Materiais:** Gelo/neve com leve brilho especular (sem estourar branco via tonemapping ACES).
10. **Desempenho:** **Médio** (overdraw de neve controlado).
11. **Dependências:** `WeatherEngine`, `AtmosphereEngine`, `PostProcessing` (tonemapping obrigatório para não estourar branco).
12. **Critérios de aprovação:** Neve nunca cega o jogador; excelente leitura de nomes e drops no chão branco.

### 1.4 Dungeon (`WD_1DUNGEON = 1`)
1. **Identidade:** Masmorra claustrofóbica, úmida, iluminada por tochas.
2. **Paleta:** Cinza-musgo escuro, preto-carvão, laranja-brasa das tochas, verde-veneno pontual.
3. **Iluminação:** Ambiente baixo controlado (nunca breu injogável!), luzes pontuais quentes e tremeluzentes (`flicker`) nas tochas.
4. **Neblina:** Névoa rasteira fria (`height fog`) + fog de distância (`750–1700`).
5. **Partículas:** Fumaça de tochas, brasas pequenas, poeira suspensa.
6. **Ambiente:** Atmosfera subterrânea densa com transição mais escura em níveis fundos (Dungeon 2/3).
7. **Água:** Poças/esgoto com especular úmido discreto.
8. **Clima:** Subterrâneo parado.
9. **Materiais:** Pedras úmidas com especular controlado no `ULTRA`.
10. **Desempenho:** **Baixo** (ideal para validar `LightingEngine` dinâmico!).
11. **Dependências:** `LightingEngine`, `AtmosphereEngine`, `ParticleEngine`.
12. **Critérios de aprovação:** Monstros, armadilhas e drops continuam 100% visíveis; contraste quente/frio evidente.

### 1.5 Lost Tower (`WD_4LOSTTOWER = 4`)
1. **Identidade:** Torre amaldiçoada, gótica e opressiva em ascensão.
2. **Paleta:** Roxo-chumbo, cinza-basalto, vermelho-brasa, dourado gasto.
3. **Iluminação:** Luz ambiente baixa-roxeada + luzes locais quentes de braseiros e magias dos Balrogs/Gorgons.
4. **Neblina:** Névoa arroxeada/escura (`850–1850`) com sensação de altura no abismo.
5. **Partículas:** Cinzas ascendentes, brasas esparsas, poeira de pedra.
6. **Ambiente:** Variação gradual de densidade/tom entre pisos baixos (LT1–3) e altos (LT4–7).
7. **Água:** N/A (apenas abismos/névoa).
8. **Clima:** Vento frio de torre em pisos altos.
9. **Materiais:** Pedra gótica contrastada; metais sombrios e correntes com glint sutil.
10. **Desempenho:** **Baixo**.
11. **Dependências:** `AtmosphereEngine`, `LightingEngine`.
12. **Critérios de aprovação:** Identidade visual distinta de Dungeon; leitura limpa no spot do Balrog (LT7).

### 1.6 Atlans (`WD_7ATLANSE = 7`)
1. **Identidade:** Reino subaquático sereno, profundo e bioluminescente.
2. **Paleta:** Azul-turquesa, índigo profundo, areia pálida, ciano emissivo.
3. **Iluminação:** Luz solar filtrada de cima para baixo (`caustics` sutil projetado via textura scrolling no `HIGH`/`ULTRA`).
4. **Neblina:** Neblina subaquática densa azul-petróleo (`800–1900`).
5. **Partículas:** Bolhas ascendentes, plâncton luminoso sutil, correntes lentas.
6. **Ambiente:** Sensação de flutuação através de partículas verticais e caustics suaves.
7. **Água:** Plano de superfície/água (`CSWaterTerrain.cpp`) com normal scroll e Fresnel.
8. **Clima:** Subaquático (bolhas contínuas).
9. **Materiais:** Corais/ruínas com leve emissivo ciano; armaduras com reflexo azulado.
10. **Desempenho:** **Médio** (caustics em shader leve).
11. **Dependências:** `MaterialEngine` (água/caustics), `AtmosphereEngine`, `WeatherEngine`.
12. **Critérios de aprovação:** Caustics não causam enjoos nem reduzem legibilidade dos Bahamuts/Valkyries/Lizard Kings.

### 1.7 Tarkan (`WD_8TARKAN = 8`)
1. **Identidade:** Deserto árido, escaldante, hostil e dourado.
2. **Paleta:** Ocre, areia queimada, laranja-âmbar, sombra marrom-quente.
3. **Iluminação:** Sol forte de meio-dia/tarde (`#FFD48A`), sombras nítidas no chão arenoso.
4. **Neblina:** Neblina de calor/areia alaranjada (`1100–2300`).
5. **Partículas:** Poeira de areia levada pelo vento lateral, cinzas secas em Tarkan 2.
6. **Ambiente:** Sensação árida com leve heat-haze opcional apenas no `ULTRA`.
7. **Água:** N/A.
8. **Clima:** Vento quente/areia.
9. **Materiais:** Areia fosca com brilho sutil de grãos; ossos/ruínas contrastadas.
10. **Desempenho:** **Baixo–Médio**.
11. **Dependências:** `AtmosphereEngine`, `WeatherEngine`, `ShadowEngine`.
12. **Critérios de aprovação:** Sem excesso de amarelo/laranja (cores de drops e textos intactas).

### 1.8 Icarus (`WD_10HEAVEN = 10`)
1. **Identidade:** Cidadela suspensa acima das nuvens, épica e etérea.
2. **Paleta:** Azul-celeste profundo, branco-pérola, ouro solar, nuvens lilás-claro.
3. **Iluminação:** Sol forte e limpo, God Rays suaves (`ULTRA`), contraste alto nas asas.
4. **Neblina:** Neblina celeste brilhante na base (`height fog` simulando mar de nuvens) e horizonte amplo.
5. **Partículas:** Brilhos solares, penas/faíscas de nuvem passando devagar abaixo da plataforma.
6. **Ambiente:** Nuvens em camadas de paralaxe (sem custo alto de geometria).
7. **Água:** N/A.
8. **Clima:** Céu aberto luminoso.
9. **Materiais:** Mármore e ouro refletindo o sol; destaque máximo para **Asas e Capas**.
10. **Desempenho:** **Baixo–Médio**.
11. **Dependências:** `AtmosphereEngine`, `PostProcessing` (God Rays `ULTRA`), `MaterialEngine`.
12. **Critérios de aprovação:** Horizonte sem borda preta do vazio; contraste nítido das plataformas.

### 1.9 Aida (`WD_33AIDA = 33`)
1. **Identidade:** Selva antiga corrompida, mística e úmida.
2. **Paleta:** Verde-musgo escuro, âmbar, turquesa-venenoso, raízes marrom-escuras.
3. **Iluminação:** Sol filtrado denso com feixes verdes-dourados suaves.
4. **Neblina:** Névoa espessa de selva (`1000–2100`) + height fog úmido.
5. **Partículas:** Folhas escuras, pólen luminoso, névoa baixa em Aida 2.
6. **Ambiente:** Transição mais sombria em direção ao Hell Maine.
7. **Água:** Pequenas águas paradas com brilho turquesa.
8. **Clima:** Úmido com esporos.
9. **Materiais:** Vegetação/raízes ricas em contraste.
10. **Desempenho:** **Médio**.
11. **Dependências:** `AtmosphereEngine`, `WeatherEngine`, `LightingEngine`.
12. **Critérios de aprovação:** Árvores/estátuas ganham profundidade sem escurecer monstros verdes.

### 1.10 Kanturu (`WD_37KANTURU_1ST`, `WD_38KANTURU_2ND`, `WD_39KANTURU_3RD`)
1. **Identidade:** Ruínas tecno-mágicas antigas e núcleo de energia.
2. **Paleta:** Ruínas: areia-cinza/aço/cobre; Relics/Core: índigo, ciano-energia, ouro-frio.
3. **Iluminação:** Luz direcional quente nas ruínas abertas; luzes frias emissivas nos portais e maquinário do Core.
4. **Neblina:** Poeira cinza-dourada (`Kanturu1/2`), névoa energética fria (`Kanturu3`).
5. **Partículas:** Poeira metálica, faíscas elétricas em relíquias, motes arcanos no Core.
6. **Ambiente:** Pulsação sutil em torres de energia.
7. **Água:** N/A (canais metálicos/cristal).
8. **Clima:** Árido-metálico (Ruins) / Interno controlado (Relics/Core).
9. **Materiais:** Destaque especial em metais antigos, cristais e superfícies brilhantes (`RENDER_METAL`/`CHROME`).
10. **Desempenho:** **Médio**.
11. **Dependências:** `MaterialEngine`, `LightingEngine`, `PostProcessing` (bloom contido).
12. **Critérios de aprovação:** Maya/Nightmare com silhueta e ataques extremamente legíveis.

### 1.11 Crywolf (`WD_34CRYWOLF_1ST = 34`)
1. **Identidade:** Fortaleza militar ao pôr do sol dramático / guerra iminente.
2. **Paleta:** Cinza-tempestade, azul-noite, âmbar de tochas, vermelho-estandarte.
3. **Iluminação:** Crepúsculo dramático com foco nas fogueiras, barricadas e altares.
4. **Neblina:** Neblina fria cinematográfica (`1100–2400`).
5. **Partículas:** Cinzas de guerra, faíscas de fogueiras, poeira ao vento.
6. **Ambiente:** Intensidade levemente mais dramática nas zonas de combate/altares.
7. **Água:** Córregos escuros reflexivos.
8. **Clima:** Vento frio / céu nublado.
9. **Materiais:** Pedra molhada e armaduras de aço com rim/Fresnel nítido.
10. **Desempenho:** **Médio–Alto** (evento com muitos monstros/players — crowd LOD obrigatório).
11. **Dependências:** `AtmosphereEngine`, `LightingEngine`, `ShadowEngine`, `PerformanceManager`.
12. **Critérios de aprovação:** FPS estável durante horda; altares perfeitamente visíveis.

### 1.12 Valley of Loren (`WD_30BATTLECASTLE = 30`)
1. **Identidade:** Campo de batalha épico de **Castle Siege** com muralhas monumentais.
2. **Paleta:** Pedra clara, verde-seco, ouro-imperial, céu entardecer âmbar-aço.
3. **Iluminação:** Direcional épica suave destacando muralhas, portões e Dragon Tower.
4. **Neblina:** Horizonte amplo (`1400–2700`) para leitura tática de guildas.
5. **Partículas:** Poeira de batalha e faíscas limitadas por crowd governor.
6. **Ambiente:** Bandeiras e fogueiras das muralhas em destaque.
7. **Água:** Fosso do castelo com superfície escura reflexiva.
8. **Clima:** Tempo firme ventoso.
9. **Materiais:** Muralhas com contraste de pedra esculpida; coroas/escudos destacados.
10. **Desempenho:** **Crítico (Alta densidade PvP)** — crowd LOD agressivo em `PERFORMANCE`/`HIGH`.
11. **Dependências:** `PerformanceManager`, `AtmosphereEngine`, `ShadowEngine`.
12. **Critérios de aprovação:** **Mínimo 45–60 FPS** com 30+ players na tela em `PERFORMANCE`/`HIGH`; clareza total em PvP.

### 1.13 Arena / Stadium (`WD_6STADIUM = 6`)
1. **Identidade:** Coliseu competitivo limpo, com máxima legibilidade para duelos e farm.
2. **Paleta:** Areia clara, pedra neutra, verde-campo suave, luz equilibrada.
3. **Iluminação:** Iluminação limpa e uniforme sem sombras excessivamente escuras.
4. **Neblina:** Mínima (`1600–2800`) para máxima visibilidade.
5. **Partículas:** Mínimas no ambiente (foco total nos efeitos de skills).
6. **Ambiente:** Neutro/competitivo.
7. **Água:** N/A.
8. **Clima:** Limpo.
9. **Materiais:** Contraste moderado para destacar personagens, montarias e skills.
10. **Desempenho:** **Muito Baixo**.
11. **Dependências:** `LightingEngine`, `PerformanceManager`.
12. **Critérios de aprovação:** Zero poluição visual; leitura instantânea de habilidades PvP.

### 1.14 Elbeland (`WD_51HOME_6TH_CHAR = 51`)
1. **Identidade:** Cidade mágica ao crepúsculo/pôr do sol vibrante, lar dos Summoners.
2. **Paleta:** Lilás, rosa-dourado, verde-sálvia, lanternas âmbar.
3. **Iluminação:** Pôr do sol quente com realce roxo suave nas sombras + lanternas/cristais emissivos.
4. **Neblina:** Névoa suave rosada-lilás (`1300–2500`).
5. **Partículas:** Pétalas/motes arcanos delicados, vaga-lumes.
6. **Ambiente:** Atmosfera poética e acolhedora sem perder o tom clássico.
7. **Água:** Riachos e fontes iluminadas por lanternas.
8. **Clima:** Brisa vespertina.
9. **Materiais:** Telhados e cristais mágicos com specular leve.
10. **Desempenho:** **Baixo–Médio**.
11. **Dependências:** `AtmosphereEngine`, `LightingEngine`, `WeatherEngine`.
12. **Critérios de aprovação:** Lanternas e NPCs com visual memorável; confirmar warp `Elveland` (`TASK-104`).

### 1.15 Event Square (`WD_82EVENT_SQUARE = 82`)
1. **Identidade:** Praça nobre de encontro e eventos (limpa, elegante e festiva sem exageros).
2. **Paleta:** Mármore quente, azul-noite, ouro-imperial.
3. **Iluminação:** Iluminação de praça equilibrada + tochas/arcos dourados.
4. **Neblina:** Leve (`1500–2600`).
5. **Partículas:** Poeira dourada muito sutil e faíscas de fogueiras.
6. **Ambiente:** Foco na socialização e exibição de equipamentos/asas.
7. **Água:** Fontes ornamentais reflexivas.
8. **Clima:** Céu limpo.
9. **Materiais:** Realce em ouro e armaduras `+13..+15`.
10. **Desempenho:** **Médio** (hub de players).
11. **Dependências:** `MaterialEngine`, `LightingEngine`, `PerformanceManager`.
12. **Critérios de aprovação:** Visual harmonioso com o HUD *Obsidian & Antique Gold*.

### 1.16 Loren Market (`WD_79UNITEDMARKETPLACE = 79`)
1. **Identidade:** Mercado medieval iluminado e aconchegante para comércio entre jogadores.
2. **Paleta:** Madeira escura, pedra quente, dourado de lanternas, azul-crepuscular suave.
3. **Iluminação:** Luz quente acolhedora nas bancas e centro do mercado.
4. **Neblina:** Muito leve (`1400–2500`).
5. **Partículas:** Poeira suave iluminada pelas lanternas.
6. **Ambiente:** Foco em legibilidade das lojas pessoais e títulos de venda.
7. **Água:** Fonte central sutil.
8. **Clima:** Estável.
9. **Materiais:** Destaque discreto em itens exibidos e NPCs comerciais.
10. **Desempenho:** **Médio** (crowd LOD para muitos players parados vendendo).
11. **Dependências:** `LightingEngine`, `PerformanceManager`.
12. **Critérios de aprovação:** Títulos de lojas 100% legíveis mesmo com muitos avatares próximos.

---

## 2. Extensão para os Demais Mapas Confirmados no Projeto

Após os 16 mapas principais (EPICs 12–15), a mesma estrutura `MapVisualProfile` atende automaticamente com esforço mínimo os demais mapas confirmados em `docs/MAPS_AND_MOVES.md`:

- **Swamp of Darkness (`83` — piloto `TASK-034`)** e **Swamp of Calmness (`56`)**: névoa rasteira verde-petróleo + esporos + reflexos de pântano.
- **Raklion (`57`/`58`)**: variante glacial de Devias com nevasca intensa e cristais azulados emissivos.
- **Karutan 1/2 (`80`/`81`)**: variante desértica vulcânica-arenosa com poeira âmbar e luz forte.
- **Vulcanus (`63`)**: cinzas, brasas e luz quente de lava + bloom leve.
- **Acheron (`84`), Acheron Sanctuary (`76`), Uruk Coast (`75`), Debenter (`85`), Ferea (`87`)**: perfis atmosféricos próprios reaproveitando os mesmos presets elementais (`Forest`, `Desert`, `Sanctuary`, `Abyss`).
- **Eventos Instanciados** (`Blood Castle`, `Devil Square`, `Chaos Castle`, `Illusion Temple`, `Doppelganger`, `Empire Guardian`): ajuste de contraste e bloom contido priorizando clareza total dos objetivos.

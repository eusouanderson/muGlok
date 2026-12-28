# 10 — Remasterização de Personagens, Equipamentos e Áudio

> **Objetivo:** Elevar o acabamento visual das classes, armaduras, armas, asas, capas e montarias — preservando modelos `.bmd` e animações originais — e planejar a evolução opcional de áudio e imersão (Seção 8).

---

## 1. Classes Confirmadas no Projeto (`MUGLOK_ACTIVE_CLASS_COUNT = 16`)

Diferente de clientes Season 6 padrão (7 classes), o MuGlok possui **16 classes ativas** (`CONFIRMADO` em `Defined_Global.h` e `docs/SKILLS_16_CLASSES_MAP.md`), tanto no Windows quanto no Android (`TASK-223`).

### 1.1 As 7 Classes Clássicas
| Classe | Identidade Visual | Foco do Remaster (Materiais / Auras / Armas) |
|---|---|---|
| **Dark Knight (DK/BK/BM)** | Guerreiro blindado, força bruta | Reflexo metálico direcional (`RENDER_METAL` + Fresnel), rastros contínuos em espadas/maças, brilho limpo nos sets Dragon/Black Dragon/Titan |
| **Dark Wizard (DW/SM/GM)** | Mago arcano, elegância luminosa | Brilho emissivo sutil nos cajados, partículas arcanas discretas em Soul Barrier, destaque translúcido em Grand Soul/Legendary |
| **Fairy Elf (FE/ME/HE)** | Arqueira ágil, natureza mágica | Acabamento perolado/dourado em arcos e asas de fada, partículas suaves de vento/folha nos buffs |
| **Magic Gladiator (MG/DM)** | Híbrido espada + magia | Contraste aço-sombrio e energia roxa/ciano, rastros elementais coerentes com magia/físico |
| **Dark Lord (DL/LE)** | Soberano imperial, liderança | Capa com iluminação de dobra (Fresnel suave), destaque no cetro/corvo e majestade do Dark Horse |
| **Summoner (SUM/BS/DM)** | Mística sombria/floral | Tom ametista/carmesim elegante nos livros e cajados, partículas rúnicas nas invocações |
| **Rage Fighter (RF/FM)** | Lutador brutal de punhos | Luvas com brilho de impacto, aura de força controlada sem ofuscar o modelo (preservando fix `TASK-082`) |

### 1.2 As 9 Classes Estendidas (`#8`–`#16` — `CONFIRMADO`)
`Grow Lancer`, `Rune Wizard`, `Slayer`, `Gun Crusher`, `White Wizard`, `Lemuria Mage`, `Illusion Knight`, `Alchemist` e `Crusader` (registradas em `RealMuModelRegistry` / `Class16Codec.h`):
- Recebem automaticamente o mesmo pipeline de `MaterialEngine`, `LightingEngine` e `ShadowEngine` (nenhum shader específico hard-coded por classe).
- Armas, escudos e sets importados do pipeline RealMu (BMD v15 LEA-256, `TASK-032`/`TASK-033`) mantêm exatamente suas texturas e cores originais.

---

## 2. Melhorias de Materiais, Upgrades, Asas e Montarias

### 2.1 Escalonamento Visual de Upgrade (`+0` a `+15`)
Sem alterar nenhuma textura original, o `MaterialEngine` refina o brilho (`RENDER_CHROME`/`RENDER_METAL`) por faixa de nível:

| Nível do Item | Tratamento Atual | Tratamento Remaster (Shader) |
|---|---|---|
| `+0` a `+6` | Difusa simples | Sombreamento direcional + ambiente natural (aspecto autêntico de aço/couro/pano) |
| `+7` a `+9` | Brilho chrome básico | Specular metálico limpo + leve glint nas arestas |
| `+10` a `+12` | Chrome mais intenso | Fresnel metálico suave + brilho sutil colorido sem lavar a textura |
| `+13` a `+15` | Chrome forte + faíscas | Highlight controlado + emissividade pontual (alimenta bloom leve sem estourar branco) + faíscas elegantes |

> **Atenção:** Preservar leitura clara dos detalhes da armadura mesmo em `+15` — evitar o antigo efeito de "mancha branca/prateada" causado pela soma linear sem tonemapping.

### 2.2 Asas e Capas
- Preservar decodificação Season 6 de asas (`TASK-016`).
- Aplicar translucidez/Fresnel suave em asas de energia (Lv2/Lv3) e contraste metálico nas penas/armaduras.
- Capas (Dark Lord, Rage Fighter, Grow Lancer, etc.) recebem sombreamento suave preservando física `PhysicsManager.cpp` já corrigida.

### 2.3 Montarias (`Uniria`, `Dinorant`, `Dark Horse`, `Fenrir`)
- Preservar integralmente a correção de animação de `GOBoid.cpp` (`TASK-011`).
- Melhorar contraste metálico nas armaduras do `Dark Horse` e `Fenrir` + partículas sutis nas patas (fogo/gelo/energia conforme cor do Fenrir: Vermelho, Preto, Azul, Dourado).

### 2.4 Auras de Personagem e Sombras
- Sombra ancorada diretamente sob os pés (eliminando sensação de "boneco flutuando").
- Auras de Guild/PK/Buff/Rank mantidas discretas e legíveis em combate.

---

## 3. Plano Opcional de Áudio e Imersão (Seção 8)

> **Estado real auditado:**
> - **Windows (`CONFIRMADO`):** `DSPlaySound.{h,cpp}` (`dsound.lib`) toca WAV 2D/3D + `wzAudio.lib` toca BGM MP3.
> - **Android (`PARCIALMENTE CONFIRMADO`):** `Platform/AudioAndroidStub.cpp` é **stub no-op** (sem som no APK atual).

### 3.1 Regras de Licenciamento e Escopo
- **NÃO** substituir trilhas/SFX originais protegidos por direitos autorais sem autorização.
- Qualquer novo loop ambiental (vento, fogueira, água, chuva, masmorra) deve ser **livre de royalties (CC0/MIT)** ou fornecido pelo proprietário do projeto.

### 3.2 Melhorias Planejadas (EPIC 18 — Opcional, Desacoplado do Gráfico)
1. **Windows — Camada de Ambiência por Mapa (`AmbientAudioController`):**
   - 2 canais DirectSound dedicados em loop com **crossfade suave (`1.5s`)** ao trocar de mapa.
   - Som posicional leve para fogueiras (Lorencia), cachoeiras/água (Atlans/Noria), vento gelado (Devias), eco subterrâneo (Dungeon/Lost Tower).
   - Controle de volume independente em `Options` (sem afetar `m_iVolumeLevel` dos SFX clássicos).
2. **Feedback de Interface:**
   - Reaproveitar `SOUND_CLICK01` e sons originais, adicionando variações sutis opcionais para hover, equipar, alerta de drop raro (Joia/Excelente/Ancient).
3. **Android — Substituição de `AudioAndroidStub.cpp`:**
   - Integrar **Oboe** (licença Apache 2.0, Google) ou **OpenSL ES** nativo do NDK para reproduzir WAVs originais de `Data/Sound/` e BGM de `Data/Music/`.
   - Manter `AudioAndroidStub.cpp` disponível via flag CMake como fallback de emergência.

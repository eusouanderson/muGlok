# Auditoria do cliente exemplo `I:\RealMu` vs MuGlok atual

Levantamento em 2026-12-14 para planejar a importação de conteúdo do cliente
exemplo (`I:\RealMu`, geração IGC) para o nosso cliente (RoxGaming 5.2 + OpenMU Season 6).
Assets copiados ficam **só no staging local** (`run-pc-test\Data`) — nada de asset proprietário vai para o git.

## 1. Inventário comparado

| Pasta | RealMu | Staging (Cliente ME) |
| --- | --- | --- |
| `Data/Item` (arquivos) | 3543 (2938 `.bmd`) | 1618 (601 `.bmd`) |
| `Data/Player` | 1167 (632 `.bmd`) | 961 (466 `.bmd`) |
| `Data/Monster` | 2162 (564 `.bmd`) | 975 (349 `.bmd`) |
| `Data/Skill` | 652 | 369 |
| `Data/Effect` | 1549 | 356 |
| `Data/Interface` | 673 | 773 |
| `Data/Object*` | muitos (até Object132+) | até Object93 |
| `Data/World*` (mundos) | 1–5,7–12,19,25,31,32,34,35,38–43,47,52,57–59,63–75,80–83,92,94–99,101,103,111–147,161,200 | 0–5,7–12,19,25,31,32,34,35,38–43,47,52,55–59,63–88,93 |

## 2. Compatibilidade de formato (o bloqueio central)

Versão BMD (byte 3 do header) dos `.bmd` — nosso parser legado (`ZzzBMD`) só lê **v10/v12** sem travar:

| Pasta | RealMu v15 | RealMu v14 | RealMu v10 | RealMu v12 | Staging |
| --- | --- | --- | --- | --- | --- |
| Item | 2552 | 53 | 306 | 27 | só v10/v12 |
| Player | 516 | 0 | 116 | 0 | só v10/v12 |
| Monster | 487 | 0 | 71 | 6 | só v10/v12 |

Evidência: modelos `*Male173.bmd` (v15) do RealMu **travam nosso loading** (loop de CPU após
`First Load Files OK`); sem eles, carrega. Logo, importar o grosso do RealMu exige antes:

- **(a)** suportar BMD v15 no parser do cliente, ou
- **(b)** converter v15 → v12 (ferramenta própria a desenvolver/pesquisar — formato v15 muda
  a serialização das meshes).

Outras incompatibilidades:

- **`item.bmd` do RealMu** (`Data\Local\item.bmd`) usa criptografia/estrutura diferente da nossa
  (`Item_eng.bmd` XOR `FC CF AB`, 8192×84B) — decode com a nossa chave gera lixo. Itens novos
  exigem gerar as definições do servidor (OpenMU) **e** entradas compatíveis no nosso `Item.bmd`
  (ou migrar o formato de leitura — não recomendado).
- **Mundos 92+** não têm enum `WD_*` no nosso cliente (vai até 81 + cenas 94) nem definições
  de mapa/servidor no OpenMU S6 (gates, NPCs, monstros, spawn). Terrain `.att/.map` em si é
  formato antigo compatível, mas o conteúdo jogável não existe no servidor.
- **Skills novas** (além das 387+172 do S6): cada uma precisa de definição + lógica no OpenMU
  (`SkillsInitializer` + plugins) e do efeito/animação no cliente — nada disso vem "de graça" com o arquivo.

## 3. O que já foi importado (seguindo esta auditoria)

- **147 arquivos v10/v12** do RealMu que faltavam no staging, copiados para as mesmas pastas
  (Item 131, Player 1, Monster 15) — boot validado após a cópia. São compatíveis com o parser atual.

## 4. Plano em fases (tasks no BACKLOG)

| Fase | Task | Escopo |
| --- | --- | --- |
| 0 | `TASK-031` | Esta auditoria (inventário + compatibilidade + plano) — **concluída** |
| 1 | `TASK-032` | Suporte a BMD v15 no parser **ou** conversor v15→v12 — destrava modelos novos (Phoenix Soul #73 etc.) |
| 2 | `TASK-033` | Itens além do S6: definições no servidor (OpenMU) + entradas no nosso `Item.bmd` + modelos (v12 ou via TASK-032) p/ os itens mais relevantes |
| 3 | `TASK-034` | Mapas além do S6: enum/cenas no cliente + definições/gates/spawns no servidor, um mapa-piloto primeiro |
| 4 | `TASK-035` | Skills além do S6: lógica no servidor + efeitos/ações no cliente, por classe |

Ordem sugerida: **032 primeiro** (sem ela, quase nada do RealMu entra), depois 033/035
(conteúdo jogável nos mapas que já temos), 034 por último (mapa novo completo é o item mais caro).

## 5. Regras para as importações

- Asset só entra no **staging local**; nada de `Data/` proprietário vai para o git nem para release
  pública sem decisão explícita do utilizador (licença dos assets do cliente exemplo).
- Toda peça importada passa por: boot do cliente (sem travar no loading) + visual em jogo.
- Servidor manda no conteúdo: item/mapa/skill só existe no jogo se tiver definição no OpenMU —
  modelo copiado sem definição é arquivo morto.

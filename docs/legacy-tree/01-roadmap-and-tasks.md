# Árvore do Legado — Roadmap, Tarefas e Critérios de Aceitação

| ID | Marco | Escopo | Status V1 |
| :--- | :---: | :--- | :--- |
| `LT-001` | M1 | Docs, ADRs (`ADR-LT-01..06`) e contrato de protocolo | Implementado |
| `LT-002` | M1 | `Character.LegacyTreeState` (`byte[]?`) + codec `"MGLT"` v1 | Em implantação |
| `LT-003` | M1 | `LegacyBossCatalog` (14 bosses) + `LegacyTreeCatalog` (6 ramos / 30 nós) | Em implantação |
| `LT-004` | M1 | `LegacyTreePowerUps` + `LegacyTreeService` + hook `Player.cs` | Em implantação |
| `LT-005` | M2 | `LegacyBossEncounterTracker` + `LegacyBossRewardPlugIn` | Em implantação |
| `LT-006` | M2 | Pacotes `0xF3 0xE3..0xE6` (handlers C→S + RemoteView S→C + rate-limit) | Em implantação |
| `LT-007` | M3 | Core C++17 `Platform/LegacyTree/` + `LegacyTreeVisualFx` + testes offline | Em implantação |
| `LT-008` | M3 | Roteamento `WSclient.cpp` + `wsclientinline.h` | Em implantação |
| `LT-009` | M4 | Janela `CNewUILegacyTreeWindow` (*Obsidian & Antique Gold*, lazy-load, 2 abas) | Em implantação |
| `LT-010` | M4 | Tecla **`T`** (`NewUIHotKey.cpp`) + botão **`LEGADO`** com badge Android | Em implantação |
| `LT-011` | M4 | Pool fixo 64 partículas 2D + toast `0xF3 0xE5` + modo econômico | Em implantação |
| `LT-012` | M5 | Novos chefes residentes em cidades sem boss (Lorencia, Noria, Elvenland, etc.) | Futuro |
| `LT-013` | M5 | Hardening E2E ao vivo (PC + Android), balanceamento e PostgreSQL | Aguardando validação |

## Defaults V1 Adotados
- **Tecla PC:** **`T`** (Quest segue acessível via `'C'`).
- **Android:** Botão **`LEGADO`** no menu expansível com badge dourado quando `available_points > 0`.
- **Crédito de Chefe:** Killer + Party no mesmo mapa (`<= 25` tiles) + atacante online com `>= 5%` de dano nos últimos `120s`.
- **Reset:** Pago em Zen (`1.000.000 * (resetCount + 1)`, teto `10.000.000`), devolve todos os pontos gastos (`0xF3 0xE6`).
- **Orçamento:** `24` Pontos de Poder (1 ramo completo = `16` pts).

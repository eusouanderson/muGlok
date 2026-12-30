# MuGlok NPC Builder MCP (`tools/muglok-npc-mcp`)

Servidor **MCP (Model Context Protocol)** em Python 3 (stdlib pura, sem dependências `pip`) para consultar mapas/NPCs e **criar, mover ou remover NPCs em coordenadas exatas `(mapa, x, y, direção)`** no MuGlok.

## Como funciona

- **Com o OpenMU ligado (modo ao vivo):** chama a API local restrita a loopback `http://127.0.0.1:5080/api/local/npcs` (bloqueada na porta pública `5081` e fora de `127.0.0.1`). Salva no PostgreSQL 17 **e faz o spawn imediato no jogo sem reiniciar o servidor**.
- **Com o OpenMU desligado (fallback offline):** grava diretamente na tabela `config."MonsterSpawnArea"` via `tools/pg-muglok.sh psql` (o NPC aparece ao iniciar o servidor).

## Tools expostas

| Tool | O que faz |
| :--- | :--- |
| `list_maps` | Lista todos os mapas (número, nome e quantidade de NPCs). |
| `list_npc_definitions` | Busca NPCs por nome ou número (ex.: `Hanzo`, `251`, `Skill Master`, `231`). |
| `list_map_npcs` | Lista os NPCs já posicionados em um mapa com `X/Y` e `spawnId`. |
| `create_npc_spawn` | Cria um NPC em `(map, npc, x, y, direction, quantity)`. |
| `move_npc_spawn` | Move um spawn existente para novas coordenadas `(x, y, direction)`. |
| `delete_npc_spawn` | Remove um spawn pelo `spawn_id`. |

## Uso rápido via CLI

```bash
python3 /home/bob/MuGlok/tools/muglok-npc-mcp/cli.py list-maps
python3 /home/bob/MuGlok/tools/muglok-npc-mcp/cli.py list-npcs --search Hanzo
python3 /home/bob/MuGlok/tools/muglok-npc-mcp/cli.py create Lorencia 251 135 128 --direction South
python3 /home/bob/MuGlok/tools/muglok-npc-mcp/cli.py move <spawn_id> 140 130 --direction East
python3 /home/bob/MuGlok/tools/muglok-npc-mcp/cli.py delete <spawn_id>
```

## Configuração em clientes MCP

Copie o conteúdo de `mcp_config.example.json` para a configuração de MCP do seu cliente/IDE (Claude Desktop, Cursor, Antigravity, etc.).

## Testes

```bash
python3 -m unittest discover -s /home/bob/MuGlok/tools/muglok-npc-mcp/test -v
```

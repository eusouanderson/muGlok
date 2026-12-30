# MuGlok Character Editor MCP (`tools/muglok-character-mcp`)

Servidor **MCP (Model Context Protocol)** em Python 3 (stdlib pura, zero dependências `pip`) para consultar contas/personagens e **editar personagens de qualquer conta com segurança** no MuGlok.

## Como funciona

- **Com o OpenMU ligado (`http://127.0.0.1:5080/api/local/characters`):**
  - Restrito a **loopback** (`127.0.0.1`), bloqueado com `404` na porta pública `5081`.
  - Nunca expõe `PasswordHash`, `SecurityCode` ou `VaultPassword`.
  - Toda escrita adquire **reserva exclusiva no `ILoginServer`** (mesmo mecanismo do painel oficial `CharacterWriteOperations`). Se a conta estiver online, retorna erro `409` — ou desconecta automaticamente se você passar `kick_if_online=true`.
- **Com o OpenMU desligado:** consultas de leitura fazem fallback automático para PostgreSQL via `tools/pg-muglok.sh psql`. Escritas exigem o OpenMU ativo para garantir consistência com sessões online.

## Tools expostas (9)

| Tool | O que faz |
| :--- | :--- |
| `list_accounts` | Lista contas (sem credenciais), status online e nomes dos personagens. |
| `get_account_characters` | Lista todos os personagens de uma conta com classe, nível, stats, zen, mapa e status. |
| `get_character` | Ficha completa: stats, pontos, XP/MasterXP, Zen/Baú, Árvore do Legado, skills, inventário e baú. |
| `list_character_classes` | Lista todas as classes (número, nome, master). |
| `list_items` | Busca `ItemDefinition` por nome, grupo ou número. |
| `edit_character` | Edita level (suporta nível infinito), masterLevel, resets, stats, pontos, XP, Zen/Baú, mapa/coords, classe, `GameMaster`/`Normal`/`Banned`, PK, pontos da Árvore do Legado e `rename_to`. |
| `add_item_to_character` | Adiciona item no inventário ou baú (com `+level`, Luck, Skill, `+option`, `full_excellent` e/ou `ancient`). |
| `remove_item_from_character` | Remove item de um slot do inventário ou baú. |
| `disconnect_account` | Desconecta uma conta online. |

## Uso rápido via CLI

```bash
python3 /home/bob/MuGlok/tools/muglok-character-mcp/cli.py list-accounts
python3 /home/bob/MuGlok/tools/muglok-character-mcp/cli.py account test0
python3 /home/bob/MuGlok/tools/muglok-character-mcp/cli.py get <NomeDoChar>
python3 /home/bob/MuGlok/tools/muglok-character-mcp/cli.py edit <NomeDoChar> --level 400 --strength 1000 --money 50000000 --status GameMaster
python3 /home/bob/MuGlok/tools/muglok-character-mcp/cli.py add-item <NomeDoChar> --search "Dragon Armor" --level 15 --luck --option-level 4 --full-excellent --ancient
python3 /home/bob/MuGlok/tools/muglok-character-mcp/cli.py remove-item <NomeDoChar> 12
python3 /home/bob/MuGlok/tools/muglok-character-mcp/cli.py disconnect <login>
```

## Configuração em clientes MCP

Copie o conteúdo de `mcp_config.example.json` para a configuração de MCP do seu cliente/IDE (Claude Desktop, Cursor, Antigravity, etc.).

## Testes

```bash
python3 -m unittest discover -s /home/bob/MuGlok/tools/muglok-character-mcp/test -v
```

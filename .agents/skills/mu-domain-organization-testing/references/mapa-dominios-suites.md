# Catálogo de Domínios e Matriz de Testes MU Online

## 1. Catálogo inicial de domínios sugeridos

Usar como referência inicial após auditoria real — **não criar pastas vazias artificialmente** (domínios futuros ficam no roadmap):

- `client-core` — lógica comum do cliente, estado de jogo e abstrações compartilhadas.
- `client-rendering` — renderer, OpenGL/OpenGL ES, recursos gráficos e pipeline visual.
- `client-platform` — abstrações Windows/Android, input, filesystem, lifecycle, janela e APIs de plataforma.
- `client-network` — conexão, protocolo, pacotes, serialização, sessão e desconexão.
- `client-ui` — login, seleção de servidor/personagem, HUD, inventário e menus.
- `client-gameplay` — movimento, personagem, NPC, combate e lógica de interação do cliente.
- `android-app` — bootstrap Android, Activity/NativeActivity, manifest, Gradle, permissões e integração NDK.
- `launcher` — UI, notícias, seleção de servidor, patching, validação de arquivos e inicialização do cliente.
- `patch-service` — manifest de versões, download, checksums, atualização e configuração compartilhada.
- `auth-account` — login, cadastro, sessão e identidade de conta.
- `character` — criação, seleção, persistência e dados de personagem.
- `world-game-server` — mundo, mapas, entidades, movimento e estado do jogo no servidor.
- `combat` — regras de combate, dano, habilidades e validação server-side.
- `inventory-items` — itens, inventário, equipamentos, comércio e persistência.
- `database-persistence` — repositórios, migrations, transações e acesso ao banco.
- `web-portal` — páginas públicas, ranking, download, notícias e painel.
- `admin-operations` — ferramentas GM/admin, logs, permissões e operação do servidor.
- `shared-protocol` — contratos, estruturas e versionamento de protocolo compartilhado.
- `observability` — logging, métricas, diagnóstico e relatórios de crash.

## 2. Exemplo conceitual de organização agregada

> **Atenção:** estrutura conceitual de referência — **não mover os repositórios upstream/forks** antes de confirmar compatibilidade com seus sistemas de build.

```text
MuGlok/
├── client/{core,network,rendering,platform/{windows,android},gameplay}/{src,test}
├── launcher/{ui,patcher,updater}/{src,test}
├── server/{auth-account,character,world,combat,persistence}/{src,test}
├── services/{patch-service,web-portal}/{src,test}
├── docs/
└── tools/
```

## 3. Matriz de testes específicos do projeto MU

### Cliente e protocolo
- Serialização/deserialização, tamanho, opcode, byte order e validação de payload.
- Handshake e fluxo de login com servidor simulado; erros de conexão, timeout, pacote incompleto/inválido.
- Compatibilidade de protocolo entre cliente Windows e Android e testes de regressão de rede.

### Cliente multiplataforma
- Compilação Windows e Android; caminhos de arquivo e diferenças de case sensitivity.
- Lifecycle Android (`pause`/`resume`/`foreground`/`background`), input touch/teclado/mouse e scaling de UI.
- Renderer OpenGL vs. OpenGL ES; uso de memória, resolução e comportamento em dispositivo real.

### Launcher e patcher
- Comparação de versão, manifest e checksum SHA-256.
- Download interrompido, retry e retomada; arquivo ausente, corrompido ou adulterado.
- Atualização, reparo, rollback e inicialização do cliente com parâmetros/configuração corretos.
- URLs inválidas, servidor de patch offline, mensagens de erro e bloqueio de execução sem validação.

### Servidor
- Login válido/inválido, bloqueio e rate limiting; criação, listagem, seleção e persistência de personagem.
- Movimento/estado do mundo, combate com validação server-side, inventário/itens/transações.
- Reconexão, logout, concorrência, backup/restore em banco de teste e testes de contrato cliente-servidor.

### Portal e serviços
- Cadastro/login, validação de sessão, permissões de usuário e GM, ranking com dados de teste.
- Manifest de patch/versão, API de status/news/config, rate limit, input validation e proteção de credenciais.

## 4. Primeira tarefa recomendada (Auditoria de Domínios e Testes)

> "Faça uma auditoria sem mover arquivos nem alterar código. Analise os repositórios existentes, identifique os domínios reais e todos os testes atuais. Proponha uma organização que preserve os builds upstream. Crie `docs/DOMAIN_MAP.md`, `docs/TEST_STRATEGY.md` e `docs/REORGANIZATION_PLAN.md`. Para cada domínio, indique quais testes deveriam existir e quais já existem. Só depois de aprovação, reorganize um domínio por vez, criando ou mantendo uma pasta `test/` própria e rodando build/testes em WSL ou Windows conforme a skill de ambiente."

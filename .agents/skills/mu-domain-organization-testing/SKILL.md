---
name: mu-domain-organization-testing
description: >-
  Guia para organizar o projeto MU Online multiplataforma por domínios funcionais,
  mantendo testes automatizados e manuais co-localizados na pasta test/ de cada domínio,
  preservando builds upstream e aplicando gates incrementais de migração e qualidade.
  Use ao mapear domínios, estruturar testes, planejar reorganizações ou auditar cobertura.
---

# Organização por Domínios e Testes Locais

## Objetivo e princípios obrigatórios

Organizar cliente PC/Android, launcher, servidor e serviços web por **domínios funcionais**, mantendo código, testes (`test/`), fixtures, documentação e configuração próximos da responsabilidade correspondente:

1. **Inspecionar antes de reorganizar:** mapear estrutura real, dependências, build scripts, includes, namespaces, imports, recursos, assets, submódulos e CI.
2. **Migração incremental:** nunca reorganizar tudo de uma vez; migrar **um domínio por vez** e compilar/testar após cada mudança.
3. **Preservar builds atuais:** nunca quebrar Visual Studio, CMake, Gradle, Electron Forge, Android Studio, servidor ou CI.
4. **Testes junto do domínio (`test/`):** cada domínio mantém seus próprios testes; testes multi-domínio/sistema ficam em domínio de integração dedicado ou `tests/integration/` (com justificativa e sem duplicação).
5. **Respeitar restrições de framework:** quando a ferramenta exigir `src/test/`, `src/androidTest/`, `__tests__/` ou projeto de teste separado, manter o conceito organizacional do domínio e documentar/configurar o mapeamento sem quebrar o plugin.
6. **Produção limpa:** nunca compilar testes dentro de binários de produção, APK ou launcher distribuído (salvo exigência segura do framework).
7. **Isolamento de ambiente:** testes usam mocks, fixtures, servidor local isolado e dados fictícios — nunca produção real nem servidores públicos.
8. **Dependências explícitas e nomes consistentes:** documentar contratos sem dependências circulares; usar nomes curtos e consistentes; não mover assets grandes/proprietários automaticamente; não inventar cobertura.
9. **Execução leve de testes (PC com RAM/CPU limitados):** como o WSL2 possui apenas `3,8 GiB` de RAM (`15,93 GB` no host Windows), executar testes **sempre sequencialmente**, filtrados (`--filter`) pelo domínio/classe alterada, com 1 worker (`-m:1 -p:BuildInParallel=false -p:UseSharedCompilation=false -- RunConfiguration.MaxCpuCount=1` + `dotnet build-server shutdown` em `.NET`, e `CMAKE_BUILD_PARALLEL_LEVEL=1` em C++/CMake), nunca rodando a suíte completa da solução em paralelo.

## Estrutura padrão de domínio e `test/`

```text
domain-name/
├── src/              # implementação de produção
├── include/          # headers públicos, quando aplicável
├── test/             # TODOS os testes desse domínio (criar apenas o necessário, sem pastas vazias)
│   ├── unit/         # funções/classes isoladas e regras puras
│   ├── integration/  # banco local, filesystem temporário, rede local controlada
│   ├── contract/     # contratos com outros domínios, API ou protocolo
│   ├── fixtures/     # dados pequenos fictícios, mensagens de protocolo sanitizadas, mocks
│   └── README.md     # como executar, pré-requisitos e lacunas de cobertura
├── docs/             # opcional
├── CMakeLists.txt    # se módulo CMake
└── README.md         # responsabilidade, API pública, dependências e testes
```

### Adaptação por stack e descoberta de testes
- **C++:** headers/sources e executáveis de teste separados por domínio via CMake/CTest.
- **C#/.NET:** projeto de produção e projeto de teste separados dentro do domínio (ou solução preservando fronteiras).
- **TypeScript/Electron:** usar o runner já adotado (`vitest`/`jest`/etc.) configurando discovery para `domain/test`.
- **Java/Kotlin/Android:** manter `src/main`, `src/test` e `src/androidTest` válidos para o Android Gradle Plugin e documentar a correspondência.
- **Backend:** runner da stack com comandos separados para unit/integration; comando raiz de CI só após mapear todos os build systems reais.
- Quando testes não puderem rodar no WSL, executar no toolchain Windows/Android conforme `mu-wsl-windows-build`.

## Gate obrigatório após cada migração de domínio

Antes de avançar para o próximo domínio, validar todos os itens (se falhar, corrigir ou reverter):
1. `git status` limpo ou alterações explicadas.
2. Build de produção do domínio.
3. Testes do domínio.
4. Testes de contrato/dependentes.
5. Build global ou solução correspondente.
6. Verificação de imports/includes, recursos e paths.
7. Atualização da documentação e lista de arquivos movidos.
8. Registro dos comandos e resultados reais.

## Entregáveis de documentação e formato de reporte

**Entregáveis:** `docs/DOMAIN_MAP.md`, `docs/TEST_STRATEGY.md`, `docs/REORGANIZATION_PLAN.md`, `README.md` e `test/README.md` em cada domínio.

**Reportar em toda alteração:** domínio reorganizado, arquivos/pastas movidos ou criados, motivo e dependências afetadas, testes adicionados e caminho de `test/`, comandos executados e ambiente (WSL/Windows), resultado real/exit code/logs, cobertura ainda ausente e próximo domínio sugerido.

## Referências detalhadas

- **Catálogo de 19 domínios sugeridos, estrutura agregada de referência, matriz de testes específicos do MU e primeira tarefa:** [mapa-dominios-suites.md](./references/mapa-dominios-suites.md)

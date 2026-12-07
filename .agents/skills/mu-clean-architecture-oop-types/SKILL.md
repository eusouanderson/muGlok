---
name: mu-clean-architecture-oop-types
description: >-
  Padrões de arquitetura limpa, POO, SOLID pragmático, tipagem centralizada por domínio,
  contratos explícitos e código simples para o projeto MU Online multiplataforma.
  Use ao projetar módulos, definir tipos, refatorar código, criar novos domínios ou
  revisar PRs/implementações em C++, TypeScript/Electron, C# ou Kotlin.
---

# Arquitetura Limpa, POO, SOLID e Tipos por Domínio

## Respeito às stacks existentes

Aplicar os mesmos princípios arquiteturais em cada stack **sem reescrever repositórios existentes para outra linguagem apenas por estética**:
- **Cliente MU:** C++ (Windows e Android NDK).
- **Launcher desktop:** Electron + TypeScript/JavaScript (confirmar no checkout).
- **Launcher mobile:** Kotlin ou TypeScript com framework adequado.
- **Servidor:** manter a stack original do servidor escolhido após auditoria (ex.: C#/.NET no OpenMU).
- **Portal e serviços novos:** preferir TypeScript quando fizer sentido para a arquitetura e ferramentas.

## Princípios obrigatórios

1. **Simplicidade** acima de abstrações desnecessárias e sem arquitetura mais complexa do que o problema exige.
2. **POO com propósito:** usar classes quando houver entidades, estado e comportamento coesos; não forçar classes em funções puras ou módulos simples.
3. **SOLID pragmático:** sem excesso de interfaces, factories, wrappers ou camadas vazias; criar interfaces em fronteiras, variações reais e pontos de teste úteis.
4. **Tipagem explícita e centralizada por domínio:** cada domínio centraliza seus tipos em um arquivo ou pasta `types/` bem definidos (nunca espalhados nem em um único arquivo global do sistema inteiro).
5. **Responsabilidade única e baixo acoplamento:** cada classe/função/módulo com responsabilidade clara; evitar God Objects, arquivos gigantes, métodos longos e código duplicado.
6. **Direção de dependências:** apontar para contratos/abstrações estáveis quando simplificar testes e evolução; **zero dependências circulares** entre domínios.
7. **Separação de camadas:** isolar regras de negócio de UI, filesystem, rede, banco, APIs do SO e frameworks.
8. **Convenções idiomáticas:** nomes claros e autoexplicativos respeitando o idioma da linguagem/framework sem dificultar o build.

## Regras de código simples e contratos entre domínios

- Funções pequenas e autoexplicativas; evitar boolean flags que ramificam múltiplos comportamentos (preferir métodos/opções explícitas).
- Comentar decisões, limitações e regras não óbvias — não repetir o código.
- Em TypeScript: evitar `any` (usar `unknown` + narrowing), casts forçados, `!` non-null assertion e supressões de warnings sem justificativa.
- Validar dados externos na fronteira (HTTP, arquivos, protocolo, banco, input do usuário) com tipos de erro/resultado claros; nunca engolir exceções.
- Preferir composição a herança profunda; nunca colocar lógica de negócio em componentes UI, callbacks de tela ou handlers de rede.
- Compartilhar contratos/especificações entre PC, Android, launcher e servidor sem duplicar validação, mantendo validação server-side autoritativa.
- **Contrato de cada domínio:** API pública mínima, tipos públicos em `types/`, dependências explícitas, `README.md` curto e testes de contrato quando crítico. Outros domínios só importam pela API pública, nunca arquivos internos arbitrários.

## Processo antes de codificar

1. Inspecionar estrutura atual e convenções do checkout.
2. Identificar domínio e linguagem.
3. Verificar se já existe arquivo/pasta central de tipos do domínio.
4. Mapear responsabilidade e dependências.
5. Propor mudança pequena.
6. Implementar sem refatoração massiva.
7. Rodar testes do domínio (em `test/`, conforme `mu-domain-organization-testing`) e build afetado (`mu-wsl-windows-build`).
8. Atualizar documentação e reportar arquivos alterados.

## Checklist de revisão antes de concluir

- [ ] Responsabilidade do domínio clara e sem duplicação de regra de negócio.
- [ ] Tipos relacionados centralizados no domínio, separando tipos públicos, internos, DTOs, entidades e UI.
- [ ] POO e SOLID aplicados pragmaticamente, sem classe gigante, função longa ou dependências circulares.
- [ ] Fronteiras externas validam dados e tratam erros explicitamente.
- [ ] Testes do domínio na pasta `test/` executados + lint/formatter/build no ambiente correto (WSL/Windows).
- [ ] Documentação atualizada, resultado real e limitações reportados.

## Referências detalhadas

- **Guia prático SOLID, convenções de tipagem por linguagem (TS/C++/C#/Kotlin), exemplo completo `patcher/` + `Patcher.types.ts` e tarefa inicial:** [padroes-exemplos.md](./references/padroes-exemplos.md)

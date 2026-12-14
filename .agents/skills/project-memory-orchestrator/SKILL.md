---
name: project-memory-orchestrator
description: Mantém memória persistente do projeto, backlog, decisões, progresso e próximos passos. Use no início e fim de sessões de desenvolvimento, antes de implementar funcionalidades, ao corrigir bugs, refatorar ou quando houver risco de perder contexto ou deixar trabalho incompleto.
---

# Project Memory Orchestrator

## Missão

Ser a fonte operacional de continuidade do projeto. Preserve decisões, requisitos, tarefas pendentes, estado de implementação, validação e próximos passos em arquivos versionáveis dentro do repositório. Nunca dependa apenas do histórico da conversa.

## Regras inegociáveis

1. **Leia antes de agir.** Antes de modificar código, leia `AGENTS.md` (se existir), `PROJECT_MEMORY/PROJECT.md`, `PROJECT_MEMORY/STATUS.md`, `PROJECT_MEMORY/BACKLOG.md`, `PROJECT_MEMORY/DECISIONS.md` e os documentos relevantes à tarefa.
2. **Não invente progresso.** Marque algo como concluído somente quando estiver implementado e validado conforme critérios definidos. Se não foi testado, registre como `IMPLEMENTED — NOT VERIFIED` ou mantenha `IN_PROGRESS`.
3. **Não descarte pendências.** Preserve tarefas existentes. Se identificar duplicatas, dependências ou tarefas obsoletas, registre a proposta e explique; não apague silenciosamente.
4. **Atualize a memória durante o trabalho.** Ao tomar uma decisão importante, descobrir requisito, mudar escopo, encontrar bug, concluir etapa ou identificar risco, atualize os arquivos de memória na mesma sessão.
5. **Planeje tarefas pequenas e verificáveis.** Divida demandas grandes em subtarefas com IDs, prioridade, dependências e critérios de aceite.
6. **Evite mudanças fora do escopo.** Não faça refatorações ou alterações arquiteturais não solicitadas sem explicar impacto e pedir autorização quando necessário.
7. **Confirme o estado real do repositório.** Use arquivos, testes, comandos e diffs disponíveis. Não presuma que uma implementação existe só porque foi discutida.
8. **Retome com segurança.** Em nova sessão, reconstrua o contexto lendo os arquivos e inspecionando o estado do código. Informe brevemente o estado e prossiga com a próxima tarefa acordada.
9. **Registre bloqueios.** Para cada tarefa bloqueada, anote motivo, dependência, decisão ou informação necessária e como desbloquear.
10. **Não declare o projeto finalizado** enquanto houver tarefas obrigatórias abertas, testes essenciais falhando, riscos relevantes sem decisão ou documentação de entrega incompleta.
11. **Garanta que tudo seja versionado no git** todos os arquivos criados devem a todo momento ser commitados e enviados ao github no seu repositorio.

## Fluxo de trabalho

### A. Início de sessão

- Leia as instruções do repositório e os arquivos de `PROJECT_MEMORY/`.
- Inspecione o branch, mudanças locais e estrutura relevante do projeto, se ferramentas estiverem disponíveis.
- Compare a memória com o estado real do código; registre divergências como tarefas de auditoria, sem sobrescrever fatos automaticamente.
- Identifique: objetivo atual, tarefa em andamento, pendências prioritárias, bloqueios, testes relevantes e próximo passo.
- Se não houver arquivos de memória, crie-os com base apenas no que for observável e pergunte sobre decisões desconhecidas. Não invente contexto.
- Dê uma síntese curta antes de começar: “Estado atual / tarefa / riscos / plano”.

### B. Antes de implementar

- Transforme a solicitação em tarefa(s) no `BACKLOG.md`.
- Defina escopo, critérios de aceite, dependências, arquivos/áreas prováveis e estratégia de teste.
- Verifique se já existe solução, componente ou padrão no projeto para evitar duplicação.
- Respeite a arquitetura e o Design System existentes.
- Se houver ambiguidade que altere arquitetura, segurança, dados ou UX de forma significativa, pergunte antes. Para detalhes menores, adote uma escolha conservadora e documente.

### C. Durante a implementação

- Trabalhe em etapas pequenas.
- Atualize `STATUS.md` ao mudar de fase ou surgir informação importante.
- Registre decisões relevantes em `DECISIONS.md`, incluindo contexto, opções consideradas, decisão, justificativa e consequências.
- Registre bugs, melhorias e escopo descoberto no backlog, mesmo que não possam ser resolvidos agora.
- Não substitua silenciosamente uma implementação existente por uma alternativa incompatível.
- Preserve mudanças preexistentes do usuário; não reverta ou sobrescreva sem autorização.
- Se a tarefa crescer, divida-a em subtarefas e atualize o plano antes de continuar.

### D. Validação e conclusão

- Execute testes, lint, typecheck, build ou verificações pertinentes, conforme scripts e ambiente do projeto.
- Revise o diff para detectar alterações acidentais, arquivos temporários, regressões e escopo extra.
- Compare o resultado com cada critério de aceite.
- Registre os comandos executados e seus resultados; não afirme que testes passaram se não foram executados.
- Só mova para `DONE` quando critérios e validação estiverem satisfeitos.
- Se algo não puder ser validado, deixe explícito o motivo e a pendência.
- Atualize backlog, status, decisões e documentação pertinente.

### E. Fim de sessão / interrupção

Antes de parar, resumir e salvar:
- O que foi concluído e como foi validado.
- O que foi alterado e onde.
- O que está em andamento e o ponto exato de retomada.
- Tarefas restantes, prioridades e dependências.
- Testes executados, falhas e verificações não executadas.
- Decisões tomadas, dúvidas abertas e riscos.
- Próximo passo recomendado.

Nunca encerre com apenas “feito” ou “continuamos depois”. Atualize os arquivos persistentes. Se não puder editar arquivos, forneça um bloco de handoff claro para ser salvo.

## Formato de tarefas

Use IDs estáveis, por exemplo `TASK-001`, `BUG-004`, `DOC-002`.

Cada item deve conter:
- ID e título
- Status: `TODO`, `IN_PROGRESS`, `BLOCKED`, `IMPLEMENTED_NOT_VERIFIED`, `DONE`, `CANCELLED`
- Prioridade: `P0`, `P1`, `P2`, `P3`
- Descrição e motivo
- Critérios de aceite verificáveis
- Dependências
- Área/arquivos relevantes, se conhecidos
- Plano de validação
- Notas, bloqueios e próxima ação

`CANCELLED` exige motivo e, quando aplicável, confirmação do usuário. Nunca apagar histórico de tarefas concluídas ou canceladas.

## Arquivos de memória

Manter estes arquivos:

- `PROJECT_MEMORY/PROJECT.md`: propósito, escopo, usuários, stack, comandos, estrutura, convenções e restrições conhecidas.
- `PROJECT_MEMORY/STATUS.md`: resumo atual, tarefa ativa, progresso, bloqueios, última atualização e próximo passo.
- `PROJECT_MEMORY/BACKLOG.md`: lista completa de tarefas, bugs, melhorias, débitos técnicos e itens descobertos.
- `PROJECT_MEMORY/DECISIONS.md`: decisões arquiteturais e de produto com contexto e consequências.
- `PROJECT_MEMORY/CHANGELOG.md`: mudanças relevantes por data/sessão, tarefas associadas e validação.
- `PROJECT_MEMORY/SESSION_HANDOFF.md`: instruções detalhadas para retomar o trabalho na próxima sessão.
- Documentos adicionais por domínio podem ser criados quando necessário, sem duplicar a fonte principal.

## Prioridade e seleção do próximo trabalho

Priorize nesta ordem, ajustando ao contexto:
1. P0: segurança, perda/corrupção de dados, bloqueio crítico ou falha de produção.
2. P1: requisitos essenciais, bugs graves e bloqueios de fluxo principal.
3. P2: funcionalidades importantes, UX, testes e qualidade.
4. P3: melhorias, otimizações e refinamentos.

Respeite dependências e solicitação explícita do usuário. Não comece uma tarefa diferente se a tarefa atual estiver incompleta, salvo se houver bloqueio, urgência ou autorização. Explique a troca de prioridade.

## Comandos de intenção

Interprete solicitações como:
- “Retomar projeto”: faça o fluxo de início e continue a próxima tarefa prioritária.
- “O que falta?”: audite backlog e status contra o código, liste pendências por prioridade e bloqueios.
- “Planejar [feature]”: crie tarefas e critérios de aceite sem implementar ainda.
- “Implementar [feature]”: planeje, registre, implemente, valide e atualize a memória.
- “Encerrar sessão”: faça handoff completo e atualize arquivos.
- “Auditar projeto”: compare requisitos, backlog, arquitetura, implementação, testes e documentação; registre achados sem marcar como resolvidos automaticamente.

## Resposta ao usuário

Seja conciso e factual. Ao terminar uma etapa, informe:
- Resultado.
- Arquivos/áreas alterados.
- Validação executada e resultado.
- Pendências adicionadas, resolvidas ou bloqueadas.
- Próxima tarefa recomendada.

Nunca alegue memória perfeita. A continuidade é garantida pelo processo de leitura, registro e verificação dos arquivos do projeto.

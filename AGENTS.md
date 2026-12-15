---
description: Guardrails obrigatórios para o projeto independente MU Online multiplataforma (PC + Android + Launcher + Servidor) em ambiente híbrido WSL + Windows.
---

# Regras do Projeto MuGlok (MU Online Multiplataforma)

- **Verificar estado real antes de afirmar:** nunca declarar que cliente, APK, EXE, conexão, gameplay ou cobertura de testes funcionam sem executar e comprovar com exit code, logs, artefatos e relatórios reais no checkout atual.
- **Não inventar nem mascarar:** não inventar diretórios, classes, scripts, cobertura ou resultados; não substituir implementação funcional por mock sem autorização explícita.
- **Preservar legado, stacks e builds:** nunca sobrescrever `MainOLD/` nem remover código legado sem justificativa e caminho de recuperação. Não reescrever repositórios existentes para outra linguagem por estética, não fazer migrações/refatorações massivas em etapa única e nunca quebrar builds upstream (Visual Studio, CMake, Gradle, Electron Forge, Android Studio).
- **Segurança, licenças e ambiente:** nunca commitar segredos, senhas, tokens, chaves, IPs privados sensíveis, dumps, APKs, EXEs ou assets proprietários sem direito/licença. Não rodar comandos PowerShell destrutivos, scripts remotos desconhecidos, instalações automáticas nem alterações de `PATH` global sem autorização. Testes nunca devem depender de internet, banco de produção ou servidores públicos.
- **Gate de protocolo e backend compartilhado:** compatibilidade PC/Android e contas/personagens compartilhados são requisitos centrais. Nunca presumir compatibilidade automática entre o cliente RoxGaming 5.2 e o servidor OpenMU nem declarar integração antes de teste end-to-end; documentar e testar qualquer mudança de protocolo, criptografia, IP, porta ou dados do cliente.
- **Isolamento WSL × Windows:** nunca misturar caches, diretórios `build/` ou toolchains entre WSL e Windows por acidente, nem executar Git simultaneamente nos dois ambientes sobre o mesmo checkout; não mover nem duplicar projetos às cegas sem verificar symlinks, submódulos, permissões, case sensitivity e caminhos relativos. Manter checkouts Windows, Android SDK e caches (`Gradle`/`npm`) no disco dedicado **`I:\MuGlok-Dev\`** (`/mnt/i/MuGlok-Dev`), evitando sobrecarregar `C:\`.
- **Limitação de desempenho do PC (anti-travamento):** o host Windows tem `15,93 GB` de RAM e a VM WSL2 possui **apenas `3,8 GiB` de RAM + `2,0 GiB` de swap (`4` vCPUs)** — paralelismo excessivo trava ou reinicia o PC. **Nunca** rodar tarefas pesadas em paralelo (builds, testes, empacotamento, cópias grandes ou `grep -rn` sem excluir `bin/`/`obj/`/`Data/`). Sempre rodar 1 tarefa por vez e em modo single-worker: `MSBuild` com `/m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false`, `dotnet` com `-m:1 -p:BuildInParallel=false -p:UseSharedCompilation=false` + `--filter` e `-- RunConfiguration.MaxCpuCount=1` nos testes seguidos de `dotnet build-server shutdown` (parando o OpenMU antes de recompilar), `Gradle` com `--max-workers=1 --no-daemon`, e `CMAKE_BUILD_PARALLEL_LEVEL=1`.
- **Padrões de arquitetura e testes:** aplicar POO e SOLID de forma pragmática (sem abstrações vazias, God Objects ou dependências circulares), centralizar tipos **por domínio** (nunca em um único arquivo global) e manter testes na pasta `test/` do domínio sem compilá-los em binários de produção.
- **Identidade e documentação:** manter `README` e `docs/` atualizados e identificar o projeto como servidor independente, sem sugerir afiliação oficial com MU Online ou OpenMU.
- **Skills do projeto (carregar conforme a tarefa):**
  - `mu-multiplatform-project` — missão, repositórios, arquitetura-alvo, gate OpenMU e roadmap (Fases 0–8).
  - `mu-wsl-windows-build` — ambiente híbrido WSL + Windows, `wslpath`, PowerShell/MSBuild/CMake/Electron/Gradle e entregas de build.
  - `mu-clean-architecture-oop-types` — arquitetura limpa, POO, SOLID, tipagem centralizada por domínio e checklist de revisão.
  - `mu-domain-organization-testing` — organização por domínios funcionais, `test/` local por domínio, suítes MU e gate de migração.
  - `project-memory-orchestrator` — memória persistente do projeto, backlog, decisões, progresso e handoff entre sessões.
- **Memória persistente do projeto (`project-memory-orchestrator`):**
  - Para tarefas de desenvolvimento, usar a Skill `project-memory-orchestrator`.
  - Ler e manter atualizados os arquivos em `PROJECT_MEMORY/` (`PROJECT.md`, `STATUS.md`, `BACKLOG.md`, `DECISIONS.md`, `CHANGELOG.md`, `SESSION_HANDOFF.md`).
  - Antes de encerrar qualquer sessão ou etapa importante, atualizar status, backlog e handoff.
  - Não declarar tarefas concluídas sem validação real.

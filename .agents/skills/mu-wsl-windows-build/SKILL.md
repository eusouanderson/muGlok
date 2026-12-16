---
name: mu-wsl-windows-build
description: >-
  Sistema adaptativo de build para desenvolver o projeto MU Online utilizando
  WSL2 e Windows. Detecta hardware, memória, CPU, toolchains e escolhe
  automaticamente o nível de paralelismo adequado para .NET/OpenMU, C++,
  CMake/Ninja, Visual Studio/MSBuild, Electron/Node e Android/Gradle/NDK.
  Prioriza velocidade com estabilidade, builds incrementais, caches persistentes
  e utilização inteligente dos recursos disponíveis.
---

# MU Online — Adaptive Build Environment (WSL + Windows)

## 1. Objetivo

O objetivo desta skill é maximizar a velocidade de compilação do projeto MU Online sem provocar travamentos, falta de memória ou instabilidade no computador.

O ambiente deve trabalhar com três princípios:

1. Aproveitar os recursos disponíveis em vez de limitar tudo a um worker.
2. Adaptar o paralelismo conforme memória e CPU disponíveis.
3. Preservar estabilidade durante tarefas pesadas, especialmente C++, Android e OpenMU.

**Regra principal:** não utilizar configurações excessivamente conservadoras quando existe capacidade disponível, mas nunca ultrapassar os limites seguros detectados.

## 2. Ambiente conhecido

Hardware de referência:

- CPU: Intel Core i7-9700.
- RAM: aproximadamente 16 GB.
- GPU: AMD Radeon RX 7600.
- WSL2: configuração anteriormente limitada a 4 vCPUs, 3,8 GiB RAM e 2 GiB de swap.
- Windows: sistema principal.
- WSL: ambiente de desenvolvimento Linux.

Esses valores são referências históricas e precisam ser confirmados durante a descoberta do ambiente.

A GPU não deve ser considerada um recurso de paralelismo para builds convencionais. Seu uso deve ser reservado a ferramentas que realmente utilizem aceleração gráfica.

## 3. Regra inicial: descobrir antes de compilar

Antes de qualquer build importante, verificar:

### Windows

- CPU e número de processadores lógicos.
- Memória RAM total e disponível.
- Memória comprometida e utilização atual.
- Disco disponível em I: e C:.
- Processos pesados em execução.
- Visual Studio e MSBuild disponíveis.
- CMake, Ninja e compiladores disponíveis.
- Node.js e npm disponíveis.
- Android SDK, NDK e Gradle disponíveis.

### WSL

Executar:

```bash
nproc
free -h
df -h
cat /proc/meminfo | head -20
```

Verificar:

```bash
which dotnet
which cmake
which ninja
which node
which npm
```

Identificar a configuração:

```bash
cat /proc/version
```

Não presumir que o ambiente Windows e o WSL possuem as mesmas ferramentas ou versões.

## 4. Sistema adaptativo de paralelismo

O número de workers deve ser calculado conforme a memória disponível e o tipo de compilação.

### Perfis de execução

| Perfil | Condição | Workers |
|---|---|---:|
| Conservador | RAM disponível abaixo de 3 GB | 1 |
| Equilibrado | RAM disponível entre 3 e 5 GB | 2 |
| Performance | RAM disponível entre 5 e 8 GB | 3 |
| Alto desempenho | RAM disponível acima de 8 GB | 4 |

Os valores representam limites iniciais, não garantias de segurança. A memória disponível deve ser reavaliada durante a execução.

### Limites por tecnologia

| Tecnologia | Workers iniciais | Limite padrão |
|---|---:|---:|
| .NET / OpenMU | 2 | 3 |
| MSBuild | 2 | 4 |
| CMake / Ninja | 2 | 3 |
| Gradle | 2 | 2 |
| NDK / C++ | 2 | 3 |
| Node / Electron | 1 | 2 |

Nunca somar os limites de tecnologias diferentes para executar builds pesados simultaneamente.

### Regras de proteção

- Se a RAM disponível ficar abaixo de 2 GB, não iniciar outra tarefa pesada.
- Se a memória disponível cair abaixo de 1,5 GB durante uma compilação, reduzir o paralelismo quando suportado ou interromper a tarefa com segurança.
- Se ocorrer paginação excessiva, reduzir workers.
- Se o computador começar a apresentar lentidão significativa, voltar ao perfil equilibrado.
- Não iniciar simultaneamente duas compilações pesadas.
- Manter servidores de desenvolvimento somente quando não prejudicarem a compilação.

## 5. Otimização do WSL2

O WSL deve possuir recursos suficientes para executar builds sem competir excessivamente com o Windows.

Avaliar uma configuração inicial de:

```ini
[wsl2]
memory=6GB
processors=4
swap=2GB
```

Local de configuração:

```text
%UserProfile%\.wslconfig
```

IMPORTANTE:

- Não sobrescrever configurações existentes sem inspecioná-las.
- Não aplicar automaticamente.
- Verificar a RAM disponível no Windows antes de recomendar alterações.
- Reservar memória suficiente para o Windows, ferramentas de desenvolvimento e demais aplicações.
- Aumentar a memória do WSL não significa que todos os builds devem consumir essa memória.
- Aplicar alterações somente após autorização do usuário.

Para verificar o estado:

```powershell
wsl --status
wsl --list --verbose
```

## 6. Otimização .NET / OpenMU

Priorizar builds incrementais.

Configuração padrão:

```bash
dotnet build \
  -m:2 \
  -p:BuildInParallel=true \
  -p:UseSharedCompilation=true \
  --no-restore
```

O `--no-restore` só deve ser utilizado quando as dependências já estiverem restauradas.

Regras:

- Utilizar 2 workers inicialmente.
- Permitir até 3 workers quando houver memória suficiente.
- Manter compilação compartilhada ativada para builds recorrentes.
- Não desativar o build incremental.
- Não executar restore desnecessariamente.
- Não desligar o build server após cada compilação.
- Encerrar servidores de compilação somente quando houver pressão de memória ou problemas de cache.

Quando necessário:

```bash
dotnet build-server shutdown
```

### Testes

Executar testes por domínio ou classe afetada.

```bash
dotnet test \
  --no-build \
  --no-restore \
  --filter "FullyQualifiedName~NomeDaClasse" \
  -- RunConfiguration.MaxCpuCount=2
```

Se houver alterações que afetem outros domínios, ampliar os testes progressivamente.

Nunca executar a suíte completa do OpenMU sem avaliar o tempo, a memória e o escopo necessário.

## 7. Otimização Visual Studio / MSBuild

Utilizar MSBuild nativo do Windows para projetos Windows.

Configuração padrão:

```powershell
MSBuild.exe projeto.sln `
  /m:2 `
  /p:BuildInParallel=true `
  /p:MultiProcessorCompilation=false
```

Regras:

- Começar com 2 workers.
- Aumentar para 3 ou 4 quando houver memória disponível.
- Não utilizar `/MP` indiscriminadamente.
- Evitar compilar soluções completas quando apenas um projeto precisa ser reconstruído.
- Preferir builds incrementais.
- Não executar rebuild sem necessidade.

Para projetos C++:

- Utilizar Release somente quando o objetivo for validar otimização de produção.
- Utilizar Debug durante desenvolvimento e investigação.
- Manter diretórios de build separados por configuração e toolchain.

## 8. Otimização CMake / Ninja / C++

Configuração padrão:

```bash
CMAKE_BUILD_PARALLEL_LEVEL=2 cmake --build build --parallel 2
```

Regras:

- Começar com 2 workers.
- Permitir até 3 quando a memória permitir.
- Não misturar cache CMake Windows e Linux.
- Não executar clean desnecessariamente.
- Preservar artefatos incrementais.
- Evitar reconstruir dependências que não foram modificadas.

Utilizar Ninja quando disponível e compatível com o projeto.

## 9. Otimização Android / Gradle / NDK

Android é uma das tarefas com maior potencial de consumo de memória.

Configuração inicial:

```properties
org.gradle.daemon=true
org.gradle.parallel=false
org.gradle.workers.max=2
org.gradle.caching=true
org.gradle.jvmargs=-Xmx2048m -XX:MaxMetaspaceSize=512m -Dfile.encoding=UTF-8
```

Regras:

- Manter Gradle Daemon habilitado para builds recorrentes.
- Utilizar cache de dependências.
- Utilizar no máximo 2 workers inicialmente.
- Evitar compilações Android simultâneas com OpenMU ou C++.
- Não utilizar `--no-daemon` por padrão.
- Não desabilitar cache incremental.
- Utilizar builds específicas para o módulo alterado.
- Limitar o paralelismo do NDK separadamente quando necessário.

Exemplo:

```bash
./gradlew assembleDebug \
  --max-workers=2 \
  --build-cache
```

Para NDK:

```bash
CMAKE_BUILD_PARALLEL_LEVEL=2
```

ou utilizar a configuração equivalente do toolchain.

Ajustar o heap JVM conforme a memória disponível. Não aumentar o heap sem verificar a RAM livre.

## 10. Node.js / Electron / Launcher

Priorizar Node.js nativo do Windows para empacotamento Windows.

Regras:

- Evitar reinstalar node_modules sem necessidade.
- Preservar cache npm.
- Preferir builds específicas por pacote.
- Evitar limpar caches antes de investigar erros.
- Não executar múltiplos empacotamentos simultaneamente.
- Separar desenvolvimento, build e distribuição.

Exemplo:

```powershell
npm ci
npm run build
```

Executar `npm ci` apenas quando necessário para sincronizar dependências com o lockfile.

## 11. Política de armazenamento

O disco C: possui espaço reduzido.

Nunca utilizar C: como destino principal de SDKs, checkouts ou caches pesados.

Utilizar:

```text
I:\MuGlok-Dev\
```

Estrutura:

```text
I:\MuGlok-Dev\
├── mu-glok\
├── mu-launcher\
├── _bundles\
├── Android\
│   └── Sdk\
└── caches\
    ├── gradle\
    ├── npm\
    ├── nuget\
    └── cmake\
```

No WSL:

```text
/mnt/i/MuGlok-Dev/
```

Configurações de referência:

```text
ANDROID_HOME=I:\MuGlok-Dev\Android\Sdk
ANDROID_SDK_ROOT=I:\MuGlok-Dev\Android\Sdk
GRADLE_USER_HOME=I:\MuGlok-Dev\caches\gradle
npm_config_cache=I:\MuGlok-Dev\caches\npm
```

Manter compatibilidade com os caminhos Android já existentes por meio de junctions NTFS, quando necessário.

Não mover ou excluir caches existentes sem verificar seu conteúdo e obter autorização.

## 12. Builds incrementais e reaproveitamento

A prioridade é evitar trabalho desnecessário.

Antes de recompilar:

1. Identificar quais arquivos foram modificados.
2. Identificar os projetos afetados.
3. Verificar dependências.
4. Verificar se os artefatos existentes podem ser reutilizados.
5. Executar o menor build que valide corretamente a alteração.

Proibido por padrão:

- Limpar todo o workspace.
- Excluir bin/obj sem motivo.
- Executar `gradle clean` rotineiramente.
- Apagar caches globais.
- Restaurar todas as dependências a cada build.
- Reconstruir projetos não afetados.

A limpeza deve ser direcionada e justificada.

## 13. Git e sincronização WSL / Windows

- Utilizar um único ambiente Git por checkout.
- Nunca executar Git simultaneamente nos dois ambientes.
- Verificar `git status` antes de sincronizar.
- Verificar ownership e `core.autocrlf`.
- Utilizar `wslpath -w` e `wslpath -u` para conversão de caminhos.
- Não compartilhar diretórios build entre Windows e Linux.
- Manter checkouts Windows em `I:\MuGlok-Dev\`.

## 14. Segurança e estabilidade

O agente deve:

- Evitar tarefas pesadas simultâneas.
- Não interromper processos sem identificar sua finalidade.
- Não apagar dados ou assets automaticamente.
- Não modificar PATH global sem autorização.
- Não instalar SDKs sem avaliar espaço e compatibilidade.
- Não executar scripts remotos desconhecidos.
- Preservar arquivos Data/ e recursos originais do MU Online.
- Verificar logs antes de repetir builds que falharam.

Se o computador apresentar instabilidade, voltar imediatamente ao perfil conservador.

## 15. Plano de implantação

### Fase A — Diagnóstico

Identificar:

- Hardware real.
- RAM disponível.
- Limites do WSL.
- Ferramentas e versões.
- Localização dos SDKs.
- Espaço em disco.
- Configuração de caches.

Gerar:

```text
docs/BUILD_ENVIRONMENT.md
```

Não modificar configurações nessa fase.

### Fase B — Benchmark controlado

Executar builds de referência:

1. OpenMU / .NET.
2. Launcher Windows.
3. Cliente C++ Windows.
4. APK Android.

Comparar:

- Tempo de compilação.
- Workers utilizados.
- RAM máxima consumida.
- CPU utilizada.
- Erros.
- Estabilidade.

Testar progressivamente 1, 2 e 3 workers quando aplicável.

Não executar benchmarks simultaneamente.

Gerar:

```text
docs/BUILD_BENCHMARK.md
```

### Fase C — Configuração otimizada

Com base nos benchmarks:

- Definir workers padrão.
- Ajustar limites do WSL, se autorizado.
- Configurar caches.
- Ajustar Gradle.
- Configurar wrappers de build.
- Documentar configurações finais.

### Fase D — Automação

Criar, quando apropriado:

```text
tools/
├── detect-build-environment.ps1
├── detect-build-environment.sh
├── build-windows.ps1
├── build-android.ps1
├── build-openmu.sh
└── build-client.sh
```

Os scripts devem detectar recursos e selecionar automaticamente o perfil de build.

Não duplicar lógica desnecessariamente.

## 16. Entrega obrigatória

Toda tarefa de build deve apresentar:

- Ambiente utilizado.
- Comando executado.
- Versões das ferramentas.
- Workers utilizados.
- Tempo total.
- RAM máxima observada, quando disponível.
- Código de saída.
- Caminho real do artefato.
- Validação realizada.
- Erros e próximos passos.

Diferenciar claramente:

- Compilado.
- Testado.
- Instalado.
- Executado.
- Validado em ambiente real.

## 17. Publicação obrigatória em GitHub Release

Toda build concluída e verificada deve ser publicada em GitHub Release, respeitando as exceções abaixo.

Antes de publicar:

1. Verificar o código de saída.
2. Verificar integridade e tamanho do artefato.
3. Validar APK com `apksigner verify`, quando aplicável.
4. Gerar SHA-256.

```bash
sha256sum artefato.apk > artefato.apk.sha256
```

Utilizar versões alpha incrementais:

```text
v0.1.0-alpha.N
```

Consultar:

```bash
gh release list
```

Publicar:

```bash
gh release create v0.1.0-alpha.N \
  artefato.apk \
  artefato.apk.sha256 \
  --prerelease \
  --title "Descrição da build" \
  --notes "Alterações, validação, SHA-256 e pendências."
```

Executar a partir da raiz do monorepo.

Verificar:

```bash
gh release view v0.1.0-alpha.N \
  --json tagName,isPrerelease,assets
```

Registrar a publicação em `PROJECT_MEMORY/`, atualizar changelog/backlog e realizar o commit correspondente.

Não publicar quando:

- A build falhar.
- O artefato não puder ser verificado.
- O usuário solicitar explicitamente que não seja publicada.
- Existirem segredos ou assets sem autorização de distribuição.

Histórico:

- v0.1.0-alpha.1 — bootstrap sem Data.
- v0.1.0-alpha.2 — bootstrap recompilado.
- v0.1.0-alpha.3 — completo com Data.
- v0.1.0-alpha.4 — correção visual Android.

## 18. Referências

Consultar:

- `./references/comandos-build.md`
- `docs/BUILD_ENVIRONMENT.md`
- `docs/BUILD_BENCHMARK.md`

Sempre priorizar dados reais do ambiente sobre valores históricos desta skill.

**Princípio final: utilizar o máximo de desempenho que o hardware suporta de maneira estável, sem sacrificar a integridade do projeto MU Online.**

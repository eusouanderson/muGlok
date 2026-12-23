---
name: mu-wsl-windows-build
description: >-
  Build adaptativo e econômico em tokens para MU Online (WSL2 + Windows).
  Ajusta paralelismo pela RAM livre real (sem travar o PC), prioriza loops
  incrementais rápidos (Android sem reempacotar Data/ no debug) e redireciona
  logs verbosos para arquivo com saída resumida.
---

# MU Online — Build Adaptativo + Economia de Tokens (WSL + Windows)

## 1. Princípios

1. **1 build pesado por vez** (nunca OpenMU + MSBuild + Gradle juntos).
2. **Paralelismo adaptativo pela RAM livre** — não travar em 1 worker quando há 6–9 GB livres.
3. **Prioridade `BelowNormal`** nos builds Windows (`start /b /belownormal`) para manter a UI responsiva.
4. **Economia de tokens:** logs longos sempre em arquivo; no contexto do agente só entram resumo, artefato, exit code e erros reais.

Host de referência: `i7-9700` (8 cores) / `15,93 GB` RAM / WSL2 `4 vCPUs, 3,8 GiB RAM + 2 GiB swap`. Sempre confirme valores reais antes de builds longos.

## 2. Tabela Adaptativa de Paralelismo

### Windows (MSBuild / NDK / Gradle / CMake / Node)

| Perfil | RAM livre | MSBuild | NDK C++ | Gradle | CMake | Daemon Gradle |
|---|---:|---:|---:|---:|---:|:---:|
| Alto | `≥ 8 GB` | `/m:4` | `-NativeJobs 3` | `--max-workers=2` | `--parallel 3` | ON |
| Performance | `5–8 GB` | `/m:3` | `-NativeJobs 2` | `--max-workers=2` | `--parallel 2` | ON |
| Equilibrado | `3–5 GB` | `/m:2` | `-NativeJobs 2` | `--max-workers=1` | `--parallel 2` | OFF (`--no-daemon`) |
| Conservador | `< 3 GB` | `/m:1` | `-NativeJobs 1` | `--max-workers=1` | `--parallel 1` | OFF (`--no-daemon`) |

### WSL2 (.NET / OpenMU / g++ offline)

| Perfil | RAM livre WSL (`MemAvailable`) | `dotnet build` | `dotnet test` | `g++` offline |
|---|---:|---:|---:|---:|
| Normal | `≥ 2,0 GiB` | `-m:2 -p:BuildInParallel=true` | `MaxCpuCount=1` + `--filter` | até `-j2` |
| Apertado | `< 2,0 GiB` | `-m:1 -p:BuildInParallel=false -p:UseSharedCompilation=false` | `MaxCpuCount=1` + `--filter` | `-j1` |

Regras de proteção:
- Não usar `/MP` irrestrito no MSVC (dispara N×M compiladores).
- Se RAM livre cair abaixo de `1,5 GB` durante um build, reduzir workers na próxima tentativa ou encerrar daemons (`gradlew --stop`, `dotnet build-server shutdown`).
- Parar o OpenMU antes de recompilar o servidor.
- **Nunca** misturar diretórios `build/` ou caches entre WSL e Windows.

## 3. Loop Rápido vs Build Completo

### Android (maior ganho de tempo)
- **Debug / iteração C++ ou Java (`Data/` já extraído no aparelho/emulador):**
  - Rodar `tools/build-android-apk-safe.ps1` **SEM** `-WithClientData` (APK ~5 MB).
  - `adb install -r` **preserva** `/data/data/com.roxgaming.mu/files/Data` → compila e instala em segundos em vez de 10 min.
- **Build Completo (`-WithClientData`):**
  - Usar somente na 1ª instalação limpa, quando `Data/` mudar ou para release final.
  - `app/build.gradle` faz `project.sync` incremental (sem `delete(generatedAssetsDir)`).
- **Daemon Gradle:** manter ligado enquanto estiver em sessão de debug Android com RAM `≥ 5 GB`; rodar `.\gradlew.bat --stop` ao encerrar a sessão ou se RAM apertar.
- **Auto-detecção:** `build-android-apk-safe.ps1` com defaults `-NativeJobs 0 -GradleWorkers 0` escolhe os workers e o uso do daemon automaticamente pela RAM livre.

### .NET / OpenMU
- Sempre compilar só o `.csproj` alterado com `--no-restore` (quando já restaurado).
- Testes sempre com `--no-build --no-restore --filter "FullyQualifiedName~<Alvo>"`.
- Usar `dotnet build-server shutdown` apenas quando houver pressão de memória ou ao finalizar a sessão.

### Visual Studio / MSBuild & CMake
- Compilar apenas o projeto/alvo afetado; nunca rodar `Rebuild`/`clean` sem motivo.
- Preferir testes C++ offline no WSL (`g++ -std=c++17`) em ~1s antes de disparar NDK ou MSBuild.

### Node / Electron
- Usar Node/npm nativos do Windows em `I:\MuGlok-Dev\mu-launcher` com `npm_config_cache=I:\MuGlok-Dev\caches\npm`.
- Não rodar `npm ci` sem mudança no lockfile.

## 4. Protocolo Obrigatório de Economia de Tokens

1. **Logs em arquivo + resumo curto:** redirecionar stdout/stderr de builds, syncs e testes longos para arquivo (`I:\MuGlok-Dev\logs\<nome>.log` ou `/tmp/<nome>.log`). Retornar ao contexto apenas: perfil, workers, tempo, exit code, caminho/tamanho do artefato e — **só se falhar** — linhas com erro/`FAILED` + últimas 25 linhas. **Proibido** despejar centenas de warnings do `clang++`/MSBuild/Gradle no chat.
2. **Encadear em 1 comando:** agrupar `sync + build + verify (apksigner/sha256)` em 1 única chamada (`&&` no bash, script `.ps1` no Windows) em vez de 4–5 turnos separados.
3. **Zero polling:** usar `NotificationTimeoutSeconds` realista (`300–600s`) e encerrar o turno aguardando a notificação reativa do sistema.
4. **Leituras cirúrgicas:** usar `grep -n` + `StartLine`/`EndLine` curtos em arquivos grandes; agrupar todas as leituras/edições independentes em paralelo no mesmo turno.
5. **Excluir ruído em buscas:** em `grep -rn`, sempre excluir `bin/`, `obj/`, `Data/`, `.cxx/`, `build/`, `node_modules/`.
6. **Sem releases intermediários:** publicar GitHub Release (`v0.1.0-alpha.N`) apenas em marcos validados, não em cada tentativa de debug.
7. **Respostas enxutas:** nunca re-resumir arquivos/logs já gravados; recomendar `/compact` quando a sessão ficar longa.

## 5. Armazenamento e Isolamento

Disco `C:` tem espaço reduzido; manter checkouts Windows, SDKs, caches e logs em `I:\MuGlok-Dev\`:
- `I:\MuGlok-Dev\mu-glok\` (mirror Windows)
- `I:\MuGlok-Dev\mu-launcher\`
- `I:\MuGlok-Dev\Android\Sdk\` (`ANDROID_HOME` / `ANDROID_SDK_ROOT`)
- `I:\MuGlok-Dev\caches\{gradle,npm,nuget,cmake}\`
- `I:\MuGlok-Dev\logs\` (logs de build para economia de tokens)

Git: 1 ambiente por checkout (nunca WSL e Windows simultâneos); sempre usar `< /dev/null` ao chamar `powershell.exe` do WSL.

## 6. Segurança e Entrega

- Nunca commitar `Data/`, `Main.exe`, `.apk`, `__pycache__/` ou segredos.
- Nunca modificar `MainOLD/`, `PATH` global ou junctions em `I:\MuGlok-Dev\run-pc-test\Data\*`.
- Entrega obrigatória de build (enxuta): ambiente, workers/perfil, tempo, exit code, artefato/SHA-256, validação (`compilado` vs `testado` vs `executado` vs `validado ao vivo`), próximo passo.
- Release GitHub (somente marcos validados e sem assets proprietários/segredos): checar `gh release list`, gerar `.sha256`, validar APK com `apksigner verify`, publicar `gh release create v0.1.0-alpha.N ... --prerelease` e atualizar `PROJECT_MEMORY/`.

## 7. Referências

- `./references/comandos-build.md` — receitas prontas (adaptativas e com log resumido).
- `tools/build-android-apk-safe.ps1` — build Android adaptativo (auto-workers + log em arquivo).


## 8. Tools

Estamos as dias trabalhando no projeto, identifique o que for muito repetitivo e crie scripts documentados de como utilizar para economizar processamento e tokens durante o desenvolvimeto.

## 9. Comandos (Execução pelo Agente com Economia de Tokens)

- **Executar diretamente:** o agente deve rodar os comandos de build, teste e deploy (`MSBuild`, `tools/build-android-apk-safe.ps1`, `adb.exe`, `apksigner.bat`) diretamente, sem repassar sequências de PowerShell ao usuário (evitando erros de `PATH`, parâmetros obrigatórios ou sintaxe).
- **Caminhos explícitos obrigatórios (não depender de `PATH` global):**
  - `adb.exe`: `I:\MuGlok-Dev\Android\Sdk\platform-tools\adb.exe`
  - `apksigner.bat`: localizar em `I:\MuGlok-Dev\Android\Sdk\build-tools\*\apksigner.bat`
  - Script Android: `I:\MuGlok-Dev\mu-glok\tools\build-android-apk-safe.ps1 -ProjectDir I:\MuGlok-Dev\mu-glok\client-crossplatform\android`
  - Ao chamar `powershell.exe` do WSL: sempre passar `-NoProfile -ExecutionPolicy Bypass` e `< /dev/null`; em builds Gradle a partir do WSL, preferir `-NoDaemon` para o interop não ficar preso em handles abertos do daemon.
- **Economia de tokens e estabilidade:** redirecionar logs verbosos para `I:\MuGlok-Dev\logs\<nome>.log`, imprimir apenas resumo curto (RAM livre, workers, tempo, exit code, artefato/SHA-256 e erros finais só se falhar), usar `NotificationTimeoutSeconds` sem polling e manter **1 build pesado por vez** (nunca MSBuild + Gradle em paralelo).
- **Exceção:** comandos que exijam interação do usuário (ex.: login/OTP, abrir emulador GUI ou upload muito grande opcional de release) podem ser repassados com caminho completo e testados em 1 linha cada.


## 10. MCPS 

Crie mcps quando precisar para economizar tokens, somente me especifique o porq criou esse mcp 
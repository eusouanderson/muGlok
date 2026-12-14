---
name: mu-wsl-windows-build
description: >-
  Runbook operacional para desenvolver o projeto MU Online no WSL no Windows,
  detectar toolchains Linux e Windows, e compilar/testar no Windows via PowerShell,
  CMD, Visual Studio/MSBuild, CMake, Node/npm (Electron) e Android Studio/Gradle/SDK/NDK.
  Use sempre que auditar o ambiente de build, compilar cliente Windows/Android ou
  empacotar o launcher a partir do WSL.
---

# Ambiente Híbrido WSL + Windows para MU Online

## Contexto e permissões

O usuário trabalha no **Windows com WSL instalado**. O workspace pode estar no filesystem Linux do WSL (ex.: `/home/...`) ou montado no Windows (`/mnt/c/...`).

O agente tem autorização para:
- Inspecionar e desenvolver no workspace disponível usando ferramentas Linux no WSL.
- Acionar ferramentas Windows quando necessário: `powershell.exe`/`pwsh.exe`, `cmd.exe`, Visual Studio/MSBuild, Windows CMake, Windows Node/npm, Android Studio/Gradle/SDK/NDK e ADB.
- Propor e executar builds Windows e Android após confirmar caminhos, ferramentas e dependências reais.
- Alternar entre Linux e Windows de forma explícita, sempre documentando onde cada comando roda.

**Regra inicial:** nunca presumir que ferramentas estão instaladas nem que binários Windows estão no `PATH` do WSL — detectar primeiro.

## Regras operacionais WSL × Windows

1. **WSL não é barreira:** se o toolchain Linux/WSL não for adequado, usar o toolchain Windows.
2. **Sem mistura acidental de toolchains:** CMake, compiladores, SDK, NDK, Node/npm e Gradle têm versões distintas entre WSL e Windows. Registrar o ambiente ativo e **nunca** compartilhar o mesmo diretório `build/` ou cache de CMake entre Linux e Windows.
3. **Build Windows nativo:** preferir Visual Studio/MSBuild ou CMake + toolchain Windows para projetos com `.sln`, `.vcxproj` ou dependências Windows. Para Electron Forge Windows, preferir Node/npm Windows.
4. **Build Android estável:** escolher **um** único ambiente por tentativa (Windows ou WSL) conforme SDK/NDK/ADB disponíveis; nunca misturar paths Windows (`C:\...`) e Linux (`/home/...`) sem conversão explícita via `wslpath`.
5. **Cuidado com `/mnt/c` e cópias:** builds C++/Gradle em `/mnt/c` podem ser mais lentos e sofrer com permissões/case sensitivity. Manter o código-fonte principal no WSL (`/home/bob/MuGlok`) e checkouts/builds/caches Windows em **`I:\MuGlok-Dev\`** (`/mnt/i/MuGlok-Dev`), documentando a sincronização.
6. **Política de Disco e Armazenamento no Windows (`I:\MuGlok-Dev\`):**
   - O disco `C:\` possui espaço reduzido (`~111 GB`); **nunca** criar checkouts Windows (`C:\dev`), SDKs, caches Gradle/npm/NuGet ou artefatos de build diretamente em `C:\` ou `%USERPROFILE%`.
   - Usar **`I:\MuGlok-Dev\`** (`465 GB` NTFS fixo, `/mnt/i/MuGlok-Dev` no WSL) para:
     - Checkouts/builds Windows: `I:\MuGlok-Dev\mu-glok` e `I:\MuGlok-Dev\mu-launcher`
     - Bundles de sincronização: `I:\MuGlok-Dev\_bundles`
     - Android SDK/NDK/CMake: `I:\MuGlok-Dev\Android\Sdk` (`ANDROID_HOME` e `ANDROID_SDK_ROOT`, mantendo junction NTFS de compatibilidade em `C:\Users\Administrador\AppData\Local\Android\Sdk`)
     - Caches Gradle e npm: `I:\MuGlok-Dev\caches\gradle` (`GRADLE_USER_HOME`, com junction em `C:\Users\Administrador\.gradle`) e `I:\MuGlok-Dev\caches\npm` (`npm_config_cache`).
   - Em builds NDK/C++ no Windows (host i7-9700 / `15,93 GB` RAM), sempre limitar paralelismo para evitar travamento/desligamento do PC: `$env:CMAKE_BUILD_PARALLEL_LEVEL = "2"` e `--max-workers=1`.
7. **PowerShell seguro:** usar quoting seguro, checar `$LASTEXITCODE`, nunca apagar/mover diretórios nem rodar scripts remotos desconhecidos sem confirmação.
8. **Assets:** não copiar, baixar nem commitar arquivos `Data/` automaticamente; confirmar localização, integridade e licença.

## Git e sincronização WSL/Windows

- Operar Git por **um único ambiente por checkout** para evitar conflitos de `core.autocrlf`, permissões, ownership e hooks.
- Se um checkout precisar ser acessado pelos dois lados, verificar `git status`, config e ownership antes de alterar.
- Nunca executar comandos Git simultaneamente no Windows e no WSL sobre o mesmo diretório.
- Converter paths WSL→Windows com `wslpath -w` (e inverso com `wslpath -u`); se algum toolchain Windows falhar com caminho UNC/WSL, usar checkout Windows dedicado e documentar a sincronização.

## Plano de ambiente por fases (resumo)

- **Ambiente Fase A — Descoberta:** detectar distro WSL, Windows, interop e toolchains disponíveis; gerar `docs/BUILD_ENVIRONMENT.md` sem instalar nada nem alterar `PATH` global sem autorização.
- **Ambiente Fase B — Builds de referência:** executar builds baseline de launcher Windows, cliente Windows (se suportado) e APK Android com outputs/caches separados e logs completos.
- **Ambiente Fase C — Automação:** criar `tools/build-windows.ps1`, `tools/build-android.ps1` e/ou wrappers WSL apenas depois de dominar os builds manuais.

## Entrega obrigatória em toda tarefa de build

Sempre reportar:
- **Ambiente usado:** WSL/Linux ou Windows.
- **Comando exato executado.**
- **Ferramentas e versões.**
- **Código de saída (`exit code`).**
- **Caminho real do artefato** (confirmando existência de `.exe`/`.apk`).
- **Status de validação:** apenas compilado ou testado/instalado.
- **Erros e próximos passos.**

## Publicação obrigatória em Release (regra permanente)

**Toda build concluída e verificada é publicada em GitHub Release** — não basta deixar o artefato local. Fluxo:

1. **Verificar antes de publicar:** exit code do build, assinatura/integridade do artefato (`apksigner verify` p/ APK, existência + tamanho) e gerar o `.sha256` ao lado (`sha256sum <artefato> > <artefato>.sha256`).
2. **Versionar como prerelease alpha incremental:** tag `v0.1.0-alpha.N` (N = último alpha + 1; conferir com `gh release list`), título descritivo curto, `--prerelease` para builds debug/alpha. Release (não-prerelease) só para build nomeado como estável pelo utilizador.
3. **Publicar com `gh` a partir da raiz do monorepo** (nunca de dentro de `/mnt/...`, senão o git discovery falha):
   ```bash
   gh release create v0.1.0-alpha.N <artefato> <artefato>.sha256 \
     --prerelease --title "..." --notes "..."
   ```
   Notas da release: o que mudou, como foi validado, tamanho + SHA-256 do artefato e pendências conhecidas (ex.: teste em aparelho, visual não confirmado).
4. **Conferir a publicação** com `gh release view v0.1.0-alpha.N --json tagName,isPrerelease,assets` (nomes/tamanhos dos assets) e reportar a **URL da release** ao utilizador junto do relatório de build.
5. **Registrar** a release no `PROJECT_MEMORY/` (CHANGELOG/BACKLOG da task) e commitar.

Exceções (registrar o motivo no relatório em vez de publicar): build falhou ou não foi verificável; utilizador pediu explicitamente para **não** publicar aquela build; artefato contém segredos/assets sem direito de distribuição confirmado (vale a regra 8 de Assets acima — nesse caso publicar só o tipo de build que o utilizador já autorizou, ex. APK com `Data/` nas releases full já aprovadas).

Histórico: `v0.1.0-alpha.1` (bootstrap sem Data), `v0.1.0-alpha.2` (bootstrap recompilado), `v0.1.0-alpha.3` (completo com Data), `v0.1.0-alpha.4` (fix visual Android).

## Referências detalhadas

- **Comandos prontos (detecção, PowerShell, `vswhere`/MSBuild, CMake Windows, Electron, Gradle Android), Fases A–C e prompt inicial:** [comandos-build.md](./references/comandos-build.md)

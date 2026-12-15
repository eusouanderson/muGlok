# Comandos e Receitas de Build (WSL + Windows)

## 1. Detectar ambiente WSL e interop Windows

No WSL/Linux:
```bash
uname -a
pwd
ls -la
command -v git cmake ninja java node npm gradle
```

Verificar acesso ao Windows a partir do WSL:
```bash
command -v powershell.exe || command -v pwsh.exe
command -v cmd.exe
ls /mnt/c 2>/dev/null
powershell.exe -NoProfile -Command '$PSVersionTable.PSVersion'
```

Conversão explícita de caminhos:
```bash
wslpath -w "$(pwd)"                        # WSL -> Windows
wslpath -u 'C:\Users\Public\Documents'     # Windows -> WSL
```

> Se `powershell.exe` falhar, investigar interop WSL e `PATH` Windows antes de sugerir reinstalações.

---

## 2. Invocar PowerShell a partir do WSL

Usar `pwsh.exe` se PowerShell 7 estiver instalado, ou `powershell.exe` para Windows PowerShell:
```bash
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(wslpath -w ./tools/build-windows.ps1)"
powershell.exe -NoProfile -Command 'Get-ChildItem Env:'
```

---

## 3. Visual Studio / MSBuild (Windows)

Localizar MSBuild via `vswhere.exe` (`C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe`):
```powershell
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
  $install = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath
  if ($install) {
    $msbuild = Join-Path $install 'MSBuild\Current\Bin\MSBuild.exe'
    Write-Output $msbuild
  }
}
```

Compilar solução (inspecionar `.sln` e `.vcxproj` antes — não presumir `Release|x64`):
```powershell
& $msbuild 'C:\caminho\para\Main.sln' /m:1 /p:BuildInParallel=false /p:MultiProcessorCompilation=false /p:Configuration=Release /p:Platform=x86
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
```

---

## 4. CMake nativo no Windows

Usar gerador/toolchain Windows em diretório `build-win` separado (nunca reutilizar cache do WSL):
```powershell
cmake -S 'C:\caminho\para\source' -B 'C:\caminho\para\build-win' -G 'Visual Studio 17 2022' -A x64
cmake --build 'C:\caminho\para\build-win' --config Release --parallel 1
```
Ajustar gerador, arquitetura, opções e diretórios conforme o `CMakeLists.txt` real.

---

## 5. Launcher Electron (Node/npm Windows)

Preferir Node/npm instalados no Windows para gerar artefatos Windows:
```powershell
Set-Location 'I:\MuGlok-Dev\mu-launcher'
$env:npm_config_cache = 'I:\MuGlok-Dev\caches\npm'
node --version
npm --version
npm test
npm run lint
$env:NODE_INSTALLER = 'npm'
$env:NODE_OPTIONS = '--openssl-legacy-provider'
npm run package
```
Inspecionar os scripts reais no `package.json` antes de executar (ex.: `npm run make`). Não alterar lockfile nem instalar dependências sem necessidade; não presumir que build Linux empacota corretamente instalador Windows no Electron Forge.

---

## 5.5. Servidor OpenMU (.NET no WSL — modo leve obrigatório)

Parar qualquer instância ativa do OpenMU antes de compilar e **sempre** limitar a 1 worker sem servidor compartilhado (WSL2 tem apenas `3,8 GiB` de RAM):
```bash
PATH="/home/bob/.dotnet:$PATH" dotnet build server-openmu/src/Startup/MUnique.OpenMU.Startup.csproj -c Release -m:1 -p:ci=true -p:BuildInParallel=false -p:UseSharedCompilation=false
PATH="/home/bob/.dotnet:$PATH" dotnet build-server shutdown
```
Para testar apenas o domínio/classe alterada (nunca rodar todos os testes da solução em paralelo):
```bash
PATH="/home/bob/.dotnet:$PATH" dotnet test server-openmu/tests/<ProjetoDeTeste>.csproj -c Release --no-restore -m:1 -p:ci=true -p:BuildInParallel=false -p:UseSharedCompilation=false --filter "FullyQualifiedName~<Filtro>" -- RunConfiguration.MaxCpuCount=1
PATH="/home/bob/.dotnet:$PATH" dotnet build-server shutdown
```

---

## 6. Build Android (Gradle)

Antes de rodar, inspecionar `gradlew`, `build.gradle`, `settings.gradle`, `gradle.properties`, `AndroidManifest.xml`, `CMakeLists.txt`, ABI e instruções do repo. Escolher um único ambiente por tentativa e registrar versões.

**Windows PowerShell (`I:\MuGlok-Dev\mu-glok`, modo leve para evitar sobrecarga):**
```powershell
$env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr'
$env:ANDROID_HOME = 'I:\MuGlok-Dev\Android\Sdk'
$env:ANDROID_SDK_ROOT = $env:ANDROID_HOME
$env:GRADLE_USER_HOME = 'I:\MuGlok-Dev\caches\gradle'
$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'
Set-Location 'I:\MuGlok-Dev\mu-glok\client-crossplatform\android'
.\gradlew.bat --no-daemon --console=plain --max-workers=1 assembleDebug "-PmuAutoSyncClientData=false" "-Pandroid.injected.build.abi=arm64-v8a"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
```

**WSL/Linux:**
```bash
cd android
./gradlew assembleDebug
```

Confirmar o artefato real na saída do Gradle (frequentemente `android/app/build/outputs/apk/debug/app-debug.apk`). Só usar `adb` se houver dispositivo/emulador conectado.

---

## 7. Plano de Ambiente Detalhado (Fases A–C)

### Ambiente Fase A — Descoberta
- Detectar distro WSL, versão Windows, paths e interop.
- Detectar Visual Studio, MSBuild, CMake, Windows Node/npm, Java, Android Studio/SDK/NDK, Git e ADB.
- Registrar `docs/BUILD_ENVIRONMENT.md` com caminhos e versões.
- Não instalar nada automaticamente nem alterar `PATH` global sem autorização.

### Ambiente Fase B — Builds de referência
- Build do launcher Electron para Windows usando Node/npm Windows.
- Build do cliente Windows com Visual Studio/MSBuild, se suportado.
- Build do APK com Gradle/Android toolchain no ambiente escolhido.
- Separar outputs e caches Linux/Windows; registrar comandos, logs, exit codes e caminhos de EXE/APK.

### Ambiente Fase C — Automação
- Criar scripts `tools/build-windows.ps1`, `tools/build-android.ps1` e/ou wrappers WSL somente após entender os builds manuais.
- Scripts devem validar pré-requisitos, imprimir versões das ferramentas, propagar exit code correto e não apagar builds/source.
- Documentar build local, troubleshooting e limpeza segura.

---

## 8. Primeira tarefa recomendada (Auditoria de Ambiente)

> "Estou trabalhando no Windows com WSL. Audite o ambiente e os dois repositórios do MU Online. Você pode desenvolver no WSL e, quando o build exigir ou for mais confiável, compilar/testar no Windows usando PowerShell, CMD, Visual Studio/MSBuild, CMake, Node/npm, Android Studio/Gradle/SDK/NDK ou outras ferramentas disponíveis. Detecte primeiro o que está instalado e os caminhos reais. Não modifique código na primeira etapa. Crie `docs/BUILD_ENVIRONMENT.md` com ferramentas, versões, comandos possíveis e recomendação de onde compilar cada componente. Depois proponha builds de baseline com logs e sem misturar caches ou toolchains."

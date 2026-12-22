# Comandos e Receitas de Build (Adaptativo + Baixo Custo de Tokens)

## 1. Checagem rápida (WSL + Windows em 1 chamada)

```bash
awk '/MemAvailable/{printf "WSL_AVAIL=%.2fGiB\n",$2/1048576}' /proc/meminfo && \
powershell.exe -NoProfile -Command '$os=Get-CimInstance Win32_OperatingSystem; $d=Get-PSDrive I; Write-Output ("WIN_FREE={0:N2}GB I_FREE={1:N1}GB" -f ($os.FreePhysicalMemory/1MB),($d.Free/1GB))' < /dev/null
```

Conversão de caminhos: `wslpath -w "<caminho>"` / `wslpath -u "<caminho>"`.

---

## 2. Android (APK Dev Rápido vs Full + Log Resumido)

O script `tools/build-android-apk-safe.ps1` auto-seleciona workers e daemon pela RAM livre e salva a saída verbosa em `I:\MuGlok-Dev\logs\android-build.log`, imprimindo só um resumo curto (~10 linhas).

**Loop rápido de debug (APK ~5 MB — preserva `Data/` já extraído no aparelho/emulador):**
```bash
powershell.exe -NoProfile -ExecutionPolicy Bypass \
  -File "I:\MuGlok-Dev\mu-glok\tools\build-android-apk-safe.ps1" \
  -ProjectDir "I:\MuGlok-Dev\mu-glok\client-crossplatform\android" < /dev/null
```

**Build completo (1ª instalação limpa, mudança em `Data/` ou release):**
```bash
powershell.exe -NoProfile -ExecutionPolicy Bypass \
  -File "I:\MuGlok-Dev\mu-glok\tools\build-android-apk-safe.ps1" \
  -ProjectDir "I:\MuGlok-Dev\mu-glok\client-crossplatform\android" \
  -WithClientData -ClientDataDir "I:\MuGlok-Dev\run-pc-test\Data" < /dev/null
```

Flags opcionais: `-NativeJobs N`, `-GradleWorkers N`, `-NoDaemon`, `-LogFile <path>`, `-Quiet:$false`.

Ao encerrar a sessão Android (ou se RAM < 3 GB):
```bash
powershell.exe -NoProfile -Command 'Set-Location I:\MuGlok-Dev\mu-glok\client-crossplatform\android; .\gradlew.bat --stop' < /dev/null
```

---

## 3. Visual Studio / MSBuild (Windows, com log resumido)

Usar `/m:4` (RAM ≥ 8 GB), `/m:3` (5–8 GB), `/m:2` (3–5 GB) ou `/m:1` (< 3 GB), prioridade `BelowNormal` e log em arquivo:
```powershell
$log = 'I:\MuGlok-Dev\logs\msbuild.log'
New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
$m = 3 # ajustar pela tabela da SKILL.md
& $msbuild 'I:\MuGlok-Dev\mu-glok\client-crossplatform\source\Main.sln' `
  /m:$m /p:BuildInParallel=true /p:MultiProcessorCompilation=false `
  /p:Configuration="Global Release" /p:Platform=x86 /v:minimal /nologo > $log 2>&1
$rc = $LASTEXITCODE
Write-Output "MSBUILD_EXIT=$rc LOG=$log"
if ($rc -ne 0) { Get-Content $log | Select-String 'error ' | Select-Object -Last 25 }
exit $rc
```

---

## 4. CMake / Ninja (Windows ou WSL — diretórios separados)

```bash
# Ajustar N pela tabela (2–3 se RAM livre >= 3 GB)
N=2
CMAKE_BUILD_PARALLEL_LEVEL=$N cmake --build build --parallel $N > /tmp/cmake-build.log 2>&1
rc=$?; echo "CMAKE_EXIT=$rc"
[ $rc -ne 0 ] && tail -n 30 /tmp/cmake-build.log
```

---

## 5. Servidor OpenMU (.NET no WSL — adaptativo + log resumido)

Parar o OpenMU antes de recompilar. Usar `-m:2` quando `MemAvailable >= 2,0 GiB` e `-m:1 -p:BuildInParallel=false -p:UseSharedCompilation=false` abaixo disso:
```bash
M=2 # usar 1 se MemAvailable < 2.0 GiB
PATH="/home/bob/.dotnet:$PATH" DOTNET_ROOT=/home/bob/.dotnet \
  dotnet build server-openmu/src/Startup/MUnique.OpenMU.Startup.csproj \
  -c Release --no-restore -m:$M -p:ci=true -v minimal > /tmp/openmu-build.log 2>&1
rc=$?; echo "DOTNET_EXIT=$rc"
[ $rc -ne 0 ] && grep -E "error |FAILED" /tmp/openmu-build.log | tail -n 25
```

Testes direcionados (nunca rodar a solução inteira):
```bash
PATH="/home/bob/.dotnet:$PATH" DOTNET_ROOT=/home/bob/.dotnet \
  dotnet test server-openmu/tests/<ProjetoDeTeste>.csproj \
  -c Release --no-build --no-restore --filter "FullyQualifiedName~<Filtro>" \
  -- RunConfiguration.MaxCpuCount=1 -v minimal > /tmp/openmu-test.log 2>&1
rc=$?; echo "TEST_EXIT=$rc"; tail -n 15 /tmp/openmu-test.log
```

Encerrar build server apenas sob pressão de memória ou ao fim da sessão:
`PATH="/home/bob/.dotnet:$PATH" dotnet build-server shutdown`

---

## 6. Launcher Electron (Node/npm Windows)

```powershell
Set-Location 'I:\MuGlok-Dev\mu-launcher'
$env:npm_config_cache = 'I:\MuGlok-Dev\caches\npm'
$env:NODE_OPTIONS = '--openssl-legacy-provider'
npm run build > 'I:\MuGlok-Dev\logs\launcher-build.log' 2>&1
Write-Output "LAUNCHER_EXIT=$LASTEXITCODE"
if ($LASTEXITCODE -ne 0) { Get-Content 'I:\MuGlok-Dev\logs\launcher-build.log' -Tail 30 }
```

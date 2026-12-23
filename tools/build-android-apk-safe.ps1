<#
.SYNOPSIS
  Builds the MuGlok debug APK on Windows adaptively without freezing the host
  and with quiet log redirection to minimize agent token usage.

.DESCRIPTION
  - Auto-selects NativeJobs, GradleWorkers, and daemon mode from free RAM
    (override any of them explicitly if needed).
  - Runs Gradle at BelowNormal priority so the desktop stays responsive.
  - Builds arm64-v8a only by default (use -Abis to add armeabi-v7a).
  - Redirects verbose Gradle/NDK output to -LogFile and prints a compact summary.
  - For fast C++/Java debug loops where Data/ is already extracted on the device,
    omit -WithClientData (~5 MB APK, `adb install -r` keeps files/Data intact).

.EXAMPLE
  # Fast debug loop (~5 MB APK, adaptive workers, quiet summary)
  powershell -ExecutionPolicy Bypass -File tools\build-android-apk-safe.ps1 -ProjectDir I:\MuGlok-Dev\mu-glok\client-crossplatform\android

  # Full APK with Data/ (first install, Data changes, or release)
  powershell -ExecutionPolicy Bypass -File tools\build-android-apk-safe.ps1 -ProjectDir I:\MuGlok-Dev\mu-glok\client-crossplatform\android -WithClientData
#>
param(
    [Parameter(Mandatory = $true)][string]$ProjectDir,
    [string]$Task = "assembleDebug",
    [string]$Abis = "arm64-v8a",
    # 0 = auto-detect from free RAM
    [int]$NativeJobs = 0,
    [int]$GradleWorkers = 0,
    [int]$MinFreeRamGB = 3,
    [int]$MinFreeDiskGB = 8,
    # Force --no-daemon (otherwise enabled automatically when free RAM >= 5 GB)
    [switch]$NoDaemon,
    # Include the full game Data/ in the APK (playable build, ~1.3 GB).
    # Omit for fast C++/Java iteration when Data/ is already extracted on device.
    [switch]$WithClientData,
    [string]$ClientDataDir = "I:\MuGlok-Dev\run-pc-test\Data",
    # Optional temporary ConnectServerHost/GameServerHost override injected into
    # assets/client_runtime.ini only during this build (original file restored after).
    [string]$ServerHost = "",
    # Redirect verbose output to file and print compact summary (saves tokens)
    [string]$LogFile = "I:\MuGlok-Dev\logs\android-build.log",
    [bool]$Quiet = $true
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path (Join-Path $ProjectDir "gradlew.bat"))) {
    throw "gradlew.bat not found in $ProjectDir"
}

$os = Get-CimInstance Win32_OperatingSystem
$freeRamGB = [math]::Round($os.FreePhysicalMemory / 1MB, 1)
$driveName = (Split-Path -Qualifier (Resolve-Path $ProjectDir)).TrimEnd(":")
$freeDiskGB = [math]::Round((Get-PSDrive $driveName).Free / 1GB, 1)

if ($freeRamGB -lt $MinFreeRamGB) {
    throw "Only $freeRamGB GB RAM free (< $MinFreeRamGB GB). Close heavy apps or run wsl --shutdown and retry."
}
if ($freeDiskGB -lt $MinFreeDiskGB) {
    throw "Only $freeDiskGB GB free on $driveName`: (< $MinFreeDiskGB GB)."
}

# Adaptive profile selection from free RAM
$profileName = "Custom"
if ($NativeJobs -le 0 -or $GradleWorkers -le 0) {
    if ($freeRamGB -ge 8.0) {
        $profileName = "Alto"
        if ($NativeJobs -le 0) { $NativeJobs = 3 }
        if ($GradleWorkers -le 0) { $GradleWorkers = 2 }
    } elseif ($freeRamGB -ge 5.0) {
        $profileName = "Performance"
        if ($NativeJobs -le 0) { $NativeJobs = 2 }
        if ($GradleWorkers -le 0) { $GradleWorkers = 2 }
    } elseif ($freeRamGB -ge 3.5) {
        $profileName = "Equilibrado"
        if ($NativeJobs -le 0) { $NativeJobs = 2 }
        if ($GradleWorkers -le 0) { $GradleWorkers = 1 }
    } else {
        $profileName = "Conservador"
        if ($NativeJobs -le 0) { $NativeJobs = 1 }
        if ($GradleWorkers -le 0) { $GradleWorkers = 1 }
    }
}

$useDaemon = (-not $NoDaemon) -and ($freeRamGB -ge 5.0)
$daemonFlag = if ($useDaemon) { "--daemon" } else { "--no-daemon" }
$modeLabel = if ($WithClientData) { "FULL(+Data)" } else { "DEV(sem Data)" }

Write-Host "Profile=$profileName Mode=$modeLabel FreeRAM=${freeRamGB}GB FreeDisk(${driveName}:)=${freeDiskGB}GB ABIs=$Abis NativeJobs=$NativeJobs GradleWorkers=$GradleWorkers Daemon=$useDaemon"

# Gradle 9.0-milestone-1 + AGP 8.13 only run on JDK 17..24. Pick a supported JDK
# and export JAVA_HOME for THIS process tree only (global PATH/JAVA_HOME untouched).
function Get-JdkMajor([string]$jdkDir) {
    $release = Join-Path $jdkDir "release"
    if (-not (Test-Path (Join-Path $jdkDir "bin\java.exe")) -or -not (Test-Path $release)) { return 0 }
    $line = Get-Content $release | Where-Object { $_ -match '^JAVA_VERSION=' } | Select-Object -First 1
    if ($line -match 'JAVA_VERSION="?(\d+)') { return [int]$Matches[1] }
    return 0
}

$candidates = @($env:JAVA_HOME)
$candidates += @(Get-ChildItem "C:\Program Files\Java", "C:\Program Files\Eclipse Adoptium", "C:\Program Files\Android\Android Studio" `
    -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match 'jdk|jbr' } | Sort-Object Name -Descending | ForEach-Object { $_.FullName })
$candidates += "C:\Program Files\Android\Android Studio\jbr"
$jdkHome = $candidates | Where-Object { $_ } | Where-Object { $m = Get-JdkMajor $_; $m -ge 17 -and $m -le 24 } | Select-Object -First 1
if (-not $jdkHome) {
    throw "No JDK 17..24 found. Install JDK 21 or point JAVA_HOME at one (JDK 26 is not supported by this Gradle)."
}
$env:JAVA_HOME = $jdkHome

$gradleArgs = @(
    $Task,
    $daemonFlag,
    "--max-workers=$GradleWorkers",
    "--console=plain",
    "-PmuAbis=$Abis",
    "-PmuNativeJobs=$NativeJobs"
)

if ($WithClientData) {
    if (-not (Test-Path (Join-Path $ClientDataDir "World1"))) {
        throw "Client Data dir not found or incomplete (expected World1 under it): $ClientDataDir"
    }
    if (-not (Test-Path (Join-Path $ClientDataDir "Configs\Configs.xtm"))) {
        throw "Client Data dir missing Configs\Configs.xtm (required by Android bootstrap): $ClientDataDir"
    }
    $gradleArgs += "-PmuAutoSyncClientData=true"
    $gradleArgs += "-PmuClientDataDir=$ClientDataDir"
} else {
    $gradleArgs += "-PmuAutoSyncClientData=false"
    # Work around AGP 8.13 incremental zip leaving 1.3 GB of orphan padding when assets shrink.
    $staleApk = Join-Path $ProjectDir "app\build\outputs\apk\debug\app-debug.apk"
    if (Test-Path $staleApk) {
        Remove-Item -Force $staleApk
    }
}

$logDir = Split-Path -Parent $LogFile
if ($logDir -and -not (Test-Path $logDir)) {
    New-Item -ItemType Directory -Force -Path $logDir | Out-Null
}

# Wrapper records the real gradlew exit code ("start /wait" can lose it) and runs
# below normal priority so the desktop remains responsive even with 2-3 workers.
$exitFile = Join-Path $env:TEMP "muglok-gradle-exit.txt"
$wrapper = Join-Path $env:TEMP "muglok-gradle-wrapper.cmd"
Remove-Item $exitFile -ErrorAction SilentlyContinue
if ($Quiet) {
    Remove-Item $LogFile -ErrorAction SilentlyContinue
    $cmdLine = "call gradlew.bat $($gradleArgs -join ' ') > `"$LogFile`" 2>&1"
} else {
    $cmdLine = "call gradlew.bat $($gradleArgs -join ' ')"
}
@(
    "@echo off",
    "cd /d `"$ProjectDir`"",
    $cmdLine,
    "set `"GRADLE_RC=%errorlevel%`"",
    "> `"$exitFile`" echo(%GRADLE_RC%"
) | Set-Content -Path $wrapper -Encoding ASCII

$runtimeIniPath = Join-Path $ProjectDir "app\src\main\assets\client_runtime.ini"
$runtimeIniBackup = $null
if ($ServerHost -and (Test-Path $runtimeIniPath)) {
    $runtimeIniBackup = Get-Content -Path $runtimeIniPath -Raw
    $patched = $runtimeIniBackup `
        -replace '(?m)^ConnectServerHost=.*$', "ConnectServerHost=$ServerHost" `
        -replace '(?m)^GameServerHost=.*$', "GameServerHost=$ServerHost"
    Set-Content -Path $runtimeIniPath -Value $patched -NoNewline
    Write-Host "Injected temporary ServerHost=$ServerHost into assets/client_runtime.ini (will restore on exit)."
}

try {
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    $proc = Start-Process -FilePath "cmd.exe" -ArgumentList "/c start /b /belownormal /wait cmd /c `"$wrapper`"" `
        -WorkingDirectory $ProjectDir -NoNewWindow -PassThru
    $null = $proc.Handle
    $proc.WaitForExit()
    $sw.Stop()
} finally {
    if ($null -ne $runtimeIniBackup) {
        Set-Content -Path $runtimeIniPath -Value $runtimeIniBackup -NoNewline
        Write-Host "Restored original assets/client_runtime.ini."
    }
}

$exitCode = 1
if (Test-Path $exitFile) {
    $parsed = 0
    if ([int]::TryParse((Get-Content $exitFile -Raw).Trim(), [ref]$parsed)) { $exitCode = $parsed }
}
Remove-Item $wrapper, $exitFile -ErrorAction SilentlyContinue

$elapsedSec = [math]::Round($sw.Elapsed.TotalSeconds, 1)
$apkPath = Join-Path $ProjectDir "app\build\outputs\apk\debug\app-debug.apk"
$apkInfo = if (Test-Path $apkPath) {
    $lenMB = [math]::Round((Get-Item $apkPath).Length / 1MB, 1)
    "$apkPath (${lenMB}MB)"
} else {
    "missing"
}

Write-Host "GRADLE_EXIT=$exitCode Elapsed=${elapsedSec}s JDK=$(Split-Path -Leaf $jdkHome) Log=$LogFile APK=$apkInfo"
if ($Quiet -and $exitCode -ne 0 -and (Test-Path $LogFile)) {
    Write-Host "--- ERRORS (filtered) ---"
    Select-String -Path $LogFile -Pattern 'error:|FAILED|What went wrong|Caused by:|ld\.lld:|undefined symbol' | Select-Object -Last 20 | ForEach-Object { $_.Line }
    Write-Host "--- LOG TAIL (25) ---"
    Get-Content $LogFile -Tail 25
}
exit $exitCode

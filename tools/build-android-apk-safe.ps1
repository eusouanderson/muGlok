<#
.SYNOPSIS
  Builds the MuGlok debug APK on Windows without freezing the machine.

.DESCRIPTION
  - Refuses to start when free RAM / disk are too low.
  - Runs Gradle at BelowNormal priority with bounded workers and native jobs.
  - Builds arm64-v8a only by default (use -Abis to add armeabi-v7a).
  - Does not touch PATH or global settings.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File tools\build-android-apk-safe.ps1 -ProjectDir I:\MuGlok-Dev\mu-glok\client-crossplatform\android
#>
param(
    [Parameter(Mandatory = $true)][string]$ProjectDir,
    [string]$Task = "assembleDebug",
    [string]$Abis = "arm64-v8a",
    [int]$NativeJobs = 2,
    [int]$GradleWorkers = 1,
    [int]$MinFreeRamGB = 5,
    [int]$MinFreeDiskGB = 8,
    # Include the full game Data/ in the APK (playable build, ~1 GB).
    # Without it the APK is the small bootstrap-only alpha (no assets/Data).
    [switch]$WithClientData,
    [string]$ClientDataDir = "I:\MuGlok-Dev\run-pc-test\Data"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path (Join-Path $ProjectDir "gradlew.bat"))) {
    throw "gradlew.bat not found in $ProjectDir"
}

$os = Get-CimInstance Win32_OperatingSystem
$freeRamGB = [math]::Round($os.FreePhysicalMemory / 1MB, 1)
$driveName = (Split-Path -Qualifier (Resolve-Path $ProjectDir)).TrimEnd(":")
$freeDiskGB = [math]::Round((Get-PSDrive $driveName).Free / 1GB, 1)
Write-Host "Free RAM: $freeRamGB GB | Free disk ($driveName`:): $freeDiskGB GB | ABIs: $Abis | native jobs: $NativeJobs"

if ($freeRamGB -lt $MinFreeRamGB) {
    throw "Only $freeRamGB GB RAM free (< $MinFreeRamGB GB). Close Android Studio/browser/WSL (wsl --shutdown) and retry."
}
if ($freeDiskGB -lt $MinFreeDiskGB) {
    throw "Only $freeDiskGB GB free on $driveName`: (< $MinFreeDiskGB GB)."
}

# Gradle 9.0-milestone-1 + AGP 8.13 only run on JDK 17..24. The first "java" on PATH may be
# a newer JDK (e.g. 26 -> "Unsupported class file major version 70"). Pick a supported JDK
# and export JAVA_HOME for THIS process tree only (global PATH/JAVA_HOME are untouched).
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
Write-Host "JAVA_HOME (this build only): $jdkHome"

$gradleArgs = @(
    $Task,
    "--no-daemon",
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
    Write-Host "Including client Data from: $ClientDataDir"
    $gradleArgs += "-PmuAutoSyncClientData=true"
    $gradleArgs += "-PmuClientDataDir=$ClientDataDir"
} else {
    $gradleArgs += "-PmuAutoSyncClientData=false"
}

# A tiny wrapper .cmd records the real gradlew exit code in a file: "start /wait" does not
# propagate it reliably (a failed build used to be reported as GRADLE_EXIT=0).
# "start /b /belownormal" makes java/ninja/clang inherit a low priority from the first instruction.
$exitFile = Join-Path $env:TEMP "muglok-gradle-exit.txt"
$wrapper = Join-Path $env:TEMP "muglok-gradle-wrapper.cmd"
Remove-Item $exitFile -ErrorAction SilentlyContinue
@(
    "@echo off",
    "cd /d `"$ProjectDir`"",
    "call gradlew.bat $($gradleArgs -join ' ')",
    "set `"GRADLE_RC=%errorlevel%`"",
    "> `"$exitFile`" echo(%GRADLE_RC%"
) | Set-Content -Path $wrapper -Encoding ASCII

$proc = Start-Process -FilePath "cmd.exe" -ArgumentList "/c start /b /belownormal /wait cmd /c `"$wrapper`"" `
    -WorkingDirectory $ProjectDir -NoNewWindow -PassThru
# WaitForExit() on this process only; "Start-Process -Wait" would also wait for long-lived daemons.
$null = $proc.Handle
$proc.WaitForExit()

$exitCode = 1
if (Test-Path $exitFile) {
    $parsed = 0
    if ([int]::TryParse((Get-Content $exitFile -Raw).Trim(), [ref]$parsed)) { $exitCode = $parsed }
}
Remove-Item $wrapper, $exitFile -ErrorAction SilentlyContinue
Write-Host "GRADLE_EXIT=$exitCode"
exit $exitCode

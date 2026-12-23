<#
.SYNOPSIS
  Configures idempotent Windows -> WSL2 port forwarding and Windows Firewall rules
  so a physical phone on the same LAN/Wi-Fi can connect to OpenMU (TCP 44405 / 45901).
#>
param(
    [int[]]$Ports = @(44405, 45901),
    [string]$WslIp = "",
    [string]$TestHost = ""
)

$ErrorActionPreference = "Stop"

if (-not $WslIp) {
    $raw = (wsl -e hostname -I 2>$null) -join " "
    $WslIp = ($raw -split '\s+' | Where-Object { $_ -match '^\d+\.\d+\.\d+\.\d+$' } | Select-Object -First 1)
}
if (-not $WslIp) {
    throw "Could not detect WSL2 IPv4 address. Pass -WslIp explicitly."
}

Write-Host "Detected WSL2 IP: $WslIp"

foreach ($port in $Ports) {
    netsh interface portproxy delete v4tov4 listenport=$port listenaddress=0.0.0.0 2>$null | Out-Null
    netsh interface portproxy add v4tov4 listenport=$port listenaddress=0.0.0.0 connectport=$port connectaddress=$WslIp | Out-Null

    $ruleName = "MuGlok OpenMU TCP $port"
    Remove-NetFirewallRule -DisplayName $ruleName -ErrorAction SilentlyContinue | Out-Null
    New-NetFirewallRule -DisplayName $ruleName -Direction Inbound -Action Allow -Protocol TCP -LocalPort $port -Profile Any | Out-Null
    Write-Host "Forward ready: 0.0.0.0:$port -> ${WslIp}:$port (Firewall rule: $ruleName)"
}

Write-Host "--- Active portproxy rules ---"
netsh interface portproxy show v4tov4

Write-Host "--- Windows LAN IPv4 addresses ---"
Get-NetIPAddress -AddressFamily IPv4 |
    Where-Object { $_.IPAddress -notlike "127.*" -and $_.IPAddress -notlike "169.254.*" -and $_.InterfaceAlias -notlike "*WSL*" -and $_.InterfaceAlias -notlike "*Loopback*" } |
    Select-Object InterfaceAlias, IPAddress | Format-Table -AutoSize

if ($TestHost) {
    foreach ($port in $Ports) {
        $res = Test-NetConnection -ComputerName $TestHost -Port $port -WarningAction SilentlyContinue
        Write-Host ("TCP_TEST ${TestHost}:$port => " + $res.TcpTestSucceeded)
    }
}

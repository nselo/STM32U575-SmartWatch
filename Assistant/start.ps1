$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$wifi=[Net.NetworkInformation.NetworkInterface]::GetAllNetworkInterfaces() |
    Where-Object { $_.NetworkInterfaceType -eq 'Wireless80211' -and $_.OperationalStatus -eq 'Up' -and $_.GetIPProperties().GatewayAddresses.Count -gt 0 } |
    Select-Object -First 1
$ip=$null
if($wifi){
    $ip=$wifi.GetIPProperties().UnicastAddresses |
        Where-Object {$_.Address.AddressFamily -eq 'InterNetwork'} |
        Select-Object -First 1 | ForEach-Object {$_.Address.IPAddressToString}
}
if(!$ip){$ip=Read-Host 'Enter PC LAN IPv4 address'}
if(!$ip -or $ip -notmatch '^\d{1,3}(\.\d{1,3}){3}$'){throw 'Invalid address'}
Write-Host "PC: $ip   Port: 8765"
if($env:DEEPSEEK_API_KEY){
    python relay.py --bind $ip
}else{
    Write-Host 'No API key. Starting offline demo.'
    python relay.py --demo --bind $ip
}

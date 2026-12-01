param(
    [ValidatePattern('^COM[1-9][0-9]*$')]
    [string]$Port,
    [string]$BridgeAddress,
    [ValidateRange(1, 65535)]
    [int]$BridgePort = 9120
)

$ErrorActionPreference = 'Stop'

function Read-BoardFrame($Serial, [string]$Type, [int]$Seconds) {
    $deadline = [DateTime]::UtcNow.AddSeconds($Seconds)
    while ([DateTime]::UtcNow -lt $deadline) {
        try { $line = $Serial.ReadLine() } catch [TimeoutException] { continue }
        if (!$line.StartsWith('{')) { continue }
        $frame = ConvertFrom-Json -InputObject $line -ErrorAction SilentlyContinue
        if ($frame.type -eq $Type) { return $frame }
    }
    throw "The knob did not respond to $Type. Make sure it is connected by a USB data cable."
}

if (!$Port) {
    $ports = @(Get-PnpDevice -Class Ports -PresentOnly | ForEach-Object {
        if ($_.InstanceId -like 'USB\VID_303A&PID_1001&MI_00\*' -and $_.FriendlyName -match '\((COM[1-9][0-9]*)\)') {
            $Matches[1]
        }
    })
    if ($ports.Count -ne 1) { throw 'Connect one ESP32 knob, or pass its COM port using -Port COM4.' }
    $Port = $ports[0]
}

if (!$BridgeAddress) {
    $addresses = @(Get-NetIPConfiguration | Where-Object IPv4DefaultGateway | ForEach-Object {
        $_.IPv4Address.IPAddress
    })
    if ($addresses.Count -eq 1) {
        $BridgeAddress = $addresses[0]
    } else {
        if ($addresses.Count) { Write-Host ('PC addresses: ' + ($addresses -join ', ')) }
        $BridgeAddress = Read-Host 'IPv4 address of this PC on the Wi-Fi network the knob will join'
    }
}
$parsedAddress = [System.Net.IPAddress]::None
if (![System.Net.IPAddress]::TryParse($BridgeAddress, [ref]$parsedAddress) -or
    $parsedAddress.AddressFamily -ne [System.Net.Sockets.AddressFamily]::InterNetwork -or
    [System.Net.IPAddress]::IsLoopback($parsedAddress) -or
    !(Get-NetIPAddress -AddressFamily IPv4 -IPAddress $parsedAddress.ToString() -ErrorAction SilentlyContinue)) {
    throw 'Use the IPv4 address of this PC on the same network as the knob.'
}

try { $health = Invoke-RestMethod "http://127.0.0.1:$BridgePort/health" -TimeoutSec 5 }
catch { throw 'Start the AgentDeck companion on this PC, then run pairing again.' }
$pairingToken = $health.pairingToken
if (!$pairingToken) { throw 'The local AgentDeck companion did not provide a pairing token.' }

$serial = [System.IO.Ports.SerialPort]::new($Port, 115200)
$serial.NewLine = "`n"
$serial.Encoding = [System.Text.Encoding]::UTF8
$serial.ReadTimeout = 500
$serial.WriteTimeout = 2000
try {
    $serial.Open()
    Start-Sleep -Seconds 4
    $serial.WriteLine('{"type":"device_info_request"}')
    $board = Read-BoardFrame $serial 'device_info' 6
    if ($board.board -ne 'jc3636k518') { throw "The USB device on $Port is not the AgentDeck gift knob." }

    $ssid = Read-Host 'Wi-Fi network name (2.4 GHz)'
    $password = [System.Net.NetworkCredential]::new('', (Read-Host 'Wi-Fi password' -AsSecureString)).Password
    if ([Text.Encoding]::UTF8.GetByteCount($ssid) -notin 1..32 -or
        ($password.Length -notin 8..63 -and $password -notmatch '^[0-9a-fA-F]{64}$')) {
        throw 'Enter a Wi-Fi name of 1 to 32 bytes and a valid WPA password.'
    }
    $payload = @{ type = 'wifi_provision'; ssid = $ssid; password = $password;
        bridgeIp = $parsedAddress.ToString(); bridgePort = $BridgePort; authToken = $pairingToken }
    $serial.WriteLine(($payload | ConvertTo-Json -Compress))
    $ack = Read-BoardFrame $serial 'wifi_provision_ack' 25
    if (!$ack.success -or !$ack.joined) { throw "The knob could not join Wi-Fi. $($ack.error)" }
    Write-Host "The knob joined Wi-Fi at $($ack.ip). Waiting for AgentDeck to connect."
} finally {
    $serial.Dispose()
    $health = $pairingToken = $password = $payload = $null
}

$deadline = [DateTime]::UtcNow.AddSeconds(45)
while ([DateTime]::UtcNow -lt $deadline) {
    $devices = Invoke-RestMethod "http://127.0.0.1:$BridgePort/devices" -TimeoutSec 4
    $connected = $devices.devices | Where-Object type -eq 'esp32-wifi' | ForEach-Object {
        $_.devices | Where-Object { $_.board -eq 'jc3636k518' -and $_.ip -eq $ack.ip -and !$_.stale }
    }
    if ($connected) {
        Write-Host 'AgentDeck is connected to the knob over Wi-Fi.'
        return
    }
    Start-Sleep -Seconds 2
}
throw 'The knob joined Wi-Fi but could not reach AgentDeck. Check that the PC and knob are on the same network and that Windows allows AgentDeck on that network.'

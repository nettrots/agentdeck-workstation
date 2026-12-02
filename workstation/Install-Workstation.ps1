#requires -Version 7.0
param([ValidateRange(1, 65535)][int]$CompanionPort = 9120,
      [ValidateRange(1, 65535)][int]$DashboardPort = 9251,
      [string]$WeatherCity,
      [ValidateRange(-90, 90)][double]$WeatherLatitude,
      [ValidateRange(-180, 180)][double]$WeatherLongitude)

$ErrorActionPreference = 'Stop'
if ($CompanionPort -eq $DashboardPort) { throw 'Choose different ports for AgentDeck and the Workstation dashboard.' }
if (($PSBoundParameters.ContainsKey('WeatherLatitude') -or $PSBoundParameters.ContainsKey('WeatherLongitude') -or $PSBoundParameters.ContainsKey('WeatherCity')) -and
    ([string]::IsNullOrWhiteSpace($WeatherCity) -or !$PSBoundParameters.ContainsKey('WeatherLatitude') -or !$PSBoundParameters.ContainsKey('WeatherLongitude'))) {
    throw 'Supply the weather city, latitude, and longitude together.'
}
$node = (Get-Command node.exe).Source
if ([int]((& $node --version).TrimStart('v').Split('.')[0]) -lt 22) { throw 'Install Node.js 22 or newer first.' }
$app = Join-Path $env:LOCALAPPDATA 'AgentDeckWorkstation'
$backup = Join-Path $app 'backups'
New-Item -ItemType Directory -Force -Path $app,$backup | Out-Null

function Write-JsonFile([string]$File, $Object) {
    $parent = Split-Path -Parent $File
    New-Item -ItemType Directory -Force -Path $parent | Out-Null
    $temporary = Join-Path $parent ([guid]::NewGuid().ToString() + '.tmp')
    [IO.File]::WriteAllText($temporary, ($Object | ConvertTo-Json -Depth 60))
    [IO.File]::Move($temporary, $File, $true)
}

$claudeFile = Join-Path $env:USERPROFILE '.claude\settings.json'
$claude = if (Test-Path -LiteralPath $claudeFile) { Get-Content -LiteralPath $claudeFile -Raw | ConvertFrom-Json -AsHashtable } else { @{} }
if (!$claude.hooks) { $claude.hooks = @{} }
$copilotFile = Join-Path $env:USERPROFILE '.copilot\hooks\agentdeck-workstation.json'
if (Test-Path -LiteralPath $copilotFile) {
    $existing = Get-Content -LiteralPath $copilotFile -Raw | ConvertFrom-Json -AsHashtable
    if (($existing.hooks.Values | ConvertTo-Json -Depth 10) -notmatch 'AgentDeckWorkstation') { throw 'The Copilot filename is already in use.' }
}
$source = Join-Path $app 'hook.cjs'
$claudeSource = $source.Replace('\','/')
$events = [ordered]@{ SessionStart='ready'; UserPromptSubmit='working'; PreToolUse='working'; PermissionRequest='waiting'; Stop='done'; SessionEnd='ended' }
foreach ($event in $events.Keys) {
    $command = 'node "' + $claudeSource + '" claude ' + $events[$event]
    $already = @($claude.hooks[$event] | ForEach-Object { $_.hooks } | Where-Object command -eq $command)
    if (!$already) { $claude.hooks[$event] = @($claude.hooks[$event] | Where-Object { $_ }) + @(@{hooks=@(@{type='command';command=$command;timeout=3})}) }
}

$copilot = @{ version=1; hooks=@{} }
$copilotEvents = [ordered]@{sessionStart='ready';userPromptSubmitted='working';preToolUse='working';permissionRequest='waiting';agentStop='done';sessionEnd='ended';errorOccurred='error'}
foreach ($event in $copilotEvents.Keys) {
    $command = "& '$($node.Replace("'","''"))' '$($source.Replace("'","''"))' copilot $($copilotEvents[$event])"
    $copilot.hooks[$event] = @(@{type='command';powershell=$command;timeoutSec=3})
}

$npm = (Get-Command npm.cmd).Source
& $npm install --prefix $app --no-fund --no-audit --save-exact serialport@13.0.0
if ($LASTEXITCODE) { throw 'Could not install the Windows USB driver package.' }

foreach ($file in @('server.cjs','orca.cjs','hook.cjs','dashboard.html','telemetry.cjs','usage.cjs','usb.cjs','bluetooth.js')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $app
}
$settingsFile = Join-Path $app 'settings.json'
$previous = if (Test-Path -LiteralPath $settingsFile) { Get-Content -LiteralPath $settingsFile -Raw | ConvertFrom-Json } else { $null }
$hookToken = if ($previous.hookToken) { $previous.hookToken } else { [guid]::NewGuid().ToString('N') + [guid]::NewGuid().ToString('N') }
$weather = $previous.weather
if ($WeatherCity) { $weather = @{name=$WeatherCity.Trim();latitude=$WeatherLatitude;longitude=$WeatherLongitude} }
Write-JsonFile $settingsFile @{companionPort=$CompanionPort;dashboardPort=$DashboardPort;hookToken=$hookToken;weather=$weather;orcaPath=$previous.orcaPath}
if ((Test-Path -LiteralPath $claudeFile) -and !(Test-Path -LiteralPath (Join-Path $backup 'Claude-settings.json'))) {
    Copy-Item -LiteralPath $claudeFile -Destination (Join-Path $backup 'Claude-settings.json')
}
Write-JsonFile $claudeFile $claude
Write-JsonFile $copilotFile $copilot
[IO.File]::WriteAllText((Join-Path $app 'Start Workstation.cmd'), "@echo off`r`n`"$node`" `"%~dp0server.cjs`" %*`r`n")
$edge = @(
    "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe",
    "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
) | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
if (-not $edge) { throw 'Microsoft Edge is required for the AgentDeck window.' }
$launch = Join-Path $app 'Launch-Workstation.ps1'
$launcher = @"
`$ErrorActionPreference = 'Stop'
`$listening = `$false
try {
    `$probe = New-Object System.Net.Sockets.TcpClient
    `$probe.Connect('127.0.0.1', $DashboardPort)
    `$listening = `$true
    `$probe.Close()
} catch { `$listening = `$false }
if (-not `$listening) {
    Start-Process -FilePath '$($node.Replace("'","''"))' -ArgumentList '$($app.Replace("'","''"))\server.cjs','USB' -WorkingDirectory '$($app.Replace("'","''"))' -WindowStyle Hidden
    `$deadline = (Get-Date).AddSeconds(12)
    do {
        Start-Sleep -Milliseconds 300
        try {
            `$probe = New-Object System.Net.Sockets.TcpClient
            `$probe.Connect('127.0.0.1', $DashboardPort)
            `$probe.Close()
            break
        } catch { }
    } while ((Get-Date) -lt `$deadline)
}
Start-Process -FilePath '$($edge.Replace("'","''"))' -ArgumentList '--app=http://127.0.0.1:$DashboardPort/','--window-size=460,740','--new-window'
"@
[IO.File]::WriteAllText($launch, $launcher)
$pwsh = (Get-Command pwsh.exe).Source
$vbs = Join-Path $app 'Launch-Workstation.vbs'
$inner = "`"$pwsh`" -NoProfile -WindowStyle Hidden -File `"$launch`""
$vbsText = 'CreateObject("Wscript.Shell").Run "' + $inner.Replace('"','""') + '", 0, False' + "`r`n"
[IO.File]::WriteAllText($vbs, $vbsText)
$taskName = 'AgentDeck Workstation'
$action = New-ScheduledTaskAction -Execute $node -Argument "`"$app\server.cjs`" USB" -WorkingDirectory $app
$trigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
$settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -MultipleInstances IgnoreNew -RestartCount 3 -RestartInterval (New-TimeSpan -Minutes 1) -ExecutionTimeLimit ([TimeSpan]::Zero)
Register-ScheduledTask -TaskName $taskName -Action $action -Trigger $trigger -Settings $settings -Force | Out-Null
$windowTrigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
$windowTrigger.Delay = 'PT8S'
$windowAction = New-ScheduledTaskAction -Execute $edge -Argument "--app=http://127.0.0.1:$DashboardPort/ --window-size=460,740 --new-window"
$windowSettings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -MultipleInstances IgnoreNew -ExecutionTimeLimit ([TimeSpan]::Zero)
Register-ScheduledTask -TaskName 'AgentDeck Workstation Window' -Action $windowAction -Trigger $windowTrigger -Settings $windowSettings -Force | Out-Null
$shortcutPath = Join-Path ([Environment]::GetFolderPath('Programs')) 'AgentDeck Workstation.lnk'
$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($shortcutPath)
$shortcut.TargetPath = $vbs
$shortcut.WorkingDirectory = $app
$shortcut.Description = 'Open the AgentDeck knob window'
$shortcut.Save()
$listening = $false
try {
    $probe = New-Object System.Net.Sockets.TcpClient
    $probe.Connect('127.0.0.1', $DashboardPort)
    $listening = $true
    $probe.Close()
} catch { $listening = $false }
if (-not $listening) { Start-ScheduledTask -TaskName $taskName }
Write-Output "Installed Claude and Copilot hooks for this Windows user. A small AgentDeck window opens at sign-in. Dashboard http://127.0.0.1:$DashboardPort"

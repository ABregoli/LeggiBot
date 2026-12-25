# Crea l'attività "LeggiBot" nell'Utilità di pianificazione:
# parte all'accesso dell'utente e poi ogni 4 ore.
# Uso:  powershell -ExecutionPolicy Bypass -File installa-attivita.ps1
#       powershell -ExecutionPolicy Bypass -File installa-attivita.ps1 -Rimuovi
param(
    [string]$Programma,
    [string]$Nome = "LeggiBot",
    [switch]$Rimuovi
)
$ErrorActionPreference = "Stop"

if ($Rimuovi) {
    Unregister-ScheduledTask -TaskName $Nome -Confirm:$false
    Write-Host "Attivita '$Nome' rimossa."
    return
}

if (-not $Programma) {
    # Lo script sta accanto all'eseguibile oppure in una sua sottocartella.
    $Programma = @("$PSScriptRoot\LeggiBot.exe", "$PSScriptRoot\..\LeggiBot.exe") |
        Where-Object { Test-Path $_ } | Select-Object -First 1
}
if (-not $Programma -or -not (Test-Path $Programma)) {
    throw "LeggiBot.exe non trovato. Indica il percorso con -Programma."
}
$Programma = (Resolve-Path $Programma).Path
$utente = [System.Security.Principal.WindowsIdentity]::GetCurrent().Name

$azione = New-ScheduledTaskAction -Execute $Programma -WorkingDirectory (Split-Path $Programma)
$accesso = New-ScheduledTaskTrigger -AtLogOn -User $utente
$accesso.Delay = "PT2M"   # lascia il tempo a rete e llama-server di partire
$ogni4ore = New-ScheduledTaskTrigger -Once -At (Get-Date).Date -RepetitionInterval (New-TimeSpan -Hours 4)

# Se il PC era spento all'orario previsto, parte appena possibile.
# Se un'esecuzione e' ancora in corso, quella nuova viene ignorata.
$opzioni = New-ScheduledTaskSettingsSet -StartWhenAvailable -MultipleInstances IgnoreNew `
    -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit (New-TimeSpan -Hours 12)

# Gira con i permessi normali dell'utente, solo quando ha fatto l'accesso.
$chi = New-ScheduledTaskPrincipal -UserId $utente -LogonType Interactive -RunLevel Limited

Register-ScheduledTask -TaskName $Nome -Action $azione -Trigger $accesso, $ogni4ore `
    -Settings $opzioni -Principal $chi -Force `
    -Description "Pubblica su Telegram le nuove leggi italiane" | Out-Null
Write-Host "Attivita '$Nome' creata: all'accesso e ogni 4 ore."

# Prova completa con Normattiva reale, IA finta e nessun invio.
param([Parameter(Mandatory)][string]$Programma, [string]$ServerIa = "$PSScriptRoot\server_finto.py")
$ErrorActionPreference = "Stop"
$PSNativeCommandUseErrorActionPreference = $false
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$cartella = Join-Path ([IO.Path]::GetTempPath()) "leggibot-prova"
Remove-Item $cartella -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory $cartella | Out-Null
$config = Join-Path $cartella "config.json"
'{"canale":"@prova","giorni":{"primo_avvio":25},"soglia_riepilogo":1000}' | Set-Content $config -Encoding utf8

function Esegui([string[]]$opzioni, [int]$atteso) {
    Write-Host "`n== LeggiBot $opzioni"
    $uscita = & $Programma --config $config @opzioni 2>&1 | Out-String
    Write-Host $uscita
    if ($LASTEXITCODE -ne $atteso) { throw "codice di uscita $LASTEXITCODE, atteso $atteso" }
    $uscita
}

$ia = Start-Process python -ArgumentList "`"$ServerIa`"" -PassThru -WindowStyle Hidden
try {
    Start-Sleep 3
    $prima = Esegui @("--solo-raccolta") 0
    if ($prima -notmatch "Nuovo atto") { throw "nessun atto raccolto" }
    $seconda = Esegui @("--solo-raccolta") 0
    if ($seconda -match "Nuovo atto") { throw "atti duplicati alla seconda raccolta" }

    $prova = Esegui @("--prova") 0
    foreach ($t in "Per chi:", "In vigore dal:", "Da verificare", "senza valore legale") {
        if ($prova -notmatch $t) { throw "manca '$t' nel messaggio" }
    }
    Esegui @("--stato") 0 | Out-Null

    # Token finto: la risposta 401 di Telegram dimostra che la connessione HTTPS funziona.
    $env:LEGGIBOT_TOKEN = "123456789:AAprovaprovaprovaprovaprovaprova12"
    $v = Esegui @("--verifica") 1
    if ($v -notmatch "Normattiva: raggiungibile") { throw "Normattiva non raggiungibile" }
    if ($v -notmatch "Telegram: 401") { throw "Telegram non raggiungibile in HTTPS" }
    if ($v -match "AAprova") { throw "il token compare nell'output" }
    if (Select-String -Path "$cartella\log\*" -Pattern "AAprova") { throw "il token compare nei log" }
} finally {
    Stop-Process -Id $ia.Id -ErrorAction SilentlyContinue
}
Write-Host "Prova reale riuscita"
# "--verifica" finisce con un errore voluto (token finto): non deve diventare l'esito della prova.
exit 0

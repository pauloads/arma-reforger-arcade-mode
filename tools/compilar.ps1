# Compila os scripts do ArcadeSkirmish sem abrir janela e mostra erros/avisos do mod.
# O Workbench sai sozinho (-wbSilent -exitAfterInit). O codigo de saida NAO indica falha: vale o log.
$g = "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger\addons"
$r = Split-Path $PSScriptRoot -Parent
$wb = "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger Tools\Workbench\ArmaReforgerWorkbenchSteamDiag.exe"
$logs = "$env:USERPROFILE\Documents\My Games\ArmaReforgerWorkbench\logs"
Start-Process $wb -ArgumentList "-addonsDir `"$g,$r`" -gproj `"$r\ArcadeSkirmish\addon.gproj`" -wbModule=ScriptEditor -validate -wbSilent -exitAfterInit" -Wait | Out-Null
$log = Join-Path (Get-ChildItem $logs -Directory | Sort-Object LastWriteTime | Select-Object -Last 1).FullName "console.log"
$lines = Get-Content $log | Select-String -Pattern 'SCRIPT +\(E\)|ARC/.*SCRIPT|scripts/Game/ARC/'
$lines | ForEach-Object { ($_.Line -replace '^\S+\s+','') } | Sort-Object -Unique
if (Get-Content $log | Select-String -Quiet "Can't compile") { "RESULTADO: FALHOU ($log)" } else { "RESULTADO: OK ($log)" }

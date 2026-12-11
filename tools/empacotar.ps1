# Regenera ArcadeSkirmish/resourceDatabase.rdb empacotando o addon numa pasta temporaria (descartada).
# Necessario depois de criar ou mudar recursos (.ent, .conf, .et, .layout, .meta, o .conf de entrada).
# O codigo de saida NAO indica falha: vale o log.
$g = "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger\addons"
$r = Split-Path $PSScriptRoot -Parent
$wb = "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger Tools\Workbench\ArmaReforgerWorkbenchSteamDiag.exe"
$logs = "$env:USERPROFILE\Documents\My Games\ArmaReforgerWorkbench\logs"
$out = Join-Path $env:TEMP "arc_pack"
if (Test-Path $out) { Remove-Item -Recurse -Force $out -Confirm:$false }
New-Item -ItemType Directory -Force $out | Out-Null
$before = (Get-Item "$r\ArcadeSkirmish\resourceDatabase.rdb").LastWriteTime
Start-Process $wb -ArgumentList "-addonsDir `"$g,$r`" -gproj `"$r\ArcadeSkirmish\addon.gproj`" -packAddon -packAddonDir `"$out`" -wbSilent -exitAfterInit" -Wait | Out-Null
$log = Join-Path (Get-ChildItem $logs -Directory | Sort-Object LastWriteTime | Select-Object -Last 1).FullName "console.log"
Get-Content $log | Select-String -Pattern '\(E\).*(ARC|ArcadeSkirmish)' | ForEach-Object { ($_.Line -replace '^\S+\s+','') } | Sort-Object -Unique
$after = (Get-Item "$r\ArcadeSkirmish\resourceDatabase.rdb").LastWriteTime
if ($after -gt $before) { "RESULTADO: OK (rdb atualizado; $log)" } else { "RESULTADO: rdb NAO mudou ($log)" }

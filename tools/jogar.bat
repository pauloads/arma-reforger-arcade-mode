@echo off
setlocal EnableDelayedExpansion
REM Abre o Arma Reforger com ArcadeSkirmish + CLD_RIS + todos os mods do Workshop.
REM CORE-T1. O CLD_RIS (03C0A75FF053944B) sai desta lista quando a etapa EM for aceita (LEG-T8).
set "WS=%USERPROFILE%\Documents\My Games\ArmaReforger\addons"
set "WB=%USERPROFILE%\Documents\My Games\ArmaReforgerWorkbench\addons"
set "REPO=%~dp0.."
REM CLD_RIS (03C0A75FF053944B) desativado durante o desenvolvimento (pedido do usuario, 06/12/2026), para evitar conflito de teclas.
set "LIST=C37777D48D50050B"
for /d %%D in ("%WS%\*_*") do (
  set "N=%%~nxD"
  set "G=!N:~-16!"
  set "LIST=!LIST!,!G!"
)
cd /d "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger"
REM Abre direto o cenario do mod (mods soltos nao aparecem no menu Cenarios).
start "" ArmaReforgerSteam.exe -arcDebug -addonsDir "%WS%,%WB%,%REPO%" -addons !LIST! -server "{7AF7686313EACDCF}worlds/ARC/ARC_Eden.ent"

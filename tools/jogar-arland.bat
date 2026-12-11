@echo off
REM E9 (RNF-08): abre o cenario de Arland. Argumentos extras passam adiante.
set "ARC_WORLD={19CC9BA11935A604}worlds/ARC/ARC_Arland.ent"
call "%~dp0jogar.bat" %*

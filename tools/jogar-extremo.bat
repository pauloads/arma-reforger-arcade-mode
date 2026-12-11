@echo off
REM E3: abre o jogo como o jogar.bat e inicia sozinho (sem a pagina) em intensidade extrema (teto 90, motorizados frequentes).
call "%~dp0jogar.bat" -arcAutoStart -arcIntensity 3

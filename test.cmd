@echo off
setlocal
node "%~dp0Tests\runner\run.cjs" %*
exit /b %errorlevel%

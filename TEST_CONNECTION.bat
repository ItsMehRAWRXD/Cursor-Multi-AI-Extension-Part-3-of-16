@echo off
echo Testing Multi-AI Server Connection...
echo.
curl -s http://localhost:3003/health
echo.
echo.
echo Available Services:
curl -s http://localhost:3003/services
echo.
timeout /t 3 /nobreak >nul

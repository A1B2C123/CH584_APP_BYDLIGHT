@echo off
echo Building OTA Pack Tool...
pip install pywebview pyinstaller -q
pyinstaller --onefile --windowed --name "OTA_Pack_Tool" --add-data "ui.html;." app.py
echo Done: dist\OTA_Pack_Tool.exe
pause

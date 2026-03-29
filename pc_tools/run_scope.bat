@echo off
echo ========================================
echo  QSPI Scope Simulator Launcher
echo  dsPIC33AK512MPS512 on Explorer 16/32
echo ========================================
echo.

REM Check if Python is installed
python --version >nul 2>&1
if errorlevel 1 (
    echo ERROR: Python is not installed or not in PATH
    echo Please install Python 3.8+ from https://python.org
    pause
    exit /b 1
)

REM Check if dependencies are installed
python -c "import serial, matplotlib, numpy" >nul 2>&1
if errorlevel 1 (
    echo Installing required Python packages...
    pip install -r requirements.txt
    if errorlevel 1 (
        echo ERROR: Failed to install dependencies
        pause
        exit /b 1
    )
)

echo Starting QSPI Scope Simulator...
echo.
echo Tips:
echo  - Connect Explorer 16/32 to USB
echo  - Select the correct COM port in the GUI
echo  - Press 'Connect' to start receiving data
echo  - Run tests on the board to capture waveforms
echo.

python qspi_scope_simulator.py %1 %2

pause

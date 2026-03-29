@echo off
echo ======================================
echo  Programming dsPIC33AK512MPS512
echo  Using PKOB4 Programmer
echo ======================================
echo.

set IPECMD="C:\Program Files\Microchip\MPLABX\v6.30\mplab_platform\mplab_ipe\ipecmd.exe"
set DEVICE=33AK512MPS512
set HEXFILE=dist\QSPI_33AK.hex

echo Device: %DEVICE%
echo HEX File: %HEXFILE%
echo.

echo Attempting to program with PKOB4...
%IPECMD% -P%DEVICE% -TPKOB4 -M -F%HEXFILE%

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo PKOB4 failed, trying PKOB...
    %IPECMD% -P%DEVICE% -TPKOB -M -F%HEXFILE%
)

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ======================================
    echo  Programming Failed
    echo ======================================
    echo.
    echo Please check:
    echo  1. Board is connected via USB
    echo  2. Board has power
    echo  3. Correct debug header is connected
    echo.
    echo Or use MPLAB IPE GUI instead:
    echo  1. Open MPLAB IPE
    echo  2. Device: dsPIC33AK512MPS512
    echo  3. Load: %HEXFILE%
    echo  4. Click Program
) else (
    echo.
    echo ======================================
    echo  Programming Successful!
    echo ======================================
)

pause

@echo off
REM Build script for QSPI_33AK project
REM For dsPIC33AK512MPS512 with XC-DSC compiler

echo ======================================
echo  QSPI Emulation Build Script
echo  Target: dsPIC33AK512MPS512
echo ======================================
echo.

REM Check if XC-DSC compiler is in PATH
where xc-dsc-gcc >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: xc-dsc-gcc not found in PATH
    echo Please ensure XC-DSC compiler is installed and added to PATH
    echo.
    echo Download from: https://www.microchip.com/mplab/compilers
    pause
    exit /b 1
)

REM Create directories
if not exist build mkdir build
if not exist dist mkdir dist

echo Compiling source files...
echo.

REM Compiler settings
set DEVICE=dsPIC33AK512MPS512
set DFP_PATH=C:/Users/i69379/.mchp_packs/Microchip/dsPIC33AK-MP_DFP/1.3.185/xc16
set INCLUDES=-I. -Imcc_generated_files -Imcc_generated_files/system -Imcc_generated_files/uart -Imcc_generated_files/timer -Imcc_generated_files/qspi
set CFLAGS=-mcpu=%DEVICE% -mdfp="%DFP_PATH%" %INCLUDES% -O1 -Wall -ffunction-sections -fdata-sections

REM Compile each source file
echo [1/8] Compiling main.c...
xc-dsc-gcc %CFLAGS% -c main.c -o build\main.o
if %ERRORLEVEL% NEQ 0 goto :error

echo [2/8] Compiling config_bits.c...
xc-dsc-gcc %CFLAGS% -c mcc_generated_files\system\src\config_bits.c -o build\config_bits.o
if %ERRORLEVEL% NEQ 0 goto :error

echo [3/8] Compiling clock.c...
xc-dsc-gcc %CFLAGS% -c mcc_generated_files\system\src\clock.c -o build\clock.o
if %ERRORLEVEL% NEQ 0 goto :error

echo [4/8] Compiling pins.c...
xc-dsc-gcc %CFLAGS% -c mcc_generated_files\system\src\pins.c -o build\pins.o
if %ERRORLEVEL% NEQ 0 goto :error

echo [5/8] Compiling system.c...
xc-dsc-gcc %CFLAGS% -c mcc_generated_files\system\src\system.c -o build\system.o
if %ERRORLEVEL% NEQ 0 goto :error

echo [6/8] Compiling uart1.c...
xc-dsc-gcc %CFLAGS% -c mcc_generated_files\uart\src\uart1.c -o build\uart1.o
if %ERRORLEVEL% NEQ 0 goto :error

echo [7/8] Compiling tmr1.c...
xc-dsc-gcc %CFLAGS% -c mcc_generated_files\timer\src\tmr1.c -o build\tmr1.o
if %ERRORLEVEL% NEQ 0 goto :error

echo [8/8] Compiling qspi_emu.c...
xc-dsc-gcc %CFLAGS% -c mcc_generated_files\qspi\src\qspi_emu.c -o build\qspi_emu.o
if %ERRORLEVEL% NEQ 0 goto :error

echo.
echo Linking...
set LDFLAGS=-mcpu=%DEVICE% -mdfp="%DFP_PATH%" -Wl,--gc-sections -Wl,--heap=512 -Wl,--stack=1024 -Wl,-Map=dist\QSPI_33AK.map -Wl,--report-mem
xc-dsc-gcc %LDFLAGS% build\main.o build\config_bits.o build\clock.o build\pins.o build\system.o build\uart1.o build\tmr1.o build\qspi_emu.o -o dist\QSPI_33AK.elf
if %ERRORLEVEL% NEQ 0 goto :error

echo.
echo Generating HEX file...
xc-dsc-objcopy -O ihex dist\QSPI_33AK.elf dist\QSPI_33AK.hex
if %ERRORLEVEL% NEQ 0 goto :error

echo.
echo ======================================
echo  BUILD SUCCESSFUL
echo ======================================
echo.
echo Output files:
echo   dist\QSPI_33AK.elf
echo   dist\QSPI_33AK.hex
echo   dist\QSPI_33AK.map
echo.
echo To program the device:
echo   ipecmd -PdsPIC33AK512MPS512 -TPPK5 -M -Fdist\QSPI_33AK.hex
echo.
goto :end

:error
echo.
echo ======================================
echo  BUILD FAILED
echo ======================================
echo.

:end
pause

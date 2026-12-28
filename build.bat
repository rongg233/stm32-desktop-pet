@echo off
if defined ARM_GCC_BIN set PATH=%ARM_GCC_BIN%;%PATH%
where arm-none-eabi-gcc >nul 2>nul
if errorlevel 1 (
    echo [ERROR] arm-none-eabi-gcc not found. Install xPack ARM GCC and add its bin folder to PATH,
    echo         or set ARM_GCC_BIN to that folder.
    exit /b 1
)
where mingw32-make >nul 2>nul
if errorlevel 1 (
    echo [ERROR] mingw32-make not found. Use Git Bash with make, or install MinGW-w64 make.
    exit /b 1
)
mingw32-make all

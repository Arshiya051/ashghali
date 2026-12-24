@echo off
setlocal EnableExtensions EnableDelayedExpansion
set "ROOT=%~dp0"

pushd "%ROOT%" || (
    echo [ERROR] Cannot access the game root folder: "%ROOT%"
    pause
    exit /b 1
)

echo Creating tool logs in:
echo "%ROOT%"
echo.

if exist "%ROOT%vmap4_extractor.exe" (
    echo [1/3] Running vmap4_extractor...
    > "%ROOT%vmap_extractor.log" echo [LOG-START] vmap4_extractor
    "%ROOT%vmap4_extractor.exe" -d "%ROOT%Data" >> "%ROOT%vmap_extractor.log" 2>&1
    >> "%ROOT%vmap_extractor.log" echo.
    >> "%ROOT%vmap_extractor.log" echo [LOG-EXIT-CODE] !ERRORLEVEL!
) else (
    > "%ROOT%vmap_extractor.log" echo [ERROR] vmap4_extractor.exe was not found beside this BAT file.
    echo [WARNING] vmap4_extractor.exe not found.
)

if exist "%ROOT%vmap4_assembler.exe" (
    echo [2/3] Running vmap4_assembler...
    > "%ROOT%vmap_assembler.log" echo [LOG-START] vmap4_assembler
    "%ROOT%vmap4_assembler.exe" Buildings vmaps >> "%ROOT%vmap_assembler.log" 2>&1
    >> "%ROOT%vmap_assembler.log" echo.
    >> "%ROOT%vmap_assembler.log" echo [LOG-EXIT-CODE] %ERRORLEVEL%
) else (
    > "%ROOT%vmap_assembler.log" echo [ERROR] vmap4_assembler.exe was not found beside this BAT file.
    echo [WARNING] vmap4_assembler.exe not found.
)

if exist "%ROOT%mmaps_generator.exe" (
    echo [3/3] Running mmaps_generator...
    > "%ROOT%mmaps_generator.log" echo [LOG-START] mmaps_generator
    "%ROOT%mmaps_generator.exe" --threads 3 >> "%ROOT%mmaps_generator.log" 2>&1
    >> "%ROOT%mmaps_generator.log" echo.
    >> "%ROOT%mmaps_generator.log" echo [LOG-EXIT-CODE] %ERRORLEVEL%
) else (
    > "%ROOT%mmaps_generator.log" echo [ERROR] mmaps_generator.exe was not found beside this BAT file.
    echo [WARNING] mmaps_generator.exe not found.
)

popd
echo.
echo Finished. Check the three .log files in:
echo "%ROOT%"
pause
endlocal

@echo off
setlocal EnableExtensions
cd /d "%~dp0"
where cmake >nul 2>&1 || (echo ERROR: Instala CMake 3.22 o superior y agregalo al PATH. & goto fail)
if not exist "CMakeLists.txt" (echo ERROR: Falta CMakeLists.txt. Extrae el ZIP completo. & goto fail)
set "JUCE_ARG=-DJUCE_DIR_LOCAL="
if exist "JUCE\CMakeLists.txt" (
  set "JUCE_ARG=-DJUCE_DIR_LOCAL=%CD%\JUCE"
) else (
  where git >nul 2>&1 || (echo ERROR: Instala Git o coloca JUCE 8.0.6 en la carpeta JUCE. & goto fail)
)
echo Configurando VST3 x64...
cmake -S . -B build-win -G "Visual Studio 17 2022" -A x64 -DBL82_OVERSAMPLING=4 "%JUCE_ARG%"
if errorlevel 1 goto fail
echo Compilando...
cmake --build build-win --config Release --target BrownLead82_VST3 bl82_core_tests
if errorlevel 1 goto fail
ctest --test-dir build-win -C Release --output-on-failure
if errorlevel 1 goto fail
set "BUNDLE=%CD%\build-win\BrownLead82_artefacts\Release\VST3\Brown Lead 82.vst3"
if not exist "%BUNDLE%\Contents\x86_64-win\Brown Lead 82.vst3" (echo ERROR: No se encontro el binario VST3 x64 esperado. & goto fail)
if not exist "Plugin" mkdir "Plugin"
robocopy "%BUNDLE%" "%CD%\Plugin\Brown Lead 82.vst3" /E >nul
if errorlevel 8 goto fail
echo.
echo Compilacion y pruebas del nucleo completadas.
echo Copia el paquete entero Plugin\Brown Lead 82.vst3 a:
echo C:\Program Files\Common Files\VST3\
echo La validacion dentro de FL Studio y pluginval sigue pendiente.
start "" explorer "%CD%\Plugin"
pause
exit /b 0
:fail
echo.
echo No se ha completado la compilacion. Revisa los errores anteriores.
pause
exit /b 1

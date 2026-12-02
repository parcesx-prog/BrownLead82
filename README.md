# BROWN LEAD 82 — 0.1.0 alpha
Instrumento original C++17/JUCE 8 inspirado en el lead de rock de 1982. No contiene audio de grabaciones comerciales, stems, muestras de terceros ni IR medidas de terceros. Los dos IR predeterminados se sintetizan en memoria. La distribución incluye fuente, no binarios de plugin.

## Estado de verificación
El núcleo C++ independiente compila y sus pruebas se ejecutaron en Linux con GCC 14.2.0. JUCE no estaba disponible en el entorno y GitHub no era accesible desde la máquina de compilación; la integración JUCE, VST3/AU, UI, latencia real, convolución y pluginval quedan sin ejecutar. No se afirma equivalencia tímbrica histórica ni seguridad RT certificada. El preset Beat It Solo es una aproximación artística; no una captura del equipo real. El nombre comercial es provisional y no ha pasado búsqueda de marcas.

## Árbol
```
CMakeLists.txt
Source/
  DSPCore.h          Voz, waveguide, articulaciones, amp, puerta, efectos/EQ
  Parameters.h       APVTS: 38 parámetros (35 continuos/discretos + 3 selectores)
  Cabinet.h          Dos convoluciones JUCE, IR sintéticas o WAV propios
  PluginProcessor.h/.cpp  MIDI, preparación, cadena DSP, presets, persistencia
  PluginEditor.h/.cpp     Perillas, pestañas, selector de técnica, nivel e IR
Tests/CoreTests.cpp  Pruebas del núcleo independiente
docs/
  architecture.md
  parameters.csv
  recording.md
  validation.md
  historical.md
  core-test-results.txt
```

## Compilación (Windows / FL Studio)
1. Instalar Visual Studio 2022 con Desktop development with C++, Windows SDK, CMake >=3.22 y Git. Ejecutar en Developer PowerShell x64. Se requiere conexión a GitHub para FetchContent o un checkout local JUCE 8.0.6.
2. Descomprimir el ZIP y abrir la terminal en la carpeta que contiene CMakeLists.txt.
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBL82_OVERSAMPLING=4
cmake --build build --config Release --target BrownLead82_VST3
```
Para compilar con JUCE local añadir `-DJUCE_DIR_LOCAL=C:/SDK/JUCE`. Para 8x usar otro directorio `-B build8 -DBL82_OVERSAMPLING=8`. El bundle esperado se ubica bajo `build/BrownLead82_artefacts/Release/VST3/`.
3. Copiar el bundle entero Brown Lead 82.vst3 a `C:\Program Files\Common Files\VST3\` (puede requerir permisos). En FL Studio abrir Options > Manage plugins > Find installed plugins, agregar como instrumento y dibujar MIDI. Los nombres de menú pueden variar según versión.
4. Seleccionar preset Beat It Solo para lead o desactivar Mono legato para acordes. Usar CC1 para vibrato y pitch bend de ±12 semitonos en el preset. No usar otro efecto de distorsión obligatorio.

## macOS / Linux
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBL82_AU=ON # AU solo en macOS
cmake --build build --config Release --target BrownLead82_VST3
# macOS, opcional: cmake --build build --config Release --target BrownLead82_AU
# standalone: cmake --build build --config Release --target BrownLead82_Standalone
```
macOS requiere Xcode y SDK; Linux requiere dependencias de JUCE (ALSA, X11, freetype/fontconfig, OpenGL, etc., según distribución). Consultar https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md o documentación JUCE. En builds multi-config se usa --config Release. AU requiere validación adicional y eventual firma/notarización para distribución.

## Núcleo independiente (sin JUCE)
```sh
cmake -S . -B core-build -DBL82_CORE_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build core-build --config Release
ctest --test-dir core-build -C Release --output-on-failure
```

## Uso de IR propias
Cargar Close IR WAV / Room IR WAV en el editor: mono recomendado (si estéreo se usa el canal izquierdo), máximo 2 s, 8–192 kHz, finitas, no silenciosas. Los archivos se leen exclusivamente en prepareToPlay; después de seleccionarlos, guardar el proyecto y reabrir la instancia/proyecto o reiniciar el motor de audio para aplicarlos. No se intercambian IR en caliente. Default IRs vuelve a las sintéticas tras reinicializar. Los archivos deben permanecer en sus rutas originales; el estado guarda rutas absolutas, no audio. Si no son válidos se usa el IR sintético y aparece un aviso. Alinear previamente las capturas y recortar silencio inicial indeseado.

## Distribución
Revisar licencia JUCE 8 y los requisitos de distribución VST3/AU vigentes antes de distribuir comercialmente. No se concede licencia de nombres de terceros ni del material musical original. Los nombres de los presets son referencias descriptivas solicitadas. No se incluye música de Beat It. Los IR sintéticos son parte del algoritmo original.

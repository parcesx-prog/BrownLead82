# Plan de pruebas / criterios de aceptación

Estado: solo se ejecutó CoreTests.cpp (ver core-test-results.txt). La prueba usa 4 evaluaciones de amp por muestra con entrada mantenida; NO mide un oversampler real ni la caja/host. Cuenta llamadas a new/new[] ordinario del núcleo durante el bucle, no malloc/allocaciones alineadas/SDK. El tiempo de CPU es orientativo de esta máquina y no extrapolable al DAW.

| ID | Procedimiento | Aceptación | Estado |
|---|---|---|---|
| T01 | Compilar núcleo C++17 y CTest | éxito | ejecutado |
| T02 | 8 voces, 44.1/48/88.2/96 kHz, note-off, legato, CC64, 10 articulaciones | finito, pico <=1, voz liberada | ejecutado en núcleo |
| T03 | Compilar VST3 4x y 8x, Debug/Release; AU macOS opcional | sin errores | pendiente |
| T04 | Bloques 1, 16, 32, 64, 128, 256, 512, 1024, 4096; cambios SR; bloques mayores que prepare | no crash/NaN/denormal o corrupción | pendiente |
| T05 | Impulso de prueba en ruta linealizada, medir PDC y comparar getLatencySamples; prueba MIDI onset aparte | latencia DSP <10 ms, PDC correcto | pendiente |
| T06 | Reproducir 8 voces + FX durante 60 s con buffer 64/128, medir promedio y p99 tiempo de callback | p99 <80% de duración de bloque, sin xruns; objetivo medio <25% de un núcleo | pendiente |
| T07 | Instrumentar new/delete/malloc y mutex en callback, cambios de parámetros, MIDI denso, presets, carga estado en host | cero asignaciones/locks en render, sin deadlock | parcial, núcleo únicamente |
| T08 | Sinusoides 1, 3, 6, 9 kHz, amp fuerte, comparar 4x/8x con render 32x de referencia, FFT ventana Hann; medir energía no armónica/alias | objetivo residual alias <−60 dBc en condiciones nominales; elegir 8x si mejora | pendiente |
| T09 | MIDI escala E2–E6, medir autocorrelación/FFT en sustain, bends y slides | objetivo afinación ±10 cents sustain, bend ±15 cents, sin saltos | pendiente |
| T10 | Impulsos close/room propios; comparar convolución offline, latencia, IR inválidos y estado restaurado | error RMS <−80 dBFS para caso lineal, fallback visible | pendiente |
| T11 | Automatización gain/variac/eq/FX extrema; silencio prolongado y cambios de sample rate | sin clics inaceptables, sin inestabilidad | pendiente |
| T12 | A/B DI propio reamplificado vs modelo tocando frases originales; igualar loudness ±0.5 dB | escucha ciega, evaluar sustain, ataque, sag, medios; no hay resultado preasignado | pendiente |
| T13 | Guardar/cargar estado; abrir/cerrar UI y múltiples instancias; FL Studio y otro host | parámetros restaurados, IR externos ubicables | pendiente |
| T14 | pluginval strictness 5 y luego 10, repetir 3 veces | sin fallos/crashes | pendiente |

## Comandos
Descargar pluginval desde https://github.com/Tracktion/pluginval/releases y ejecutar desde terminal (ajustar ruta y versión):
```
pluginval --strictness-level 5 --validate "path/to/Brown Lead 82.vst3"
pluginval --strictness-level 10 --validate "path/to/Brown Lead 82.vst3"
```
Las versiones nuevas ofrecen `pluginval validate --strictness-level 10 ...`; consultar --help. En macOS AU: `auval -v aumu Bl82 BrLx` (verificar IDs registrados con auval -a).

## Métrica de latencia
L_ms = 1000 * N_lat / Fs. Umbral <441 muestras a 44.1k, <480 a 48k, <882 a 88.2k, <960 a 96k. Ejemplo 32 muestras a 48k son 0.667 ms; es ejemplo matemático, no resultado del plugin. Aparte medir latencia real de tecla a audio (driver/buffer/host) mediante loopback. Probar impulso en build instrumental de DSP, pues un instrumento MIDI no acepta audio de entrada.

## A/B
Referencia propia DI + reamp y/o grabación autorizada de notas equivalentes (no stems originales). Escucha con nivel igualado, aleatorizar A/B, medir spectral centroid, 2–4 kHz, THD, crest factor, ataque 10–90%, T20/T60 y dinámica de picking. Ajustar parámetros sin sobreajustar a una frase. El usuario no ha proporcionado su referencia, por lo tanto no hay comparación sonora realizada.

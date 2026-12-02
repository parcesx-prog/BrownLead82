# Guía de grabación DI (calibración y futuro sampler híbrido)
El motor actual no importa samples DI; estos archivos permiten calibrar el modelo y preparar una futura versión híbrida. No grabar ni extraer el solo comercial: tocar notas/ejercicios originales.

## Cadena y captura
- Guitarra de puente humbucker, cuerdas nuevas (.009–.042 o .010–.046 como punto de partida, no dato histórico), afinación E2 A2 D3 G3 B3 E4. Registrar modelo, escala, altura de pastilla, calibre, temperatura, púa y material. Afinar a A4=440 y revisar entonación.
- DI: guitarra -> entrada Hi-Z de interfaz (~1 MΩ) o DI activa -> pre limpio -> DAW. Sin compresión, gate, amp simulador, reverb, normalización ni efectos. Grabar mono PCM 24 bit / 96 kHz (48 kHz también válido), picos aprox. -12 a -6 dBFS, margen anticlipping. Grabar 5 s de ruido y calibración A4. No usar micro para DI.
- Reamp paralelo opcional: DI -> caja reamp -> amp propio -> caja -> dinámico cardioide (estilo SM57), 1–3 cm de rejilla, borde de cúpula a 0–30 grados. Room a 1–2 m, posición fija. Usar mismo reloj, registrar offset/posición/volumen. No conectar salida de potencia a una interfaz: carga reactiva/atenuador compatible o caja adecuada. Nivel seguro para oído.
- IR propias: sweep logarítmico 20 Hz–20 kHz a nivel moderado y etapa limpia, deconvolución inversa, recorte 45–200 ms close y 100–500 ms room, preservar fase relativa. Excluir distorsión y ruido; evitar normalizar close/room independientemente si se requiere relación física de niveles (plugin normaliza IR externas individualmente). Preparar WAV mono de máximo 2 s.

## Matriz de tomas
49 notas E2–E6, 6 capas (velocities de referencia 20, 40, 60, 80, 100, 120), 4 round robin. Las velocities son etiquetas; grabar intensidad real con púa consistente. Grabar por cuerda y posición cuando se busca realismo de digitación; la cifra mínima siguiente es por pitch, no por cada posición posible.

| Articulación | Notas | Capas | RR | Tomas mínimas |
|---|---:|---:|---:|---:|
| Pick sustain | 49 | 6 | 4 | 1176 |
| Palm mute | 49 | 6 | 4 | 1176 |
| Hammer-on | 49 | 3 | 3 | 441 |
| Pull-off | 49 | 3 | 3 | 441 |
| Tap | 49 | 3 | 3 | 441 |
| Pinch | 49 | 3 | 3 | 441 |
| Release | 49 | 3 | 2 | 294 |
| TOTAL base | | | | 4410 |

Hammer/pull requieren nota precedente (intervalo ±1/2/3 semitonos y misma cuerda), restringir notas extremas a posiciones físicamente realizables. Para intervalos múltiples, multiplicar las filas correspondientes por el número de intervalos grabados, no asumir 4410 es cobertura exhaustiva. Añadir slides de ±2/5/12 semitonos, bends +1/+2/+3, vibrato estrecho/ancho, dive por −5/−12 y trinos a tres velocidades; registrar desde qué cuerda y posición. Por cada DI se puede capturar close/room como pistas sincronizadas. Para calibración inicial bastan 12 notas representativas x 3 intensidades x 2 RR por pick, mute y tap (216 tomas), más releases/bends de prueba.

## Edición
Sustain 5–8 s o hasta extinción, releases 0.5–1 s; conservar ataque y 10–30 ms pre-roll. No cortar a ciegas por cruces cero: alinear fase y onsets, conservar transitorios. Si se usan loops en versión futura, cruzar 20–80 ms en zonas estables y evaluar clics, comb filtering y modulación. Mantener ganancia relativa de capas; no normalizar cada muestra individualmente.

## Nomenclatura
`BL82_DI_BR_S06_F00_N040_V080_R03_PICK.wav` (S=cuerda, F=traste, N=nota MIDI, V=capa, R=round robin). Ejemplo transición: `BL82_DI_BR_S02_F08_N067_V080_R01_HO_FROM065.wav`. Para close/room sustituir DI por CL/RM. CSV manifest: file, articulation, midi, string, fret, sourceMidi, velocity, rr, sr, onsetSamples, loopStart, loopEnd, gainDb, notes.

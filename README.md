# MelodyForge (todo en uno)

Todo el plugin esta en UN solo archivo: `Source/MelodyForge.cpp`
(escalas, motor, banco de timbres, sintetizador, exportacion MIDI/WAV y GUI).

## Que incluye
- Modos: Trap/R&B, Trap Dark, Drill, Reggaeton, Hip-Hop, Lo-Fi (cada uno con su rango de BPM).
- GENERATE: melodia + acordes + bajo nuevos al instante (semilla aleatoria y BPM dentro del rango del modo).
- Escala: botones MINOR / MAJOR, mas 19 escalas y 12 tonicas.
- 12 presets y banco de 16 timbres (bells, plucks, leads, keys, synth, pads). Selector con flechas < > para Chord y Melody.
- Softness (knob) y volumen por capa (Chord y Melody), densidad de la melodia.
- Piano roll con capas de colores (melodia amarilla, acordes, bajo) y playhead.
- PLAY/STOP interno y reproduccion con el transporte del DAW.
- MIDI: 3 pistas (Melody, Chords, Bass). WAV: audio terminado 24 bit.
  En ambos botones: clic = guardar archivo, arrastrar = soltar directo en el DAW.

## Compilar con GitHub (sin instalar nada)
1. Crea un repositorio en GitHub y sube TODO el contenido de esta carpeta (incluida la carpeta oculta `.github`).
2. Pestana **Actions**: espera "Build MelodyForge" (primera vez ~10-15 min) o pulsa **Run workflow**.
3. Descarga el artifact **MelodyForge-Windows**.
4. Copia la carpeta `MelodyForge.vst3` a `C:\Program Files\Common Files\VST3`.
5. Reescanea plugins en tu DAW; se carga como instrumento.

Si el build marca error, copia el mensaje del log y pegalo en el chat.

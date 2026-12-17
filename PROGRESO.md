# Progreso

## Hecho (v0.3.0)
- Time L/R (ms) y figuras 1/64T a 2 compases; sincronia BPM, Host o MS; Tap
- Dual, Ping Pong, inversion de fase L/R, Feedback, Dry/Wet, Output, medidor
- HiPass, LoPass y Link; modulacion (Depth, Rate); LoFi; color analogico 1-4
- 6 presets (menu de la interfaz), interfaz clasica (madera, marfil, vumetro) redimensionable
- Archivos: Source/DelayEngine.h (sonido), Source/Timing.h (figuras y Tap),
  Source/Plugin*.{h,cpp}, tests/

## Verificado
- tests/DelayTests.cpp en Linux y Windows
- pluginval nivel 5 en Windows
- Instalador (installer/LaPautaDelay.iss): instalacion silenciosa comprobada en CI; sin firma digital
- Capturas de la interfaz en la rama `capturas`

## Falta
- Probarlo en un DAW: sonido, Tap, sincronia con el tempo, tamano de ventana
- Las figuras asumen compas de 4/4; las que pasan de 12 s se parten a la mitad

## Siguiente paso
Ajustar segun la prueba en el DAW en `fase-1` y pasarlo a `main`.

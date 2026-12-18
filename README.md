# Ultra Delay Gil (VST3)

Delay VST3 hecho con JUCE 8 (C++17).

## Parámetros
| Control | Función |
|---|---|
| NOTE + SYNC | Valor de nota sincronizado al tempo del DAW (1/32 … 1/1, tresillos y con puntillo; por defecto 1/8D) |
| TIME | Tiempo en ms (activo cuando SYNC está apagado) |
| FEEDBACK | Repeticiones (0–100 %) |
| MIX | Seco / húmedo |
| TONE | Filtro paso bajo en el feedback |
| LOW CUT | Filtro paso alto en el feedback |
| WOBBLE | Modulación tipo cinta |
| DUCK | Baja las repeticiones mientras suena la señal de entrada |
| STYLE A / STYLE B + MORPH | Dos "sabores" (ping-pong, saturación, difusión, velocidad de wobble, color del tono) que se mezclan con MORPH |
| Presets (< >) | Init, Hook Halo, Infinite Ooze, Tape Echo, Dub Chamber, Ping Pong Glass, Slapback |
| GUIDE | Ayuda en pantalla |

Pantalla: arrastra el punto = tiempo + feedback · rueda = mix · doble clic = reset.

## Compilar

Necesitas: CMake 3.22+, Git y un compilador C++17
(Windows: Visual Studio 2022 con "Desktop development with C++" · macOS: Xcode · Linux: gcc + libs de JUCE).

```
cd UltraDelayGil
cmake -B build -G "Visual Studio 17 2022"      # (en macOS/Linux: cmake -B build)
cmake --build build --config Release
```

El VST3 queda en:
`build/UltraDelayGil_artefacts/Release/VST3/Ultra Delay Gil.vst3`

Cópialo a `C:\Program Files\Common Files\VST3\` y en FL Studio haz
*Options > Manage plugins > Find plugins* (o "Verify plugins").
La primera compilación descarga JUCE automáticamente (necesita internet).

## Forma más simple (sin instalar nada): GitHub Actions
1. Crea una cuenta gratis en github.com y un repositorio nuevo (privado está bien).
2. Sube TODO el contenido de esta carpeta (incluida la carpeta oculta `.github`).
3. Entra a la pestaña **Actions**, espera a que termine "Build Ultra Delay Gil" (unos 10 min).
4. Abre esa ejecución y descarga **Ultra-Delay-Gil-VST3** (abajo, en Artifacts).
5. Descomprime y copia `Ultra Delay Gil.vst3` a `C:\Program Files\Common Files\VST3\`.
6. En FL Studio: Options > Manage plugins > Find plugins.

# DioGain VST3 – rama de compilación aislada

Proyecto independiente de **Dioalex Music Tools**. Esta rama **no modifica main** del repositorio `navaja`. Se usa como entorno temporal de GitHub Actions hasta disponer de un repositorio dedicado a DioGain.

- `diogain-source.tar.gz`: código fuente de DioGain v1.0 (CMake, Source y Tests).
- `.github/workflows/build-vst3.yml`: compilación en macOS universal (Intel/Apple Silicon) y Windows x64.
- Los binarios estarán en **Actions → ejecución → Artifacts**, si las compilaciones se completan correctamente.

GitHub descarga JUCE 8.0.16-security durante la configuración. El proyecto mide el audio y no cambia su señal.

La validación final deberá hacerse dentro de un DAW y en los equipos de destino.

# SatEqCompL

EQ + saturador + limitador con soft clip + stereo width. Plugin VST3 (y AAX opcional) hecho con JUCE y CMake, para Windows.

Estado: **etapa 1** (plugin vacio que compila).

## Descargar
Ve a la pestana **Actions**, abre la ultima ejecucion y descarga el artefacto `SatEqCompL-win-vst3`.
Cuando exista un tag `vX.Y.Z`, el `.zip` aparece en **Releases**.

## Instalar el VST3
Copia la carpeta `SatEqCompL.vst3` a:

    C:\Program Files\Common Files\VST3

Luego reescanea plugins en tu DAW.

## Compilar en tu PC
Necesitas: Visual Studio 2022 (carga "Desarrollo de escritorio con C++"), CMake y Git.

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

## AAX
Solo se compila si defines la variable `AAX_SDK_PATH` apuntando al SDK de Avid. El SDK y las credenciales nunca se suben al repo. La firma PACE se hace aparte, en tu PC con iLok.

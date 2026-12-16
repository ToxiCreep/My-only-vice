# GTA VI DUO 0.3.5 para Windows x64

Este paquete contiene las fuentes correspondientes al ZIP de Mods. Las instrucciones de instalación están en GTA-VI-DUO/native/README.md.

## Compilar y probar

Requiere Python 3.10 o superior, Visual Studio 2022 con C++ de escritorio, Windows SDK y CMake 3.24 o superior. Extrae todo junto en una ruta corta. Abre x64 Native Tools Command Prompt for VS 2022 en la carpeta que contiene este archivo y ejecuta

    python GTA-VI-DUO\native\build.py

El script genera proyectos en duo-build-native, compila el plugin, ejecuta CTest, compila el núcleo y SDL3, verifica dos mandos virtuales y crea el ZIP de Mods en duo-dist. No cambia la configuración del launcher. Para empaquetar las fuentes usa python GTA-VI-DUO\native\pack_source.py.

## Prueba del HUD

Instala duo-stats.png junto al .asi. Verifica los tres modos de F12, los avisos en la puerta y en la cajuela, y los subtítulos durante un diálogo. A 2560 × 1440 los centros de los tres iconos de P2 deben quedar en x = 60 e y = 211, 251 y 291. Comprueba el escalado al cambiar la resolución de salida y el modo DLSS. Revisa HudGeometry en duo_core.h, duo_hud.inl y guest_prompt.inl.

Comprueba los giros cortos, medios y completos en ambos sentidos. Comprueba los cuatro atajos del conductor y la ventanilla del pasajero sin cerrar la radio. Prueba subir y bajar por separado con cada jugador al volante y con un NPC. Una pulsación de abajo más Y debe cambiar la cajuela una sola vez y mantener al conductor en su asiento.

## Mantenimiento

- shvi-duo-native contiene ScriptHook VI 0.5.0 d19b57468378d7272b20da71fdc5cc53b72175fc con el adaptador de inicio, cámara, creación de P2 y teclado. El plugin usa las cabeceras del SDK 1.14 de shvi-duo-native y el ejemplo trainer de coop-dependencies/scripthook-vi. El script build.py configura SHVI_SDK_DIR y SHVI_SOURCE_DIR por separado.
- sdl-duo-src contiene SDL 3.4.20 f00dc919ca35b9756316e86c4777392de442f9b2 con el lector DuoReadV1 y el selector DuoRouteV1. Si cambia su contrato, crea otra versión del protocolo y actualiza ambos lados, el manifiesto y la prueba.
- Las modificaciones ya están aplicadas. setup.py sirve para integrarlas en copias Git limpias de esas dos revisiones. build.py sincroniza las copias de los cuatro archivos de integración antes de compilar.
- Al actualizar Vodka, conserva la carpeta externa. Ejecuta Check-DUO.ps1, prueba el inicio y P2 en historia con dos controles y verifica el registro nuevo. Si cambia el host, revisa primero el orden de carga y LARP_SDL_PATH. Si cambia el juego, revisa el perfil de ScriptHook, NativeDB, cámara y creación de P2 antes de añadir la nueva versión a package.py.
- Al actualizar el mod, prueba una carpeta nueva con todos los componentes. Los ajustes del invitado viven en el perfil local del usuario. Nunca distribuyas la carpeta usada para jugar.

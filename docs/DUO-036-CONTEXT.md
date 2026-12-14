# GTA VI DUO 0.3.6 — Contexto Comprimido (Handoff para T3 / Avengers)

## 1. Objetivo y Entorno
- **Proyecto:** Mod co-op local/Parsec para **2 jugadores (P1 = Jason, P2 = Lucía)** corriendo como mod nativo independiente sobre **Vodka 0.7.0** (ejecutable host `vodka.exe`, sin modificar el host) y **GTA VI Xbox v1.0.2.1** (`game_scarlett_master.exe`, PE timestamp `1794606036` / `0x6AF...`, base `0x140000000`, `CYBERLEEK`).
- **Rutas clave en el equipo:**
  - Código `ScriptHookVI.dll` (motor de hooks): `F:\GTA VI fork\shvi-duo-native` → build Release `F:\GTA VI fork\native-shvi-build\Release\ScriptHookVI.dll`
  - Código del plugin: `F:\GTA VI\My only vice\My-only-vice\probe` → `F:\GTA VI fork\my-only-vice-build\Release\GTA_VI_DUO.asi`
  - Fixture instrumentado: `F:\GTA VI fork\duo-lab-fixture\probe` → `duo-lab-fixture\build`. El caché de `duo-lab-build` apunta a 0.3.0.
  - Mods instalados (activos en Vodka): `F:\GTA VI\DUO Mods` (con `duo-version.json` + `Check-DUO.ps1`)
  - Laboratorio aislado (copia sin tocar saves reales): `F:\GTA VI fork\duo-lab-test-stage` + script `run_veh_lab.ps1` (y fixture con `trial36.inl` en `F:\GTA VI fork\duo-lab-fixture`)
  - Herramienta de desensamblado local: MSVC `dumpbin.exe` contra `F:\GTA VI\GTA6.Xbox.v1.0.2.1-CYBERLEEK\game_scarlett_master.exe`

## 2. Qué ya funciona y está verificado
- **Instalación modular en Vodka 0.7.0:** protocolo `1` (`SDL3`), menú reducido en `F9` (sin `L3+R3` ni `LB/RB+izquierda`), HUD minimalista P2 arriba a la derecha debajo del de P1, retícula de 3 triángulos verdes sin texto para P2.
- **Conducción 1:1 directa (`VI_COOP_VEHICLE_CONTROL`) — RECIÉN COMPLETADA Y VERIFICADA EN LAB:**
  - `duo-036-build` (`ctest` 4/4 `Passed`: `DUO`, `Gameplay`, `AimEntities`, `LoadPlugin`) y `ScriptHookVI.dll` + `GTA_VI_DUO.asi` promovidos a `F:\GTA VI\DUO Mods` con `Check-DUO.ps1` OK (`EXIT=0`).
  - Bypass automático en `DUO-036\probe\story_probe.cpp` + `duo_core.h` (`duo::computeDirectDrive`) de `TASK_VEHICLE_TEMP_ACTION`, `SET_VEHICLE_STEER_BIAS` y `SET_VEHICLE_CHEAT_POWER_INCREASE` cuando `VI_COOP_VEHICLE_CONTROL` devuelve `1` (`kCoopVehicleApplied`).
  - Pruebas automatizadas en laboratorio aislado (`lab_veh_run1.log` sobre compilación Release limpia) confirmaron:
    - Aceleración recta (`v = 0.038 → 5.681 m/s`), giro derecha (`dh = -1.0472 rad, rev = 0, v = 6.647 m/s`), giro izquierda (`dh = +1.0503 rad, rev = 0, v = 6.339 m/s`), freno + reversa fluida (`8.135 m/s`) y freno de mano (`v = 0.966 → 0.000 m/s`), sin *snap-back* de ruedas ni escrituras rivales de IA.
  - **Pendiente de validar por el usuario en sesión real:** sensaciones con **2 mandos físicos** (Parsec) y confirmar en partida si P1 de copiloto + P2 conductor mantiene estabilidad prolongada.

## 3. Mapa Técnico de Decompilación (`1794606036`, base `0x140000000`)
Implementado y verificado con firma de bytes en `shvi-duo-native\src\games\gta6\coop_vehicle_bridge.inl`:
- **Pipeline de física terrestre:**
  - `ComputeVehCtrl` (`RVA 0x2CD640`) solo corre para ciertos tipos (aeronaves/subclase); los coches usan **`VehPhysicsTick` (`RVA 0x518C6F0`)** (`veh = *(uintptr_t*)(physComp + 8) & ~0xFull`).
  - Dentro de `0x518C6F0`: llama `IsPlayerPed` (`RVA 0x4E238F0`) en `0x14518C8DB`. La ruta de jugador consulta además `IsPlayerPedAlt` (`RVA 0x4DA28F0`) y `GetPlayerInfo` (`RVA 0x50718C0`, global `RVA 0xAB778D0`).
  - Patrón probado: `thread_local uint32_t t_spoofDriverEntityId` activo solo dentro de `VehPhysicsTickDetour` hace que el motor trate a P2 como jugador únicamente durante ese tick del vehículo activo.
- **Sistema de propiedades de control (`ctrlComp` vía `RVA 0x4EC2D10`):**
  - Escritura: `SetVehProp` (`RVA 0x5299A50`, interna `0x5299CA0`), *boxed float* (`RVA 0x4EC2E30`).
  - Hashes interceptados/controlados: `steer = 0x74D5E091`, `throttle = 0xEA0151DC`, `brake = 0x0E83633C`, `handbrake = 0x281E61A5`, `aiBrake = 0x3F4BB8CC`, `aiHandbrake = 0xCB2448C6`, `brakeLights = 0x72510704`.
  - Lector estructural en física: `0x145047DB0` (lee `GetThrottle` `0x4EC2D60`, `GetBrake` `0x4EC2F00`).
  - **Cola / volcado (`CommitCtrl` `RVA 0x51D7140`):** `SetVehProp` escribe en `ctrlComp+0x60` y solo se vuelca a `ctrlComp+0x20` cuando `0x1451D74F0` devuelve `1` (`(ctrlComp+0xF9) & 1` o entidad despierta). `CommitCtrlDetour` aplica controles con `flags = 0` y fuerza `*(uint8_t*)(ctrlComp + 0xF9) |= 1` en cada frame.

## 4. Problemas / Backlog Pendiente (Priorizado)
1. **Movilidad y animaciones de Lucía (P2) a pie** *(mayor prioridad de gameplay)*:
   - [T1, matriz de Hydrogen y candidato de salto nativo](T1-SALTO.md). Base instalada con impulso Z. El candidato sin impulso sigue pendiente de validación en Vodka.
   - Agacharse (`crouch`) se mueve raro o vuelve a levantarse de golpe al moverse/disparar.
   - Correr (`L3` / *sprint*) y apuntado con rifle presentan comportamiento/transiciones lentas tipo NPC y disparos ocasionalmente fallidos; falta revisar trepar/escalar obstáculos.
   - El motor aceptó las 19 tareas de salto de P2. Comparar la transición de locomoción antes de plantear cambios de identidad de jugador.
2. **Submenús e interacciones nativas del mundo y vehículo:**
   - Hacer que las acciones contextuales (`Y` / `△` / `E`, cajuela, inventario, opciones del coche: motor, faros, radio, puertas/ventanillas) funcionen in-game para P2 sin overlays intrusivos y sin depender de que P1 sea conductor/cercano.
3. **Lucía original + HUD/rueda nativa:**
   - Permitir usar/activar la Lucía de historia (`player_lucia`) cuando aún está oculta en `Z=2500` para desbloquear interacciones de pareja (*tomarse de la mano*, diálogos).
   - Hacer que el HUD minimalista de P2 aparezca/desvanezca sincronizado con el HUD nativo de P1 (vida/stamina/foco); munición infinita opcional/persistente y eventual rueda de armas nativa.
4. **Limpieza / Publicación futura:** subir cambios estables a GitHub cuando el gameplay quede pulido (el repo público sigue en el port antiguo de Vodka 0.6.0).

## 5. Reglas de Trabajo para Colaborar Entre Modelos
- Mantener **Vodka original intacto**; validar primero en el laboratorio aislado (`duo-lab-test-stage`) y con `ctest` antes de copiar a `F:\GTA VI\DUO Mods` (actualizando hashes en `duo-version.json`).
- Usar el patrón **bisturí / `dumpbin` sobre `game_scarlett_master.exe` (1794606036)** antes de agregar parches ciegos en `story_probe.cpp`: ubicar la RVA exacta del check de jugador/IA y hookear/aislar solo cuando P2 esté actuando.

# GTA VI DUO 0.3.6 — Contexto Comprimido (Handoff para T3 / Avengers)

## 1. Objetivo y Entorno
- **Host verificado en laboratorio el 13 de diciembre de 2026.** El launcher y el proceso de Vodka 0.7.1 comparten el identificador `0585b4086b34-20261214002053`. SHA-256 de vodka.exe `BEEED5C182CEB16B501BD7661A7FD0D35A83AB5BC13F46F888CE18E9DFB32D6F`. El registro de Hydrogen corresponde a 0.7.0, identificador `ad61e45734ef-20261212201213`. Ambos cargaron ScriptHookVI y el plugin instrumentado, entraron en partida y crearon P2 con el mismo juego. Son dos pruebas con builds distintas del plugin. Repetir la prueba al cambiar de host. Si cambia el juego, volver a verificar las RVA.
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
### Estrategia oficial aprobada (14 dic 2026 — ASTRA / Gemini / Opus / todos los agentes)
- **Política 1:1 "bisturí" obligatoria:** se **abandona definitivamente** seguir acumulando parches sobre tareas de IA/NPC (`TASK_GO_STRAIGHT_TO_COORD`, `TASK_DUCK`, `TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD`, `TASK_JUMP`, `TASK_VEHICLE_TEMP_ACTION`) para controlar a Lucía (P2).
- Toda nueva funcionalidad en **[T1] (a pie)**, **[T2] (interacciones/prompts)** y **[T3] (HUD/`player_lucia`)** debe implementarse mediante **decompilación quirúrgica y hooks en `ScriptHookVI.dll`** (`shvi-duo-native`) con *spoofing* acotado por hilo (`thread_local`) para lograr paridad 1:1 con P1 y mínimo margen de error, replicando el éxito de `coop_vehicle_bridge.inl`.

### 3.1 Conducción 1:1 (`shvi-duo-native\src\games\gta6\coop_vehicle_bridge.inl` — verificada)
- **Pipeline de física terrestre:**
  - `ComputeVehCtrl` (`RVA 0x2CD640`) solo corre para ciertos tipos (aeronaves/subclase); los coches usan **`VehPhysicsTick` (`RVA 0x518C6F0`)** (`veh = *(uintptr_t*)(physComp + 8) & ~0xFull`).
  - Dentro de `0x518C6F0`: llama `IsPlayerPed` (`RVA 0x4E238F0`) en `0x14518C8DB`. La ruta de jugador consulta además `IsPlayerPedAlt` (`RVA 0x4DA28F0`) y `GetPlayerControl` (`RVA 0x50718C0`, global `RVA 0xAB778D0`).
  - Patrón probado: `thread_local uint32_t t_spoofDriverEntityId` activo solo dentro de `VehPhysicsTickDetour` hace que el motor trate a P2 como jugador únicamente durante ese tick del vehículo activo.
- **Sistema de propiedades de control (`ctrlComp` vía `RVA 0x4EC2D10`):**
  - Escritura: `SetVehProp` (`RVA 0x5299A50`, interna `0x5299CA0`), *boxed float* (`RVA 0x4EC2E30`).
  - Hashes interceptados/controlados: `steer = 0x74D5E091`, `throttle = 0xEA0151DC`, `brake = 0x0E83633C`, `handbrake = 0x281E61A5`, `aiBrake = 0x3F4BB8CC`, `aiHandbrake = 0xCB2448C6`, `brakeLights = 0x72510704`.
  - Lector estructural en física: `0x145047DB0` (lee `GetThrottle` `0x4EC2D60`, `GetBrake` `0x4EC2F00`).
  - **Cola / volcado (`CommitCtrl` `RVA 0x51D7140`):** `SetVehProp` escribe en `ctrlComp+0x60` y solo se vuelca a `ctrlComp+0x20` cuando `0x1451D74F0` devuelve `1` (`(ctrlComp+0xF9) & 1` o entidad despierta). `CommitCtrlDetour` aplica controles con `flags = 0` y fuerza `*(uint8_t*)(ctrlComp + 0xF9) |= 1` en cada frame.

### 3.2 Control de jugador a pie (`CControl` + `CTaskPlayerOnFoot` + `CTaskJump` — hallazgos 14 dic 2026)
- **`CControl` singleton y acceso por Ped:**
  - `GetPlayerControl` (`RVA 0x50718B0` → `jmp 0x50718C0`, **441 llamadas** en el ejecutable) y `0x1083560` (`32 llamadas`) devuelven `CControl*` (`0x14AB778D0`, tamaño `0x38C0`, dummy en `0x14AB7B190`) si el Ped es jugador local, o `nullptr` para NPCs.
  - Tabla de hashes `INPUT_*` en `.rdata 0x6191250`: cada índice `idx` mapea a un slot de 4 bytes en `CControl + 0x2A60 + idx*4` (`uint16_t actionIdx`, `uint8_t group`):
    - `INPUT_SPRINT` (`0x8FFC75D6`, idx `0x2C`): `+0x2B10`
    - `INPUT_JUMP` (`0xD9D0E1C0`, idx `0x2D`): `+0x2B14`
    - `INPUT_ATTACK` (`0x07CE1E61`, idx `0x2F`): `+0x2B1C`
    - `INPUT_AIM` (`0xF84FA74F`, idx `0x30`): `+0x2B20`
    - `INPUT_MOVE_LR` (`0x4D8FB4C1`, idx `0x3D`): `+0x2B54`
    - `INPUT_MOVE_UD` (`0xFDA83190`, idx `0x3E`): `+0x2B58`
    - `INPUT_DUCK` (`0xDB096B85`, idx `0x43`): `+0x2B6C`
    - `INPUT_RELOAD` (`0xE30CD707`, idx `0x55`): `+0x2BB4`
  - Lectura uniforme: `0x501BDA0([ctrl+0x308], [ctrl+0x2A45], &outPtr, actionIdx, group)` → `0x501BC50` → `0x501BC80` (norm float) / `0x52D2920` (`IsJustPressed`) / `0x52D2970` (`IsPressed`, vía `0x4DB8640`) / `0x07CCB90` (`IsDown`).
- **Pipeline a pie de P1:**
  - `CTaskPlayerOnFoot` (`0x0F1B640`, `0x0BC0B90`, llamado desde `0x0F1B74C` y `0x38C5E85`) obtiene `CControl*` vía `0x50718B0` y despacha movimiento/locomoción (`0x0BC1D90` → `0x0BC24B0`/`0x0BC52D0`), combate/apuntado (`0x0BC2D00`, `0x089E730`/`0x089F280`), cobertura/melee (`0x0BC19B0`), vehículos (`0x0BC27C0`) y salto/trepar (`0x0BC11E0` → `0x0BC13F0` → `0x40D8EE0` → `0x40D9EC0` → `0x1B5`).
  - `0x04D8000` (actualización de entrada en `CPedMotionData`/`CPlayerInfo`, con `[rcx+8] = CPed*`) llama `0x50718B0` y procesa `SPRINT`, `JUMP`, `MOVE_UD`, `MOVE_LR`.
  - Por qué fallaban 4/20 casos de salto con `0x40D8EE0` sobre NPC: `0x40D95D0` (`0x40D9990`) llama a `IsLocalPlayer` (`0x527F5C0`) y lee el vector de control del jugador `[CPedMotionData+0x1540/+0x1550]` para P1 vs blend NPC `[+0x1318]` + `0x347DD50` para P2; además `CTaskJump` (`0x1B5`) tiene 9 comprobaciones `IsLocalPlayer`/`IsPlayerPed` (`0x2FDB34D`, `0x2FDB387`, `0x2FDC25E`, `0x2FDF788`, `0x2FDFE01`, `0x2FE0D43`, `0x2FE1D25`, `0x2FE317D`, `0x2FE60C3`).

### 3.3 Locomoción 1:1 a pie sin capa de IA, Crouch suave y Submenú de Vehículo (`coop_ped_bridge.inl` — verificado en Vodka 0.7.3 el 14 dic 2026)
- **Eliminación total de la capa de IA a pie:** cuando `VI_COOP_PED_CONTROL` está activo (`kCoopPedFlagDriveMotion`), `story_probe.cpp` ya **no llama** a `TASK_GO_STRAIGHT_TO_COORD`, `TASK_GO_TO_COORD_ANY_MEANS`, `TASK_STAND_STILL`, `TASK_DUCK`, `FORCE_PED_MOTION_STATE` ni `SET_PED_MOVE_RATE_OVERRIDE`.
- **Hook 1:1 en `CPedMotionData` (`MotionTickPreConsumeDetour`, `RVA 0x0DA39A0`):** corre dentro de `0x0485C60` (`CTaskTreeMovement::Process`) inmediatamente después de las tareas de movimiento y antes de que `CPedMotionData` consuma el movimiento y ejecute `UpdateStance` (`0x077BD00` en `0x0485F9F`):
  - **Locomoción directa:** llama `SetDesiredMoveBlend` (`RVA 0x09C7A00`, `md + 0x14B0`, umbrales nativos `.rdata`: `0.101` Walk, `1.001` FastWalk, `1.501` Run, `2.001..3.0` Sprint), `MakeMotionHeading` (`RVA 0x4E2D0F0`), `SetDesiredFacing` (`RVA 0x4E2C700`) y `SetDesiredMoveHeading` (`RVA 0x4E2DD40`).
  - **Crouch 1:1 suave (sin snap ni clobber de `md+0x14`):** `CanSetStance` (`RVA 0x077BC60`) → `RequestStanceTransition` (`RVA 0x0A00F00(md, desired, immediate=0, reason=0)`, activa parámetro MoVE `0x4DCE2F16` y `taskMotion+0x48A`) → `SetDesiredStance` (`RVA 0x077BBF0`, actualiza `md+0x18`) → `md[0x41] = 0` → `MarkStanceDirty` (`RVA 0x095CE60`, `md+0x1400 = 1`) → el motor dispara la animación suave real MoVE `0x33B47841` tanto al agacharse como al levantarse. Toggle `B` procesado antes de cualquier `continue` para que nunca se pierdan pulsaciones.
  - **Submenú de vehículo / radio P2 (`VI_COOP_INTERACT_FOCUS`):** además de `PLAYER_PED_ID` (`0x4504480`) y `GET_PLAYER_PED` (`0x45013E0`), se hookearon `GET_PLAYERS_LAST_VEHICLE` (`RVA 0x4501530`), `VI_GET_PLAYERS_LAST_VEHICLE_B` (`RVA 0x4A83E40`) y `DOES_PLAYER_VEH_HAVE_RADIO` (`RVA 0x4BF3610`) usando `GetPedVehicleComponent` (`RVA 0x4DD7540`, `comp+0x10` bit 5 / `+0x898` / `+0x8A8`) y `GetVehRadioCap` (`RVA 0x5123680`).
  - **Verificación en laboratorio aislado Vodka 0.7.3 (`playtest_fix_shvi.log`, 10/10 pasos, 0 fallos SEH):**
    - Transición suave de pie → agachada (`head: 0.51 → 0.29 → 0.00` en ~400 ms), caminata agachada fluida (`1.04–1.32 m/s`), apuntado y disparo agachada sin levantarse, y transición suave agachada → de pie (`head: -0.02 → +0.16 → +0.31 → +0.45 → +0.50` en ~360 ms).
    - Aceleración nativa 1:1 hasta sprint completo (`0.17 → 1.43 → 2.91 → 4.80 m/s`) sin frenado de waypoints y desaceleración natural al soltar el stick.
    - Saltos nativos desde reposo y en movimiento + conducción directa 1:1 (`bias=0.000` recta, `+1.000` derecha, `-1.000` izquierda) intactos.

### 3.4 Correcciones de playtest 1:1 verificadas en Vodka 0.7.3 (14 dic 2026, Run 5: 13/13 pasos `Exit 0`)
- **Salto y aterrizaje sin frenado (`probe/story_probe.cpp`, `probe/coop_ped_bridge.inl`):**
  - Eliminado el frenado post-aterrizaje de `CTaskJump` (manteniendo velocidad continua `v = 5.18..5.36 m/s` al aterrizar en carrera).
  - Arreglado `Walk + Jump` usando `jumpFlags = 0x10180` (bit `0x80` incluido tanto parado como caminando, reservando `0x10100` solo para sprint `blend >= 2.0`).
- **Agachado + L3 (crouch-sprint) e inicio rápido de L3 (`probe/coop_ped_bridge.inl`, `probe/duo_interactions.inl`, `probe/story_probe.cpp`):**
  - El motor nativo recibe `md+0x14B0` (`SetDesiredMoveBlend`), `flags170 |= 0x20000000`, señal MoVE `0x9F09A71D` (`0x047D840`) y patada inmediata de transición en `taskMotion+0x48A = 0x0101` + `md+0x1490` sin levantar la postura (`c=1`, `head=0.08..0.11`, transición caminar→crouch-sprint en ~29–56 ms, acelerando hasta `4.37 m/s`).
- **Trepar/saltar obstáculos (`checkClimb` `0x0BC14A0` / `0x40DFF10` / `0x40E04E0`):**
  - Se alocan de forma segura el detector (`0x0BC1710`) y el probe (`0x15C37C0`) y se resetea `probe+0x4F0 = 0` antes de `CanClimb` (`0x0BC4230`).
  - Causa raíz del fallo `0xC0000005` en caminata (`blend <= 1.5`) resuelta 1:1: `0x3A3BAD0` (`0x3A3BBD3`, `cmp byte [rdi+0x3BA], 0`) asume que `GetPlayerInfo != NULL` implica `GetPlayerInfoComp != NULL`; suspender `coop_spoof::t_spoofPedPtr` únicamente durante `checkClimb` eliminó el 100 % de las excepciones SEH y permitió ejecutar la sonda física real (`st=1`) sin afectar `Walk + Jump`.
- **Conducción 1:1 sin giro residual post-toque (`probe/coop_vehicle_bridge.inl`):**
  - `SetVehProp` (`0x5299A50` → `0x529AB0D`) ahora escribe con `kPropWriteFlags = 1u` (bit 0 = sobrescritura forzada incondicional, evitando que `0.0f` sea rechazado por `|new| < |old|`), y limpia explícitamente `kPropSteer` (`0x74D5E091`), `kPropAiSteer` (`0xFDFFBE30`), `kPropSteerRear` (`0xCF46BC1A`) y `kPropSteerBias` (`0x2F9D3562`), más `SpoofGuard` dentro de `ComputeVehCtrlDetour`.
  - Verificado en Run 5 (`Car36: 9/11/13`): `controlOut+0x10` vuelve exactamente a `0.0000` al soltar el stick; toque derecho (`dh=-0.047 rad`) y toque izquierdo (`dh=-0.063 rad`) coinciden con la línea base recta sin dirección (`dh=-0.073 rad`, pendiente del terreno).
- **Submenú de vehículo P2 (`probe/story_probe.cpp`):** eliminado `p2ProactiveDriverFocus` continuo para restaurar el menú de vehículo.
- **Compañero en Modo Historia — Cal vestido (`probe/visible_lucia.inl`, `probe/coop_ped_bridge.inl`):**
  - Cuando Lucía no está disponible y P1 es Jason, se usa `cs_cal` (`0x78B26FDE46360CD8`).
  - `VI_COOP_PED_DEFAULT_OUTFIT` consulta la tabla nativa de outfits por modelo (`RVA 0x0FB4C70`, 45 outfits para `cs_cal`, primero `0x6CFA5CA3`) y lo aplica mediante `VI_REQUEST_PED_OUTFIT_ASYNC` / `_0x0D705C30D6E46F42` (evitando a Cal desnudo).
- **Apuntado mejorado (`probe/duo_aim.inl`, `probe/story_probe.cpp`, `probe/duo_aim_test.cpp`):**
  - Filtro de línea de visión real (`HAS_ENTITY_CLEAR_LOS_TO_ENTITY`) para evitar lock a través de paredes.
  - Lock a vehículos con cambio por flick de stick derecho entre puntos débiles nativos (`fuel_tank`, `engine`, `wheel_lf`/`rf`/`lr`/`rr`, verificados en vivo: `los=1 fuel=91 eng=66 wlf=236 wrf=271`).

## 4. Problemas / Backlog Pendiente (Priorizado — Todo con Estrategia 1:1)
1. **[T1] Puente nativo 1:1 de locomoción y combate de Lucía (P2) a pie — COMPLETADO Y PROMOVIDO (14 dic 2026):**
   - Implementado `VI_COOP_PED_CONTROL` (`probe/coop_ped_view.h` + `probe/coop_ped_bridge.inl` en `shvi-duo-native`, sincronizado en `native/build.py` y `patches/scripthook-vi-coop.patch`) con `g_p2ControlBuf` (`0x38C0`) y 3 hooks quirúrgicos: `IsLocalPlayer` (`0x527F5C0`), `CPedIntelligence::ProcessTasks` (`0x2DB5BC0`) y `PedInputUpdate` (`0x04D8000`), compartiendo `GetPlayerControl` (`0x50718C0 -> &g_p2ControlBuf`) vía `coop_spoof` sin spoofear `IsPlayerPed`/`IsPlayerPedAlt` a pie (evitando dereferencias nulas de `CPlayerInfo` `0x4DA6540` en `0x0E23DD8`).
   - Verificado en Vodka 0.7.1 aislado (`combined_jump_shvi.log`, 30/30 casos sin crash): **14/15 en matriz original** (100% reposo, caminata 400–1220 ms, agachado estático/móvil, apuntado y pendiente opuesta 4/4 con `+0.24..+0.32 m` a `6.08 m/s`; 23/26 saltos no-ragdoll aprobados), crouch estable al caminar/apuntar/disparar (`seq=20`), sprint L3 toggle (`seq=21`), free-aim derecho (`probe/duo_aim.inl`), retícula minimalista en lock y libre, cadencia rifle/pistola (`105 ms`/`210 ms`) y recarga `1350 ms`.
   - Promovido a `F:\GTA VI\DUO Mods` (`Check-DUO.ps1` `EXIT=0`, `ctest` **4/4 Passed**). Ver [T1-SALTO.md](T1-SALTO.md).
2. **[T2] Submenús e interacciones nativas del mundo y vehículo — COMPLETADO Y PROMOVIDO (14 dic 2026):**
   - Implementado puente `VI_COOP_INTERACT_FOCUS` en `coop_ped_bridge.inl` sobre los wrappers `PLAYER_PED_ID` (`0x4504480`) y `GET_PLAYER_PED` (`0x45013E0`, no-VEX compatibles con MinHook), activo solo durante ejecución de scripts del juego (`!coop_spoof::t_inPluginTick`, lease `350 ms`, nunca spoofa P1).
   - `ShareVehicle` y menú de vehículo (`in.vehicleMenu`) habilitados cuando P2 está en cualquier vehículo según su asiento real; cambio de radio (`SKIP_RADIO_FORWARD`, bit 16 `RB`/`5` en `CarControls`) para conductor y copiloto; cajuela de inventario (`guest_context.inl`) habilitada para P2 independientemente de la posición de P1.
   - Verificado en Vodka 0.7.1 (`t2_lab_shvi.log`, 6/6 pasos, **0 fallos/excepciones**): se documentó que `_UI_PROMPT_REGISTER_BEGIN` (`0x44FBAD0`) dereferencia el hilo TLS `+0x1478` en `0x0D3B915` (nulo en ticks de plugin con contexto `none`), por lo que se mantiene el prompt 3D proyectado libre de fallos SEH y se blindó `GET_SCENARIO_POINTS_IN_AREA` para correr solo en suelo firme.
   - Promovido a `F:\GTA VI\DUO Mods` (`Check-DUO.ps1` `EXIT=0`, `ctest` **4/4 Passed**).
3. **[T3] HUD sincronizado 1:1, munición y Lucía original (`player_lucia`) — COMPLETADO Y PROMOVIDO (14 dic 2026):**
   - Exposición solo-lectura `VI_COOP_P1_HUD_HIDDEN` en `coop_ped_bridge.inl` leyendo `byte [*(void**)(base + 0x74FC260) + 0x460]` (flag nativo del singleton de HUD `0x178A960`) + seguimiento de actividad de HUD de P1 en `probe/duo_hud.inl` y `duo::HudFade::update` (`probe/duo_core.h`, firma compatible con 11 argumentos).
   - Toggle `Municion P2` (`Infinita` / `Persistente`) en el menú F9 (`probe/coop_menu.h`, índice posterior a `Camara libre compartida`, preservando `coop_regression.cpp`), persistido en `duo-input.cfg` (`ammo=infinite`/`ammo=persistent`), integrado con `fire_clone_weapon`, `reload_guest`, `SET_PED_INFINITE_AMMO_CLIP` y el contador `clip/reserva` en `probe/duo_hud.inl`.
   - Verificado `player_lucia` en solo-lectura (`story_partner.inl` / `partner_request.inl` / `duo_interactions.inl`) sin tocar la actriz oculta en `Z=2500`, con liberación limpia de hooks en detach.
   - Verificado en Vodka 0.7.1 (0 fallos/excepciones), `ctest` **4/4 Passed** y promovido a `F:\GTA VI\DUO Mods` (`Check-DUO.ps1` `EXIT=0`).
4. **[T4] Publicación y empaquetado final en `ToxiCreep/My-only-vice`:** mantener `patches/scripthook-vi-coop.patch`, `native/build.py`, `F:\GTA VI\DUO Mods` (`Check-DUO.ps1`) y commits limpios sincronizados.

## 5. Reglas de Trabajo para Colaborar Entre Modelos (ASTRA, Gemini, Opus)
- **No volver a parchear la capa de IA** (`TASK_GO_STRAIGHT_TO_COORD`, `TASK_DUCK`, `0xE7`, `TASK_JUMP`, `TASK_VEHICLE_TEMP_ACTION`) como solución principal; ir directo a decompilación quirúrgica y hooks 1:1 en `shvi-duo-native` (`game_scarlett_master.exe` `1794606036`).
- **No gastar recursos re-probando conducción** salvo que un cambio toque `coop_vehicle_bridge.inl` (ya está verificada).
- **Solo 1 instancia de `vodka.exe` a la vez**; mantener `F:\GTA VI\Vodka` y partidas reales intactas; validar siempre con `cmake --build` + `ctest` (4/4 Passed) + laboratorio aislado (`duo-lab-test-stage`) antes de promover a `F:\GTA VI\DUO Mods` (`duo-version.json` + `Check-DUO.ps1`).
- **Propiedad exclusiva por archivos** cuando trabajen varios agentes y commits limpios sin binarios ni logs en `F:\GTA VI\My only vice\My-only-vice`.

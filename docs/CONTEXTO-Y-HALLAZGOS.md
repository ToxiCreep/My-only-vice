# GTA VI DUO 0.3.6 — Contexto técnico y hallazgos (Build 1.0.2.1 / PE 1794606036)

## Estado actual de carpetas y compilación
- **Carpeta activa de mods (Vodka 0.7.0):** `F:\GTA VI\DUO Mods` (`GTA_VI_DUO.asi` v0.3.6 + `duo-version.json` actualizados y verificados con `Check-DUO.ps1`).
- **Código fuente actual (0.3.6)** en `F:\GTA VI\My only vice\My-only-vice\probe`.
- **Build Release x64** en `F:\GTA VI fork\my-only-vice-build`. La carpeta `DUO-036` contiene el proyecto anterior y los datos aislados del laboratorio.
- **Respaldo intacto de 0.3.5:** `F:\GTA VI fork\DUO-036\respaldo-035\Mods` (y `F:\GTA VI fork\GTA-VI-DUO` sigue en 0.3.5).
- **Entorno aislado de pruebas automatizadas:**
  - Datos/partida de prueba: `F:\GTA VI fork\DUO-036\data`
  - Sonda de laboratorio en `F:\GTA VI fork\duo-lab-fixture`. El candidato usa `command_t1.txt` dentro del fixture. Ver [matriz de Hydrogen](T1-SALTO.md).
  - Stage de mods aislado: `F:\GTA VI fork\duo-lab-test-stage`
  - Caché de shaders reutilizable: `F:\GTA VI\Vodka Shaders`
  - Ejecutable del juego: `F:\GTA VI\GTA6.Xbox.v1.0.2.1-CYBERLEEK\game_scarlett_master.exe` (ImageBase `0x140000000`, `120,181,760` bytes, sin `.pdb`).
  - Tabla de natives: `F:\GTA VI\DUO Mods\shvi\natives\1794606036.json` y `F:\GTA VI fork\shvi-duo-native\sdk\include\shvi\natives_full.hpp`.

---

## Hallazgos 1:1 desensamblando `game_scarlett_master.exe` (1794606036)

### 1. `TASK_GO_STRAIGHT_TO_COORD` (RVA `0x44C5BE0` -> `0x1444E7260`)
- **Por qué fallaba el wrapper generado en `natives_full.hpp`:**
  El stub `0x1444C5BE0` copia `ctx->args[2..11]` (`80` bytes desde `rax+0x10`) directamente como estructura empaquetada `rdx` (`rdi`) hacia `0x1444E7260`:
  - `rdi + 0x00..0x08` (`args[2]`, `args[3]`): `Vec3` empaquetado (`pack_xy(dest)` en `args[2]`, `dest.z` en `args[3]` bajo).
  - `rdi + 0x10` (`args[4]` 32 bits bajos): `float moveBlend`.
  - `rdi + 0x14` (`args[4]` 32 bits altos): `int32_t timeBeforeTeleport` (`-1` = `0xFFFFFFFF`, si `!= -1 && <= 0` sale inmediatamente sin mover al ped).
  - `rdi + 0x18` (`args[5]` byte bajo): `bool` (`not/and 1` en `r12+0x2FD`).
  - `rdi + 0x1C` (`args[5]` 32 bits altos): `float` (`stopRadius` / rango en `r12+0x2F4`).
  - `rdi + 0x20` (`args[6]` 32 bits bajos): `float finalHeading`.
  - `rdi + 0x24..0x33` (`args[6]` altos + `args[7]` + `args[8]` bajos): `Entity` relativa opcional (`0` si no aplica).
- **Resultado validado en Vodka aislado (`lab_run1.log`, `lab_run2.log` y `lab_run5.log`):**
  - Caminata (`W1`): `1.43 m/s`, zancada `-0.446 -> +0.480`, sin rodeo de navmesh.
  - **Agachado (`crouched`):** `TASK_GO_STRAIGHT_TO_COORD` resetea la postura de agachado a de pie (`head=0.44..0.50` en `lab_run5.log` `method=74`). Para moverse agachado continuo sin levantarse ni snappear hay que usar `TASK_GO_TO_COORD_ANY_MEANS` y aplicar `FORCE_PED_MOTION_STATE(ped, joaat("motionstate_crouch_walk"), false, 0, false)` **una sola vez al iniciar** (`!c.wasCrouchedMoving`), sin repetirlo en los `refresh` de `650 ms` (`lab_run5.log` `method=75`: `head=-0.02..+0.03` continuo). Al apuntar/disparar agachado (`method=76`) se aplica al inicio de apuntar y al soltar se llama `TASK_DUCK(ped, -1)` en vez de `TASK_STAND_STILL`.
  - **Correr con L3:** `FORCE_PED_MOTION_STATE(motionstate_sprint)` rompía la animación (`W0R0`, salto instantáneo a `7.03 m/s` y bloqueo de `TASK_JUMP` en `lab_run4.log`). En su lugar, `SET_PED_MAX_MOVE_BLEND_RATIO(ped, 3.0f)` + `go_straight_to_coord(..., 2.2f)` con `walkLookahead = 10.0f` alcanza hasta `5.90 m/s` con ciclo de zancada natural (`lab_run5.log` `method=71`) y permite salto real en `96 ms` (`method=73`). En `story_probe.cpp`, L3 soporta mantener pulsado y toque para alternar (`sprintLatched` / `wasSprinting`).
- **Implementación:** `go_straight_to_coord(...)`, `walkLookahead` (`10.f` cuando `blend > 1.05f`), `wasCrouchedMoving`, `SET_PED_MAX_MOVE_BLEND_RATIO` y rama `c.crouched` / `sprint` en `F:\GTA VI fork\DUO-036\probe\story_probe.cpp` y `duo_core.h`.

### 2. `TASK_JUMP` (RVA `0x44C6EF0` -> `0x1444E3330`) y `TASK_CLIMB` (RVA `0x44C4720` -> `0x1444EB1D0`)
Las notas que siguen describen la base 0.3.6. El candidato T1 retira el impulso artificial y mide la protección desde la emisión de la tarea.
- Ambas llaman al mismo constructor interno `0x141934B20`, variando únicamente el parámetro `edx`: `0` para `TASK_JUMP`, `1` para `TASK_CLIMB`.
- `_TASK_JUMP_2` no activó salto en `lab1.log` (`J0 A0`).
- `TASK_JUMP(ped, false)` en reposo absoluto (`W0`) tampoco activó salto en `lab_run1.log` (`J0 A0`).
- `TASK_JUMP(ped, false)` con una tarea activa de locomoción (`TASK_GO_TO_COORD_ANY_MEANS` o `go_straight_to_coord`):
  - En movimiento: activó `J1` en ~`50 ms`, arco natural `z: 3.60 -> 3.93 m`.
  - Desde reposo iniciando primero un paso de despegue con `go_straight_to_coord`: activó `J1 A1` (`z: 3.58 -> 3.93 m`).
- **Diagnóstico de salto en vivo (`shvi.log`) y en `lab_run5.log`:**
  - En `lab_run5.log` `method=72` (desde reposo con `go_straight_to_coord(1.0)`), `TASK_JUMP` tardó hasta `~611 ms` (`v` alcanzando `1.70 m/s`) en activar `IS_PED_JUMPING` (`J1` -> `A1`, `z: 3.59 -> 3.93`); en `method=73` (corriendo a `4.11 m/s`) activó `J1` en `96 ms` y `A1` en `200 ms`.
  - Llamar a `TASK_CLIMB` a los `140 ms` y usar el fallback de velocidad `Z` demasiado pronto (`900 ms`/`550 ms`) pisaba a `TASK_JUMP` antes de despegar (`shvi.log` sin `guest jump task active`). Se retiró `TASK_CLIMB` automático del salto, `fromRest` acelera con `blend = 2.0f`, `protect` base sube a `1800 ms` desde reposo y `releaseDue` espera `1150 ms` desde reposo / `650 ms` en movimiento.

### 3. Conducción (`TASK_VEHICLE_TEMP_ACTION` + `SET_VEHICLE_STEER_BIAS` + `SET_VEHICLE_CHEAT_POWER_INCREASE`)
- `TASK_VEHICLE_TEMP_ACTION` con `action = 23` produce aceleración fuerte (`~13.2 m/s` en 2 s) pero la IA mete giros propios (`~48°` en 3 s con `bias = 0`).
- `action = 9` mantiene línea recta (`< 0.1°` de desvío) pero con aceleración moderada (`~7.8 m/s` en 3 s).
- Reiniciar `TASK_VEHICLE_TEMP_ACTION` cada `150 ms` reseteaba la dirección de las ruedas delanteras provocando tironeo visual. `duo::refreshDriveAction` ahora usa duración `2000 ms` y refresca a `1200 ms` (inmediato al cambiar `action`).
- `SET_VEHICLE_CHEAT_POWER_INCREASE` (RVA `0x4A92630` -> `0x144A9E620`) recibe `(veh, float)` sin errores. En `lab_run1.log` con `2.2f` + `action = 9`: `7.59 m/s` a 1 s y `14.15 m/s` a 3 s, recto sin zigzag.
- **Implementación:** `duo::drivePowerMultiplier(in.throttle)` (`1.0f..2.2f`) en `duo_core.h` y `story_probe.cpp`, restableciendo a `1.0f` al soltar acelerador o dejar el asiento de conductor.

### 4. HUD de P2 (`duo_hud.inl` + `duo_core.h`)
- `shvi::draw_image` en `shvi-duo-native\src\core\overlay_d3d12.cpp` usa formato RGBA (`IM_COL32((rgba>>24)&FF, (rgba>>16)&FF, (rgba>>8)&FF, rgba&FF)`), permitiendo fade por alpha con `0xFFFFFF00u | imgAlpha`.
- `duo::HudFade` muestra el HUD de P2 (~160 ms fade-in) ante cambios de vida/stamina/foco/arma/modo, vida baja (`<=25%`), apuntado o rueda de armas, y lo desvanece (~550 ms fade-out) tras `3.6 s` de estabilidad. `guest_prompt.inl` permanece siempre al 100% de opacidad.

### 5. Munición infinita y avisos de entorno (`story_probe.cpp`, `duo_hud.inl`, `guest_prompt.inl`)
- **Munición infinita de P2:** `SET_PED_INFINITE_AMMO_CLIP(c.actor, true)` en `story_probe.cpp`, eliminación del descuento en `guest.spend` / bloqueo en `0` dentro de `fire_clone_weapon`, recarga completa del cargador en `reload_guest` y etiqueta `"   INF"` en `duo_hud.inl`.
- **Avisos de entorno y prompts nativos:** `shvi::hud_help_show` (`shvi-duo-native/src/games/gta6/vi_hud.h`) únicamente expone la caja de ayuda superior izquierda (`HUD message type 4`). Sin embargo, `1794606036.json` y `game_scarlett_master.exe` implementan natives `_UI_PROMPT_*` (`_UI_PROMPT_REGISTER_BEGIN` `0x44FBAD0`, `_UI_PROMPT_CONTEXT_SET_POINT` `0x450AD80`, `_UI_PROMPT_CONTEXT_SET_RADIUS` `0x450ADE0`, `_UI_PROMPT_SET_CONTROL_ACTION` `0x450B7C0`, `_0xD1E3705136AD7FE8`) pendientes de validar visualmente en laboratorio. `script.rpf` usa cabecera `RPF9` (`9FPR`) cifrada y sus interactuables leen `Player 0`.

### 6. Capa de jugador único y pipeline 1:1 en `game_scarlett_master.exe` (decisión arquitectónica 14 dic 2026)
- **Cambio de arquitectura aprobado:** se abandona seguir parcheando tareas de IA (`TASK_GO_STRAIGHT_TO_COORD`, `TASK_DUCK`, `TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD`, `TASK_JUMP`) para P2. Todo T1/T2/T3 pasa a **decompilación quirúrgica + hooks 1:1 en `ScriptHookVI.dll`** (misma arquitectura que `coop_vehicle_bridge.inl`).
- `0x1404B0330` devuelve el puntero único `[0x14AB56E38]` (Jason) y `0x14527F5C0` (`IsLocalPlayer`) compara `ped == [0x14A02DFD0]` en más de 40 sitios (incluido `FORCE_PED_MOTION_STATE`, `0x40D95D0` y `CTaskJump` `0x1B5`).
- `CControl` vive como singleton global en `0x14AB778D0` (tamaño `0x38C0`, dummy en `0x14AB7B190`; mapa de hashes en `+0x2C0` = `0x14AB77B90` vía `0x140B1B050`, tabla `INPUT_*` en `.rdata 0x6191250`, tabla de `ioValue` en `[ctrl+0x308]`, flag activo en `[ctrl+0x2A45]`, slots fijos `uint16 idx + uint8 group` en `ctrl + 0x2A60 + idx*4`).
- `GetPlayerControl` (`0x50718B0` → `jmp 0x50718C0`, 441 llamadas) es el punto único donde `CTaskPlayerOnFoot` (`0x0F1B640`/`0x0BC0B90`), `0x04D8000` (movimiento/sprint/salto), `0x089E730`/`0x089F280` (aim/attack) y `CTaskJump` (`0x1B5`, vía `0x1083560`) leen el mando del jugador.

---

## Investigación parcial de Gemini recuperada en T3

El historial identifica la última ejecución como `gemini-pro-orchestrator`. No aparece un parche separado de Carbon. Mantener estas observaciones como pistas para T2 y T3.

- `GET_PLAYER_PED` en `0x45013E0` toma el índice como byte. `0x4B02E0` usa el global `0xAB56E38` para 0xFF y llama a `0x4B0330` para el resto. Esta última función solo devuelve un puntero para 0. `0x5172940` usa el mismo global. No asumir que el índice 1 resuelve al clon.
- En `0x50A8B0` se prepara un objeto de 0x58 bytes, con vtable `0x61A50E0`, y se entrega a `0x50AD60`. Falta verificar el contrato de texto y la visibilidad para P2 antes de vincularlo a los prompts. `0x50B0B5` escribe el campo +0xBD0 durante la inicialización y no prueba que sea un lector de texto.
- El wrapper HUD `0x44C27D0` carga un float y llama a `0x44EF330`. No se verificó que lea la opacidad del HUD. No usarlo como getter.

## Estado actual — DUO 0.3.9 en Vodka 0.8.1 (21 dic 2026)

- **Carpeta activa de mods (Vodka 0.8.1):** `F:\GTA VI\DUO Mods` (`ScriptHookVI.dll`, `shvi/plugins/GTA_VI_DUO.asi` **0.3.9** sin `LAB_PADS`, `shvi/input/SDL3.dll` con aislamiento `RB`/`LB`, y `duo-version.json` verificado 100% con `Check-DUO.ps1`).
- **Respaldo intacto de 0.3.8:** `F:\GTA VI fork\respaldo-038-Mods`.
- **Workspace de compilación y laboratorio aislado (`0.3.9`):** `F:\GTA VI fork\duo-combat-231638` (`C26\hookbuild` para `ScriptHookVI.dll`, `C26\build` para producción `GTA_VI_DUO.asi` + 4/4 `CTest`, `C26\sdlbuild` para `SDL3.dll`, `build` para sonda de laboratorio `--target story_probe`).
- **Código fuente sincronizado:** `F:\GTA VI\My only vice\My-only-vice\probe`.

### Hitos 1:1 nativos integrados y verificados en DUO 0.3.8 -> 0.3.9 (`game_scarlett_master.exe`, PE `1794606036`)

1. **Recogida 1:1 nativa de objetos del mundo para P2 (Prioridad 3, `0.3.9`):**
   - `shvi::world_get_all(SHVI_ENTITY_OBJECT, ...)` sufre límite de pool de referencias de script y omite pickups nuevos/altos.
   - **Solución 1:1 en `coop_ped_bridge.inl` (`VI_COOP_SCAN_PICKUP` / `VI_COOP_COLLECT_PICKUP`):**
     - Escanea directamente el pool nativo `g_CPickupCompPool` (`RVA 0xAAD4560`, estructura RAGE pool estándar: `+0x00 base`, `+0x08 elemSize`, `+0x0C capacity`, `+0x28 flagsArr`, `+0x30 liveMask`).
     - Decodifica posiciones empaquetadas por sector de 64 m (`entity + 0x70`: `{lx, ly, lz, int16 sectorX, int16 sectorY}`) mediante la rutina AVX nativa `DecodeWorldPos` (`RVA 0x4DC3790`).
     - Omite armas equipadas en peds usando `GetAttachParent` (`RVA 0x4DE6230`) mientras permite objetos apoyados en mesas/props (`type == 4`).
     - Recoge directo al `CInventory` propio de P2 (`0xA1xxxxxx`) vía `CPickupComp::CollectSwap` (`RVA 0x3AFBC30`), `CPickupComp::GiveRewards` (`RVA 0x3AFB550`) y `CPickupComp::ConsumeAndCleanup` (`RVA 0x3AFB710`), más helpers `GetObjPickupComp` (`0x0ADFB80`), `GetPickupComp2` (`0x4FA4A90`), `GetPickupReward` (`0x047CB80`), `GetPickupItemHash` (`0x0D154F0`), `IsWeaponPickupData` (`0x0D15840`) y `GetObjDisplayName` (`0x2FF4F50`).
     - Prompt 3D nativo (`[Y] RECOGER <NOMBRE>`), suprime abordaje de vehículos cuando hay pickup en rango, **0-delta estricto en P1 (`0xC0000003`)**, consumo/limpieza nativa del objeto del suelo (`live35 -> live34`) y auto-equipe para armas recogidas.
     - *Nota de alcance:* compras en mostradores/tiendas (café/consumibles vía scripts en `script.rpf`) quedan para fase posterior sobre `VI_COOP_INTERACT_FOCUS`.
2. **Combate desarmado `X` y agarre 1:1 nativo `R2` (Prioridad 1, `0.3.9`):**
   - Hooks `IsPlayerControlledPedDetour` (`RVA 0x52CD3A0`), `SelectPlayerMeleeDetour` (`RVA 0x46395C0`), `IsPlayerPedAlt` (`RVA 0x4DA28F0` acotado en `0x1A707A4`) y `CActionManager` (`RVA 0x5A966B0`) sobre el `CControl` virtual de P2 con buffer circular de 12 bytes.
   - `kActAim` + `kActGrapple` activos al agarrar con `R2` y `kActGripRelease` con pulso `edge=true` al soltar, eliminando estrangulamiento residual de IA tras soltar `R2`.
3. **Aislamiento de cambio rápido `RB`/`LB` de P2 (Prioridad 2, Astra / `0.3.9`):**
   - Integrado en `shvi/input/SDL3.dll`, `coop_input_bridge.*` y `story_probe.cpp` (evita que `RB`/`LB` de P2 interfieran con P1).
4. **Crímenes compartidos y grupo de relación de P2 (Prioridad 4, `0.3.9`):**
   - Hook `ReportCrimeEventDetour` (`RVA 0x1DD72B0`) que reatribuye el handle de P2 al de P1 en eventos de crimen reportados, más sincronización de grupo de relación (`group6f0783f5/6f0783f5`).
5. **Base conservada intacta desde `0.3.8`:**
   - Conducción 0-drift (`coop_vehicle_bridge.inl`).
   - Cadencia de disparo 1:1 nativa (`CFiringPattern::WantsToFire` + `m_fTimeBetweenShots`) y foco `1.000`.
   - Rueda nativa de P2 en `LB` (`ARMAS | OBJETOS`) con inventario `0xA1xxxxxx` y consumibles (Medicina/Adrenalina) independientes de P1.
   - Ícono de ventana "GTA VI PC" + Discord Rich Presence integrados.

## Estado completado (14 dic 2026) y pendientes
1. **[T1] COMPLETADO (`20249c9`):** puente 1:1 `VI_COOP_PED_CONTROL` (`coop_ped_bridge.inl` + `coop_ped_view.h`) con `g_p2ControlBuf` virtual (`0x38C0`), hooks `IsLocalPlayer` (`0x527F5C0`), `CPedIntelligence::ProcessTasks` (`0x2DB5BC0`) y `PedInputUpdate` (`0x04D8000`), salto/trepado nativo `0x0BC11E0`/`0x40D8EE0` (14/15 en matriz original, 23/26 no-ragdoll, 0 crashes), crouch estable, sprint L3 y combate/apuntado libre mejorado.
2. **[T2] COMPLETADO (`9dc44b8`):** puente `VI_COOP_INTERACT_FOCUS` sobre wrappers no-VEX `PLAYER_PED_ID` (`0x4504480`) y `GET_PLAYER_PED` (`0x45013E0`) solo en scripts del juego (`!t_inPluginTick`, lease 350 ms), menú de coche por asiento real, radio (`SKIP_RADIO_FORWARD`, bit 16), cajuela independiente de P1 y `GET_SCENARIO_POINTS_IN_AREA` blindado. Se confirmó que `_UI_PROMPT_REGISTER_BEGIN` (`0x44FBAD0`) dereferencia TLS `+0x1478` en `0x0D3B915` (nulo en ticks de plugin con contexto `none`), por lo que se mantiene el prompt 3D proyectado con 0 fallos SEH.
3. **[T3] COMPLETADO:** lectura nativa `VI_COOP_P1_HUD_HIDDEN` sobre `[0x1474FC260] + 0x460` + seguimiento de actividad del HUD de P1 para sincronizar `HudFade`, toggle `Municion P2` (`Infinita` / `Persistente`) en menú F9 persistido en `duo-input.cfg` con contador `clip/reserva`, y verificación segura de `player_lucia` (`Z=2500`).
4. **[Pendiente tras 0.3.9]:** pruebas en vivo con 2 mandos físicos / Parsec sobre `F:\GTA VI\DUO Mods` (`0.3.9`), interacciones de compras en tiendas para P2 (café/snacks vía `script.rpf` + `VI_COOP_INTERACT_FOCUS`) y cambio de personaje a Cal después de v1.0.

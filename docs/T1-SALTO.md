# T1 · Salto y locomoción de P2

Build 1794606036, DUO 0.3.6. El punto de partida es `9a3fea0`. T1 sigue en pruebas en el laboratorio aislado. La copia instalada sigue en la versión anterior.

## Medición de Hydrogen

La referencia es `F:\GTA VI fork\duo-lab-fixture\jump_matrix_shvi.log`, SHA-256 `00EDC82699BEBEA3604D1F3E028AA7FA58CB05060E0151E58B67CC3D69E7CE14`. El fixture deshabilitó el impulso Z en esta sesión. La sonda vio pasar las 19 tareas por el despacho. Eso no garantiza el despegue.

Se cuentan las muestras J de IS_PED_JUMPING y A de IS_ENTITY_IN_AIR durante los dos segundos posteriores a la emisión. ΔZ usa la máxima altura con J activo respecto a la última muestra al emitir. En el caso 7 da 0.14 m frente a 0.17 m si se incluye la subida fuera de J. Se exige al menos 0.10 m con J activo para registrar elevación. Las mediciones no demuestran por sí solas la calidad visual del movimiento.

| Caso | Método | Condición | J / A | ΔZ con J (m) | Resultado |
|---:|---:|---|---:|---:|---|
| 1 | 101 | Reposo directo, caída residual | 0 / 0 | 0 | Fallo |
| 2 | 102 | Reposo con preparación | 16 / 10 | 0.19 | Elevación |
| 3 | 103 | Caminar 400 ms | 23 / 12 | 0.38 | Elevación |
| 4 | 103 | Caminar 600 ms | 19 / 11 | 0.34 | Elevación |
| 5 | 103 | Caminar 800 ms | 23 / 13 | 0 | Plano |
| 6 | 103 | Caminar 1220 ms | 0 / 0 | 0 | Fallo |
| 7 | 104 | Correr 400 ms | 15 / 10 | 0.14 | Elevación |
| 8 | 104 | Correr 600 ms | 17 / 12 | 0.18 | Elevación |
| 9 | 104 | Correr 800 ms | 17 / 12 | 0.18 | Elevación |
| 10 | 104 | Correr 1220 ms | 17 / 0 | 0.17 | Elevación |
| 11 | 105 | Agachado quieto | 0 / 0 | 0 | Fallo |
| 12 | 108 | Agachado quieto directo | 0 / 0 | 0 | Fallo |
| 13 | 105 | Tras levantarse en reposo | 14 / 8 | 0.18 | Elevación |
| 14 | 106 | Agachado en movimiento | 13 / 7 | 0 | Plano |
| 15 | 106 | Tras levantarse en movimiento | 0 / 0 | 0 | Fallo |
| 16 | 107 | Apuntando quieto | 9 / 6 | 0.12 | Elevación |
| 17 | 108 | Apuntando quieto directo | 0 / 0 | 0 | Fallo |
| 18 | 108 | Apuntando en movimiento directo | 20 / 10 | 0.35 | Elevación |
| 19 | 107 | Tras soltar apuntado | 12 / 8 | 0.13 | Elevación |

Los casos 1, 12, 17 y 18 llaman directamente al nativo. Los otros 15 ejercitan el controlador, con 10 elevaciones, dos saltos planos y tres fallos. En 5 y 14 la velocidad al emitir era 1.45 m/s. En 6, 11 y 15 estaba activo el bit 0x10 de +0xE58. Es una correlación. En 11 el indicador de carrera ya estaba activo a 0.04 m/s y se apagó a 2.40 m/s. Los casos 8 a 10 superaron 2.9 m/s con ambos indicadores de marcha apagados.

## Recorrido observado

- TASK_JUMP (`0x44C6EF0`) entrega la referencia de entidad a `0x44E3330`. El wrapper no lee el booleano. El constructor `0x1934B20` asigna la vtable `0x66D57E0` y el tipo `0x1B7`.
- El despachador `0x1A5F680` llama a `0x1010140` en `0x1A5F9F5`. La sonda infiere aceptación al observar esa llamada dentro del despacho de P2. No mide directamente el salto a `0x1A5F9FC`.
- La sonda de Hydrogen identifica la máquina de estados en `0x1406F60`, la transición en `0x546C920` y el escáner en `0x40DB5D0`. Los casos 1 y 12 salen del estado 1 en un tick. En 3, 4, 7 y 18, J aparece después de 438–654 ms en estado 0.
- IS_PED_JUMPING (`0x4BD0EA0`) pasa por `0x4BE7660` y `0x4FA1860`. La comprobación `0x501FBB0` combina los bits 0x02 de +0xE40 y 0x80 de +0xE58.

## Ruta de jugador verificada en el laboratorio

Se descarta la aproximación forzada antes de TASK_JUMP. El candidato de 4 m alcanzó el umbral en 13/15 casos del controlador. Extender la distancia y el blend lo redujo a 12/15. La aproximación también desplazaba a P2 al saltar desde reposo.

En `native_paths_shvi.log` se inyectó INPUT_JUMP en P1. Los tres ensayos alcanzaron la ruta siguiente, sin la tarea 0x1B7.

1. La llamada de 0xBC0D7D obtiene la variante con 0x52DD5F0. 0xBC0D89 llama a 0xBC11E0 con el personaje y la variante.
2. 0xBC13F0 resuelve el componente con 0x5295A0. El escaneo de 0xBC46E0 y el despacho de 0xBC15D0 preceden a la petición de salto. La llamada en 0xBC162B usa el contexto del componente +0x10, los parámetros y un puntero a flags.
3. 0x40D8EE0 prepara la petición y llama a 0x40D9EC0 en 0x40D9125. La sonda reconoce al propietario del componente y el retorno 0x40D912A. El motor puede ajustar los flags antes de este punto.
4. La traza registra el constructor 0x2FDAA70 con retorno 0x42EEB43. 0x2FDA820 inicializa el tipo 0x1B5. El constructor por sí solo no identifica al personaje.

En P2, 0xBC11E0 devolvió cero en las 14 solicitudes observadas de 15 ensayos. En el caso 16 faltó el registro. No se aisló una comprobación única de identidad como causa. Log player_jump_shvi.log.20261213-235301.

El prototipo llamó a 0x40D8EE0 con los flags observados en P1, 0x10180 en reposo y 0x10100 en movimiento. Se verificaron las dos referencias al propietario, en +0 y +0x460. Se retrasó el caso 2 hasta 1000 ms para que terminara la caída de aparición. Resultado en player_jump_shvi.log.20261213-235636, 15/15 solicitudes de P2 por la ruta de jugador y 14/15 con elevación y fin de salto. El caso 10 dio 0.08 m con 24 muestras J. El avance horizontal se detuvo cerca de (-2404.4, -5669.9). La geometría del lugar es una posible interferencia, pendiente de confirmar.

El plugin implementa la petición en coop_ped_bridge.cpp. Valida cabecera PE, timestamp, firmas y propietario al pulsar el botón. La protección permite hasta 850 ms para iniciar la animación. Al observar J o A y después el fin de ambos indicadores, el control regresa sin esperar el resto de esa ventana. Si siguen activos, el límite es de 2 s. Sin sustitución global de P1, escritura de velocidad ni tarea de aproximación. Los hooks de observación quedan solo en el fixture.

En la serie del plugin instrumentado (player_jump_shvi.log), las 15 peticiones recorrieron ambos estados de 0x1B5 en P2. Trece superaron el umbral. En los casos 9 y 10, la coordenada Z descendió antes de J y el personaje se frenó cerca de (-2403.3, -5662.9). Los máximos durante J relativos a la emisión fueron -0.11 m y -0.05 m. Ambos tuvieron 26 muestras J sin A. No se cuentan como saltos físicos completos.

En el caso 20, la cabeza de P2 mantuvo una altura relativa de 0.02–0.03 m entre 2150 y 2750 ms al moverse agachado y disparar, frente a 0.45–0.51 m de pie en el caso 22. Se midieron tres marcas de disparo en ambos. Falta comprobar la postura de los brazos y el apuntado visual. El caso 21 registró el cambio de estado de L3 de 0 a 1 y de vuelta a 0. La velocidad fue variable.

## Comparación de las carreras y revisión del puente

Hydrogen distinguió la parada espacial de la primera ruta (0.17–0.21 m/s cerca de -2404.42, -5669.89) de la reducción a marcha. En la segunda ruta, casos 9 y 10, 62 ms después de entrar en el estado 1 de 0x1B5, P2 cayó de 5.2 a 1.31 m/s. Las piernas completaron el ciclo sin A. En los casos 7 y 8 se cruzó el mismo punto a más de 5 m/s. Los cuatro tenían flags 0x10000. Solo 9 y 10 habían recibido una segunda tarea 0x108 antes de pedir el salto. También cambiaban velocidad y fase del paso.

La serie sprint_pairs_shvi.log comparó 31–32 sin salto, 33–34 y 41–42 con el puente, 35–36 ajustando solo el bit 0x100, 37–38 manteniendo la orden de carrera y 39–40 combinando ambos. Sin salto se alcanzaron 5.79–5.99 m/s. Los casos 36 y 38 volvieron a caer a 1.31 m/s. Los casos 35, 37 y 40 tuvieron condiciones iniciales anómalas. Se descartaron esas modificaciones y se archivaron los archivos del experimento solo en el fixture. Para las repeticiones posteriores se deja 1 s de estabilización y se anula la velocidad residual exclusivamente al recolocar el personaje en el laboratorio.

Tras la revisión de Neon, el puente verifica las imágenes de P1 y P2 y sus identificadores. Limita SEH a fallos de lectura durante la validación. No exige MEM_IMAGE porque Vodka mapea la imagen del juego. El controlador evita mantener la protección tras finalizar el salto y recupera la tasa normal de movimiento al salir de cuclillas. Se conserva wasMoving para detener la tarea previa si se suelta la palanca durante el salto.

## Arranque con Vodka 0.7.1

Si el arranque se queda en 11 dibujos por frame antes de cargar los scripts, comprobar la pantalla de perfil. En el laboratorio apareció el selector PLAYER A. El runner run_combined_jump.ps1 usa LARP_INPUT_SCRIPT apuntando a lab_profile_input.txt dentro del fixture, con pulsaciones de A durante el arranque, antes de la matriz. Se aplica exclusivamente al proceso de prueba. Hubo también un arranque con timeout de SDL y fallback de Vodka a XInput, lo que deja DUO en espera del protocolo SDL. Ese intento no produjo datos de salto.

## Repetición

El laboratorio usa run_player_jump.ps1 en duo-lab-fixture, el plugin instrumentado en duo-lab-test-stage y los datos aislados de DUO-036\data. Verificar que no haya otra instancia de Vodka. El segundo recorrido gira 90 grados únicamente los casos 7 a 10 para contrastar la trayectoria. No mezclar las dos series.

Desde el repo ejecutar `python native/check_jump_matrix.py --player "F:\GTA VI fork\duo-lab-fixture\player_jump_shvi.log"`. Requiere una única solicitud aceptada, una entrada de movimiento de P2 con retorno de jugador en el mismo tick, transiciones 1 y 2 de la misma tarea 0x1B5 de P2 (retornos 0x2FDB2A5 y 0x2FE0E8A), ausencia de tarea 0x1B7, elevación y salida de J/A. La matriz original de Hydrogen usa la misma herramienta sin --player. Revisar por separado las pruebas 20 a 22 de postura, L3 y apuntado.

## Cierre T1: Puente 1:1 en `ScriptHookVI.dll` (`coop_ped_bridge.inl`, 14 dic 2026)

- Se implementó `VI_COOP_PED_CONTROL` (`probe/coop_ped_view.h` + `probe/coop_ped_bridge.inl`) con `g_p2ControlBuf` virtual (`0x38C0`) y 3 hooks quirúrgicos: `IsLocalPlayer` (`0x527F5C0`), `CPedIntelligence::ProcessTasks` (`0x2DB5BC0`) y `PedInputUpdate` (`0x04D8000`), compartiendo `GetPlayerControl` (`0x50718C0 -> &g_p2ControlBuf`) vía `coop_spoof` en `coop_vehicle_bridge.inl`.
- No se spoofa `IsPlayerPed`/`IsPlayerPedAlt` (`0x4E238F0`/`0x4DA28F0`) a pie porque `0x0E23D76` -> `0x4DA6540` asume componente ECS `CPlayerInfo` no nulo y escribía en `NULL+0x3BA` al aterrizar; restringir el spoofing a `IsLocalPlayer` + `GetPlayerControl` eliminó el crash por completo.
- El despacho nativo `0x0BC11E0` (trepado/vault/salto) + respaldo `0x40D8EE0` escribe el heading deseado en `CPedMotionData+0x1550` y corre dentro del contexto spoofeado.
- **Resultado medido en `combined_jump_shvi.log` (Vodka 0.7.1, 30/30 casos completados sin crash, filtro estricto `t >= 500 ms`):**
  - Matriz original de controlador (15 casos): **14/15 aprobados** (frente a 10/15 en línea base de Hydrogen); 100% en reposo (`+0.16 m`), caminata 400/600/800/1220 ms (`+0.15..+0.16 m`), agachado estático y móvil (`+0.15..+0.16 m`), apuntado (`+0.15..+0.16 m`) y carrera 400–800 ms (`+0.21..+0.22 m` a `4.1–5.98 m/s`).
  - Pendiente opuesta (`seq=23..26`): **4/4 aprobados** (`+0.24..+0.32 m` a `5.39–6.08 m/s`).
  - Total no-ragdoll: **23/26 aprobados** (`seq=33` sufrió ragdoll externo al teleport; únicamente 3 de 4 repeticiones de sprint 1220 ms bajada en `(-2403.2, -5663.0)` cayeron a `1.31 m/s`).
  - `seq=20` (agachado+disparo), `seq=21` (L3 toggle doble), `seq=22` (caminar+apuntar+disparar) verificados; promovido a `F:\GTA VI\DUO Mods` con `Check-DUO.ps1` `EXIT=0` y `ctest` **4/4 Passed**.

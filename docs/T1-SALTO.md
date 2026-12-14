# T1 · Salto y locomoción de P2

Build 1794606036, DUO 0.3.6. El punto de partida es `9a3fea0`. El candidato está pendiente de prueba en el juego. La copia instalada sigue en la versión anterior.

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

## Candidato y verificación

El controlador conserva la carrera o inicia una aproximación en la dirección del mando o del personaje. Ensaya el salto al detectar carrera desde 1.6 m/s o velocidad desde 2.8 m/s, con una espera máxima objetivo de 600 ms. Estos valores son hipótesis. La tarea se emite una sola vez y queda protegida 850 ms desde la emisión, hasta 2 s si el salto o el vuelo siguen activos. No se escribe velocidad ni posición para despegar.

En el fixture, `hydrogen_baseline` conserva las fuentes instrumentadas previas. `run_t1_candidate.ps1` comprueba que no haya otra instancia, copia únicamente el plugin instrumentado al stage y genera `t1_candidate_shvi.log`. Usa la copia de datos de prueba en `DUO-036\data`. El script anterior y su fichero de comandos corresponden al fixture anterior.

Desde la raíz del repo, ejecutar `python native/check_jump_matrix.py "F:\GTA VI fork\duo-lab-fixture\t1_candidate_shvi.log"`. El código de salida es distinto de cero si falta una traza, se repite o rechaza una tarea, o algún caso del controlador carece de elevación. Revisar aparte los casos 20 (agachado, movimiento, apuntado y disparo), 21 (dos pulsaciones de L3) y 22 (apuntado de pie), y comprobar que P1 conserva el control. Para promover usar exclusivamente la compilación limpia de `my-only-vice-build`.

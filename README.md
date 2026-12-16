# GTA VI DUO 0.3.5

Para Vodka 0.7.0 usa el [paquete de Mods](native/README.md) y la [guía de compilación nativa](native/BUILD.md). El launcher carga ScriptHookVI desde una carpeta externa. DUO se abre con F12.

---

## Versión anterior para Vodka 0.6.0

### GTA VI DUO 0.1.1 · Prueba local

Mod para dos jugadores en modo historia con Vodka 0.6.0 x64 y la versión 1.0.2.1 del juego. Derivado de [4PlayersCoop](https://github.com/vyksav/4PlayersCoop) de vyksav y de la [adaptación a Vodka de ToxiCreep](https://github.com/ToxiCreep/4PlayersCoopVodka0.6.0). Se distribuye bajo GPL con las licencias de sus componentes. No incluye el juego ni sus modelos.

## Cómo jugar

Con Vodka configurado y cerrado, extrae el ZIP de Windows junto a vodka.exe. Abre Play-DUO.cmd. La instalación portátil usa duo/data para una copia de la partida en el primer inicio. Comparte la caché gráfica con Vodka. Evita abrir ambos a la vez. La instalación local con carpeta propia usa Jugar-DUO.cmd y data.

En modo historia abre el menú con **F8** o **RB/R1 + izquierda en la cruceta**. Selecciona **Activar P2** y revisa **Controles** si necesitas invertir los mandos. L3 + R3 queda libre. Al crear al invitado, DUO busca el modelo de Lucía en la partida. Si no está disponible se usa el de P1. Cambia de personaje a pie. El cambio vuelve a crear al invitado.

| Acción de P2 | Mando Xbox / PlayStation | Teclado |
| --- | --- | --- |
| Saltar | X / cuadrado | Espacio |
| Correr | A / cruz | Mayús |
| Entrar o salir | Y / triángulo | F |
| Recoger | B / círculo | E |
| Rueda del invitado | Mantener LB / L1 y elegir con el stick derecho | Tab + WASD |
| Selección siguiente | Pulsar LB / L1 | Pulsar Tab |
| Apuntar | LT / L2 | Botón derecho |
| Cambiar zona | Stick derecho, una vez | — |
| Cambiar objetivo | Dos toques en la misma dirección en 420 ms, pasando por el centro | — |

La cámara compartida se activa en el menú o con Ctrl + 6. Gira con la vista de P1 y cede al juego cuando ambos viajan juntos. Si P2 conduce, P1 puede solicitar un asiento de pasajero con el botón habitual de entrada. La radio y los ajustes del coche siguen con los controles originales.

## Estado y límites de la prueba

- DUO guarda el inventario local de P2 en data/duo-p2.dat. Copia el equipo que reconoce de P1 y añade objetos nuevos sin rellenar la reserva ya guardada. Las recogidas se procesan a través de P1 y pueden beneficiar a ambos. El invitado recibe el incremento de munición que se pueda medir. Con el inventario de P1 lleno, puede no detectarse.
- La rueda es propia. Algunas armas solo admiten una colección visual aproximada. Los indicadores de vida y energía usan datos del juego. Foco indica el tiempo de apuntado del invitado y se regenera al soltar. No activa la habilidad de historia.
- Al apuntar a pie o desde el asiento de pasajero, P2 busca al personaje humano o vehículo más cercano en pantalla, salvo compañeros y vehículos ocupados por los jugadores. La selección puede incluir personajes detrás de obstáculos.
- Compilado y probado con entradas simuladas y carga del plugin. Faltan las pruebas en una partida con dos mandos, el rendimiento, los modelos disponibles en cada capítulo y la interacción de los asientos con el motor.

Consulta [BUILD-VODKA.md](BUILD-VODKA.md) para compilar, [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) para atribuciones y [LICENSE](LICENSE) para la licencia.

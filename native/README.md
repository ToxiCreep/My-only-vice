# GTA VI DUO 0.3.5 · Vodka nativo

Para modo historia local. Preparado para Vodka 0.7.0 x64 y el título 1.0.2.1. Esta versión se probó en historia con entradas simuladas. Quedan por comprobar los dos mandos físicos, Parsec y la entrada con un NPC al volante. Incluye un ScriptHook VI adaptado, una compilación de SDL 3.4.20 para separar los mandos y el plugin de DUO. Conserva el ejecutable y el menú de Vodka.

## Instalación

1. Cierra el juego. Descomprime el paquete en una carpeta dedicada fuera de la instalación, por ejemplo D:\DUO Mods.
2. En Vodka abre Mods, activa Native mods y elige esa carpeta en Extra mods folder. Pulsa Refresh. El cargador aparece como ScriptHookVI. Si ya tienes otro ScriptHook VI, usa solo una copia. No instales el .asi suelto junto al ejecutable.
3. Inicia el modo historia. Usa F12 para abrir el menú y elige Activar P2. F8 conserva la función de Vodka. Revisa Controles si se invierten los jugadores. Para volver al modo normal desactiva ScriptHookVI desde Mods con el juego cerrado.

## Controles de DUO 0.3.5

- Abre MY ONLY VICE con F12. Navega con las flechas, la cruceta o el stick izquierdo; Enter/A/Cruz confirma y Retroceso/B/Círculo regresa. Izquierda con LB, L1, RB o R1 queda libre.
- B o Círculo alterna la postura agachada. Al avanzar agachada, Lucía camina a paso corto. A o X en Xbox y Cruz o Cuadrado en PlayStation piden un salto. Pulsa el stick izquierdo para correr. El salto usa un impulso cuando el juego ignora la animación. Con teclado asignado a P2, usa Z y Espacio.
- El stick izquierdo dirige a P2 según la cámara. Camina incluso a máxima inclinación. Mantén L3 o Shift para correr. La dirección del vehículo gira y regresa al centro de forma progresiva.
- Usa Y, Triángulo o E para interactuar con un punto de actividad cercano. Repite el botón o mueve el stick para salir. El juego decide qué puntos admiten al personaje. Las acciones exclusivas de misiones y los objetos con scripts propios pueden seguir reservados a P1.
- Detrás de un coche detenido pulsa Y, Triángulo, derecha en la cruceta o E para abrir o cerrar la cajuela. Para pedir acceso a la caja, sitúa a los dos jugadores detrás de la cajuela abierta y vuelve a mantener Y, Triángulo o E. Suelta para salir. El inventario es el de la partida de P1. Si el coche o la posición de P1 no ofrecen la caja puede abrirse el selector normal.
- Pulsa Y, Triángulo o F una vez para que P2 camine hasta la puerta y suba. Pulsa otra vez para cancelar. Si la puerta queda bloqueada, acércate y vuelve a intentarlo después de ocho segundos.
- Si conduce P2, P1 pulsa Y, Triángulo o F cerca del coche para subir de copiloto. Suelta y vuelve a pulsar para salir. La entrada normal usa la animación del coche. DUO conserva una corrección de asiento si el juego expulsa a un ocupante. Si Jason sigue atascado, usa F12 y Bajar a P1 del coche.
- Cuando ambos van en el mismo coche, P2 puede pulsar izquierda para enviar la orden al menú de vehículo del juego. Mantén izquierda para compartir la selección con el stick derecho, LB y RB (L1 y R1), aceptar y volver. Si P2 usa teclado y P1 mando, mantén la flecha izquierda y usa arriba, abajo, Re Pág, Av Pág, Enter o Retroceso. Las opciones disponibles dependen del asiento y de la interfaz que el juego habilite para P1.
- Si P2 conduce, mantén abajo en la cruceta y pulsa A o Cruz para el motor, X o Cuadrado para los faros, Y o Triángulo para la cajuela y B o Círculo para tu ventanilla. Con teclado mantén la flecha abajo y pulsa 1, 2, 3 o 4 en el mismo orden. Si P2 es pasajero solo queda el atajo de su ventanilla. Acelerar o dar reversa vuelve a encender el motor. Los faros pasan por encendido, apagado y automático. Suelta abajo para bajar del vehículo. El menú compartido de la izquierda sigue mostrando lo que el juego ofrece a P1.
- Junto a la puerta de un vehículo detenido con un NPC al volante, pulsa Y, Triángulo o F para intentar tomarlo. El juego puede rechazar la entrada. DUO excluye a los jugadores y respeta las reservas de asiento.
- DUO coloca los avisos junto a la puerta, la cajuela o el punto de actividad cuando puede ubicarlo en pantalla. Si Parsec presenta un mando como Xbox verás Y.
- Al activar P2, DUO usa a la compañera de historia si está junto a Jason, visible, a pie y con movimiento y colisiones activos. En caso contrario crea una copia. F12 indica cuál controlas junto a Reunir jugadores.
- Si ya controlas una copia, elige F12 y Llamar a Lucia en modo libre con ambos a pie. Deja libre el mando de P1 durante dos segundos. DUO solicita el reencuentro a través del menú de pareja y espera hasta 45 segundos mientras puedes seguir jugando. Si Lucía ya está cerca verás Usar a Lucia original. Puedes detener la espera con Cancelar llamada.
- La llamada depende de que la historia permita el reencuentro. Si todavía no has desbloqueado a Lucía o no llega, P2 conserva la copia. La opción no adelanta misiones. Si aparece No disponible, puedes reintentar más tarde. La llegada de la original después de desbloquearla sigue pendiente de validación en partida.
- Con la Lucía original junto a Jason, pulsa derecha en la cruceta o E para solicitar que se tomen de la mano. El juego decide si acepta el gesto. La cajuela tiene prioridad. Con la copia no hay acciones de pareja.
- P1 conserva su interfaz. P2 aparece debajo en la esquina superior izquierda. Los iconos con círculo se cargan de duo-stats.png junto al plugin. DUO los dibuja con las barras de vida, energía y foco a escala de la pantalla final. El foco de la copia representa el tiempo de apuntado disponible. El selector y la munición aparecen debajo. Mantén LB, L1 o Tab y elige con el stick derecho o WASD.
- En F12 puedes poner el HUD de P2 en Con iconos, Solo barras u Oculto. Los avisos siguen disponibles. DUO deja libre el canal de subtítulos y objetivos.
- La mira de P2 usa tres triángulos equiláteros verdes sin texto.

## Qué se conserva

- Vodka usa su propia partida y sus ajustes gráficos. El perfil de P2 y la asignación de controles se guardan en %LOCALAPPDATA%\GTA-VI-DUO. El mod nunca incluye partidas personales.
- El lector de mandos usa SDL en esa sesión para evitar que la entrada nativa de PlayStation llegue dos veces. Puede cambiar la vibración y los gatillos adaptativos. La opción del lanzador no se modifica.
- El primer mando detectado va a P1 y el siguiente a P2. La distribución se puede cambiar. Mantén L1 o LB para elegir con el stick derecho. Ctrl + 6 alterna la cámara compartida.
- Si la versión del lector de mandos no coincide, DUO espera y lo indica en shvi\shvi.log. La ruta normal de entrada se restablece al dejar de recibir datos del plugin durante medio segundo.

## Actualizaciones

Con el juego cerrado, instala la actualización de Vodka normalmente. Si eliges otra carpeta para Vodka, revisa Extra mods folder. Para actualizar DUO, extrae la nueva versión en otra carpeta y selecciónala. Mantén la anterior para poder volver a ella. El archivo duo-version.json identifica la compilación probada, los componentes y el protocolo de entrada. La versión del mod puede cambiar independientemente del número de versión de Vodka.

Ejecuta Check-DUO.ps1 desde PowerShell para comprobar los archivos, la versión del juego y el último registro. Un ejecutable nuevo se marca como pendiente de prueba. Un cambio del sistema de mods, el lector de mandos o el juego puede requerir actualizar esta integración. Las comprobaciones del registro se completan al entrar en la historia y activar P2.

## Créditos

Derivado de 4PlayersCoop de vyksav y de la adaptación de ToxiCreep. ScriptHook VI de modpapi con extensiones de cámara y entrada de DUO. SDL incluye cambios en la lectura y selección de mandos. Consulta las licencias adjuntas y el paquete de fuentes correspondiente.

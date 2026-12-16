# Proyecto Auto — Prototipo con ESP32 y FreeRTOS

Firmware en C para un auto basado en ESP32. La prueba actual integra un sensor ultrasónico HC-SR04 y un controlador de motores L298N. Su objetivo es observar cómo una medición de distancia genera un evento y cómo la tarea de motores reacciona al recibirlo.

## Código de la prueba

La prueba se ejecuta al iniciar el firmware. `app_main()` inicializa los periféricos, crea una cola de eventos `eEvent` y arranca dos tareas de FreeRTOS.

-(main/main.c) | Inicializa el HC-SR04 y el L298N. Crea la cola `queue_events` y arranca las tareas. |

-(main/sensors/HC-SR04/hcsr04.c) | Mide la duración del pulso `ECHO`, calcula la distancia en centímetros y envía el evento correspondiente. |

-(main/sensors/L298N/l298n.c) | Configura las salidas de dirección y PWM. Consume los eventos, actualiza el estado y aplica la salida de los motores. |

-(main/sensors/fsm_types.h) | Declara los tipos de eventos y estados de la máquina de estados. |

-(components/lsm9ds1/) | Contiene el componente de la IMU LSM9DS1, pendiente de integración en el flujo de la prueba. |

### Flujo de eventos

`task_sensors` mide la distancia y espera 200 ms antes de iniciar la siguiente iteración. Para una lectura válida, publica `EV_OBSTACLE_DETECTED` si la distancia es de 20 cm o menos, o `EV_PATH_CLEAR` si es mayor. Si la lectura expira, registra el fallo y omite el envío de un evento.

`task_motors` consulta la cola en un bucle con una espera de 20 ms por iteración. Al recibir `EV_OBSTACLE_DETECTED` durante el avance, pasa a `STATE_AVOIDING_OBSTACLE` y aplica la salida de detención. Al recibir `EV_PATH_CLEAR` desde ese estado, vuelve a `STATE_FOLLOWING_LINE` y reanuda la prueba de avance.

## Hardware y GPIO

Se necesita una placa ESP32, un cable USB de datos, un sensor HC-SR04, un controlador L298N y los motores del prototipo.

| Módulo | Señal | GPIO del ESP32 |
| HC-SR04 | `TRIG` | 21 |
| HC-SR04 | `ECHO` | 17 |
| L298N | `ENA` / `ENB` (PWM) | 14 / 25 |
| L298N | `IN1` / `IN2` | 26 / 27 |
| L298N | `IN3` / `IN4` | 32 / 33 |

Para la salida `ECHO` del módulo es de 5V, por lo que se usa un divisor de voltaje de 5V a 3.3V antes de conectarla al GPIO del ESP32.

## Compilar, flashear y abrir el monitor serie

La configuración local del proyecto se generó con **ESP-IDF v6.1** para el objetivo `esp32`.

1. Abre una terminal con ESP-IDF activado y entra en la raíz del repositorio, donde está `CMakeLists.txt`.

2. Conecta la placa por USB y reemplaza el puerto del ejemplo por el de tu placa, el metodo de flasheo tiene que ser UART.

3. Apreta el icono de fuego que buildea, flashea y monitorea la aplicación en ejecución.

## Prueba de banco y evidencia

Con el auto apoyado de modo que las ruedas puedan girar libremente, abre el monitor y pon un obstaculo frente al sensor. Usa las distancias reportadas por el firmware para comprobar cada caso de 0 a 20 cm de distancia para actuar con el frenado del vehículo.

Salidas:
| Lectura válida mayor a 20 cm al iniciar | Se registra `Distancia:` y el firmware permanece en el estado inicial de avance de prueba. |
| Lectura válida de 20 cm o menos durante el avance | Se registra `Obstaculo a <= 20 cm -> Frenando motores` al cambiar de estado. Los motores se detienen. |
| Lectura válida mayor a 20 cm después de detenerse | Se registra `Camino despejado -> Avanzando` al volver al estado de avance. |
| Lectura inválida por tiempo de espera | Se registra una advertencia. La tarea no envía un evento y la máquina conserva su estado. |


## Estado actual

| Función | Estado |
| Medición ultrasónica, cola de eventos y salida de detención/reanudación | Implementadas en el código de la prueba. Registrar arriba el resultado en la placa. |
| Seguimiento de línea negra | Pendiente. `STATE_FOLLOWING_LINE` es el estado inicial y aplica una secuencia de avance con PWM de prueba. |
| Evasión de obstáculos y recálculo de ruta | La detección activa la detención. La maniobra de evasión y el recálculo siguen pendientes. |
| Semáforo | La tarea de motores contempla detenerse por rojo y reanudar por verde. Falta el emisor de esos eventos y el comportamiento de reducción de potencia por amarillo. |
| Fin del recorrido | El evento y el estado están declarados. Falta detectar la meta, procesar la transición y detener los motores al completar el recorrido. |
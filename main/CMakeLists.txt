idf_component_register(
    SRCS "main.c"
         "sensors/HC-SR04/hcsr04.c"
         "sensors/L298N/l298n.c"
         "sensors/TCS34725/tcs34725.c"

    INCLUDE_DIRS "."
                "sensors"
                "sensors/HC-SR04"
                "sensors/L298N"
                "sensors/TCS34725"
)
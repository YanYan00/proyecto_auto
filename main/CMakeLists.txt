idf_component_register(
    SRCS "main.c"
         "sensors/HC-SR04/hcsr04.c"
         "sensors/L298N/l298n.c"
    INCLUDE_DIRS "."
                "sensors"
                "sensors/HC-SR04"
                "sensors/L298N"
)
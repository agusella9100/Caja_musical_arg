idf_component_register(
    SRCS "main.c"
         "drivers/joystick.c"
         "drivers/rc522.c"
         "drivers/led_ring.c"
         "tasks/task_app_fsm.c"
         "tasks/task_joystick.c"
         "tasks/task_rfid.c"
         "tasks/task_led.c"
    INCLUDE_DIRS "." "tasks" "drivers"
)
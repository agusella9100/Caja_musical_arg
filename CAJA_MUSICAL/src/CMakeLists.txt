idf_component_register(
    SRCS "main.c"
         "tasks/task_app_fsm.c"
    INCLUDE_DIRS "." "tasks" "drivers"
)
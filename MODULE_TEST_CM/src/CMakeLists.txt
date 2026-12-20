# This file was automatically generated for projects
# without default 'CMakeLists.txt' file.

FILE(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.*)


idf_component_register(
    SRCS "main.c"
         "tests/test_rc522.c"
         "tests/test_led_ring.c"
         "tests/test_audio.c"
         "tests/test_joystick.c"
          # ir agregando los archivos que vaya haciendo en /tests
        
            # "tests/test_joystick.c" 
    INCLUDE_DIRS
        "."
        "tests"
    EMBED_FILES "tests/test_song.wav"
)



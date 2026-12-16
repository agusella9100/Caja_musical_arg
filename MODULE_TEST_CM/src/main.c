#include "tests/test_rc522.h"
#include "tests/test_led_ring.h"
// #include "tests/test_audio.h"
// #include "tests/test_joystick.h"

// Definí los IDs de tus pruebas
#define TEST_RC522      1
#define TEST_AUDIO      2
#define TEST_JOYSTICK   3
#define TEST_LED_RING   4

// >>> CAMBIÁ SOLO ESTA LÍNEA PARA ELEGIR QUÉ PROBAR <<<
#define ACTIVE_TEST     TEST_LED_RING

void app_main(void) {
#if ACTIVE_TEST == TEST_RC522
    
    test_rc522_run();
#elif ACTIVE_TEST == TEST_AUDIO
    // test_audio_run();
#elif ACTIVE_TEST == TEST_JOYSTICK
    // test_joystick_run();
#elif ACTIVE_TEST == TEST_LED_RING
     test_led_ring_run();
#else
    #error "ACTIVE_TEST no es valido"
#endif
}
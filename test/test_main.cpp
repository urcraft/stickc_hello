#include <unity.h>

#ifdef ARDUINO
#include <Arduino.h>
#endif

void runLifeSimTests();
void runWaterSimTests();

void setup() {
#ifdef ARDUINO
    delay(2000);
#endif
    UNITY_BEGIN();
    runLifeSimTests();
    runWaterSimTests();
    UNITY_END();
}

void loop() {
}

#ifndef ARDUINO
int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    setup();
    return 0;
}
#endif

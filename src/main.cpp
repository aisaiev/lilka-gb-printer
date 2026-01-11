#include "application.h"
#include <Arduino.h>

Application app;

void setup() { app.begin(); }

void loop() { app.run(); }
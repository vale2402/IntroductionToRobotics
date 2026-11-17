#pragma once

#include "freertos/FreeRTOS.h"

void buttonPollingTask(void *pvParameters);
void elevatorControlTask(void *pvParameters);
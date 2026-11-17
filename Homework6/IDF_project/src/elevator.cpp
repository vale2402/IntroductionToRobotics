#include "elevator.h"
#include "hardware.h"
#include "esp_log.h"

static const char *TAG = "ELEVATOR_LOGIC";

enum class ElevatorState : uint8_t {
    DOORS_OPEN,
    DOORS_CLOSING,
    MOVING,
    ARRIVING,
    FAULT_EMERGENCY
};

enum class Direction : int8_t {
    IDLE = 0,
    UP = 1,
    DOWN = -1
};

ElevatorState currentState = ElevatorState::DOORS_OPEN;
ElevatorState previousStateBeforeFault = ElevatorState::DOORS_OPEN;
uint8_t currentFloor = 1;
Direction travelDirection = Direction::IDLE;

bool floorRequests[4] = {false, false, false, false};

TickType_t stateStartTick = 0;
bool movingLedState = false;
TickType_t lastBlinkTick = 0;

constexpr uint32_t DEBOUNCE_MS      = 30;
constexpr uint32_t DOORS_OPEN_MIN   = 1200;
constexpr uint32_t DOORS_CLOSING_MS = 1500;
constexpr uint32_t FLOOR_TRAVEL_MS  = 2000;
constexpr uint32_t ARRIVING_MS      = 800;
constexpr uint32_t MOVING_BLINK_MS  = 250;

uint8_t getNextTargetFloor() {
    if (travelDirection == Direction::UP) {
        for (uint8_t f = currentFloor + 1; f <= 3; f++) {
            if (floorRequests[f]) return f;
        }
        for (uint8_t f = currentFloor - 1; f >= 1 && f <= 3; f--) {
            if (floorRequests[f]) {
                travelDirection = Direction::DOWN;
                return f;
            }
        }
    } else if (travelDirection == Direction::DOWN) {
        for (uint8_t f = currentFloor - 1; f >= 1 && f <= 3; f--) {
            if (floorRequests[f]) return f;
        }
        for (uint8_t f = currentFloor + 1; f <= 3; f++) {
            if (floorRequests[f]) {
                travelDirection = Direction::UP;
                return f;
            }
        }
    } else {
        for (uint8_t f = 1; f <= 3; f++) {
            if (floorRequests[f]) {
                if (f > currentFloor) travelDirection = Direction::UP;
                else if (f < currentFloor) travelDirection = Direction::DOWN;
                else travelDirection = Direction::IDLE;
                return f;
            }
        }
    }
    travelDirection = Direction::IDLE;
    return 0;
}

void requestFloor(uint8_t floor) {
    if (floor < 1 || floor > 3) return;

    if (currentState == ElevatorState::DOORS_OPEN && currentFloor == floor) {
        ESP_LOGW(TAG, "Already at Floor %d with doors open", floor);
        startBuzzerTone(800, 100); // Short confirmation beep that doors are already open
        return;
    }

    if (!floorRequests[floor]) {
        floorRequests[floor] = true;
        setFloorLed(floor, 1);
        ESP_LOGI(TAG, "Floor %d requested (Core: %d)", floor, xPortGetCoreID());
    }
}

struct ButtonConfig {
    gpio_num_t pin;
    uint8_t floor;
    bool isFloorBtn;
    bool rawPressed;
    bool stablePressed;
    TickType_t lastChangeTick;
};

void buttonPollingTask(void *pvParameters) {
    ButtonConfig cfg[5] = {
        {BTN_FLOOR_1, 1, true, false, false, 0},
        {BTN_FLOOR_2, 2, true, false, false, 0},
        {BTN_FLOOR_3, 3, true, false, false, 0},
        {BTN_DOOR_CTRL, 0, false, false, false, 0},
        {BTN_EMERGENCY, 0, false, false, false, 0}
    };

    while (true) {
        TickType_t now = xTaskGetTickCount();

        for (int i = 0; i < 5; i++) {
            bool currentRaw = (gpio_get_level(cfg[i].pin) == 0);
            if (currentRaw != cfg[i].rawPressed) {
                cfg[i].rawPressed = currentRaw;
                cfg[i].lastChangeTick = now;
            }

            if ((now - cfg[i].lastChangeTick) >= pdMS_TO_TICKS(DEBOUNCE_MS)) {
                if (cfg[i].rawPressed != cfg[i].stablePressed) {
                    cfg[i].stablePressed = cfg[i].rawPressed;
                    if (cfg[i].stablePressed) {
                        if (cfg[i].isFloorBtn) {
                            requestFloor(cfg[i].floor);
                        } else if (cfg[i].pin == BTN_DOOR_CTRL) {
                            if (currentState == ElevatorState::DOORS_OPEN) {
                                stateStartTick = now;
                                ESP_LOGI(TAG, "Door Control: Doors held open");
                                startBuzzerTone(400, 150);
                            } else if (currentState == ElevatorState::DOORS_CLOSING) {
                                ESP_LOGI(TAG, "Door Control: Closing accelerated");
                                stateStartTick = now - pdMS_TO_TICKS(DOORS_CLOSING_MS);
                            }
                        } else if (cfg[i].pin == BTN_EMERGENCY) {
                            if (currentState != ElevatorState::FAULT_EMERGENCY) {
                                previousStateBeforeFault = currentState;
                                currentState = ElevatorState::FAULT_EMERGENCY;
                                gpio_set_level(LED_MOVING, 1);
                                startBuzzerTone(2000, 1000);
                                ESP_LOGE(TAG, "EMERGENCY STOP ACTIVATED!");
                            } else {
                                ESP_LOGI(TAG, "Emergency cleared. Resuming system.");
                                gpio_set_level(LED_MOVING, 0);
                                currentState = previousStateBeforeFault;
                                stateStartTick = now;
                            }
                        }
                    }
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}

void elevatorControlTask(void *pvParameters) {
    displayFloor(currentFloor);
    stateStartTick = xTaskGetTickCount();
    ESP_LOGI(TAG, "Elevator Controller Started on Core %d", xPortGetCoreID());
    ESP_LOGI(TAG, "State: DOORS_OPEN");

    while (true) {
        TickType_t now = xTaskGetTickCount();
        updateBuzzer(now);

        switch (currentState) {
            case ElevatorState::FAULT_EMERGENCY:
                vTaskDelay(pdMS_TO_TICKS(50));
                break;

            case ElevatorState::DOORS_OPEN: {
                uint8_t nextFloor = getNextTargetFloor();
                if (nextFloor > 0 && (now - stateStartTick) >= pdMS_TO_TICKS(DOORS_OPEN_MIN)) {
                    if (nextFloor == currentFloor) {
                        floorRequests[currentFloor] = false;
                        setFloorLed(currentFloor, 0);
                        stateStartTick = now;
                    } else {
                        ESP_LOGI(TAG, "State: DOORS_CLOSING");
                        startBuzzerTone(600, 250);
                        currentState = ElevatorState::DOORS_CLOSING;
                        stateStartTick = now;
                    }
                }
                break;
            }

            case ElevatorState::DOORS_CLOSING:
                if ((now - stateStartTick) >= pdMS_TO_TICKS(DOORS_CLOSING_MS)) {
                    uint8_t target = getNextTargetFloor();
                    ESP_LOGI(TAG, "Destination: Floor %d", target);
                    ESP_LOGI(TAG, "State: MOVING");
                    currentState = ElevatorState::MOVING;
                    stateStartTick = now;
                    lastBlinkTick = now;
                    movingLedState = true;
                    gpio_set_level(LED_MOVING, 1);
                }
                break;

            case ElevatorState::MOVING: {
                if ((now - lastBlinkTick) >= pdMS_TO_TICKS(MOVING_BLINK_MS)) {
                    movingLedState = !movingLedState;
                    gpio_set_level(LED_MOVING, movingLedState ? 1 : 0);
                    lastBlinkTick = now;
                }

                if ((now - stateStartTick) >= pdMS_TO_TICKS(FLOOR_TRAVEL_MS)) {
                    uint8_t target = getNextTargetFloor();
                    if (currentFloor < target) {
                        currentFloor++;
                    } else if (currentFloor > target) {
                        currentFloor--;
                    }

                    displayFloor(currentFloor);

                    if (currentFloor == target) {
                        movingLedState = false;
                        gpio_set_level(LED_MOVING, 0);
                        ESP_LOGI(TAG, "Arrived at Floor %d", currentFloor);
                        ESP_LOGI(TAG, "State: ARRIVING (DOORS_OPENING)");
                        
                        startBuzzerTone(1200, 200);
                        vTaskDelay(pdMS_TO_TICKS(220));
                        startBuzzerTone(1600, 250);

                        floorRequests[currentFloor] = false;
                        setFloorLed(currentFloor, 0);

                        currentState = ElevatorState::ARRIVING;
                        stateStartTick = now;
                    } else {
                        ESP_LOGI(TAG, "Passed/Reached intermediate Floor %d", currentFloor);
                        if (floorRequests[currentFloor]) {
                            ESP_LOGI(TAG, "Intermediate stop at Floor %d", currentFloor);
                            movingLedState = false;
                            gpio_set_level(LED_MOVING, 0);
                            startBuzzerTone(1200, 300);
                            floorRequests[currentFloor] = false;
                            setFloorLed(currentFloor, 0);
                            currentState = ElevatorState::ARRIVING;
                            stateStartTick = now;
                            break;
                        }
                        stateStartTick = now;
                    }
                }
                break;
            }

            case ElevatorState::ARRIVING:
                if ((now - stateStartTick) >= pdMS_TO_TICKS(ARRIVING_MS)) {
                    ESP_LOGI(TAG, "State: DOORS_OPEN");
                    currentState = ElevatorState::DOORS_OPEN;
                    stateStartTick = now;
                }
                break;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
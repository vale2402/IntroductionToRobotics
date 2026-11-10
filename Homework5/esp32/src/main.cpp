// TEMA - lab5

#include <Arduino.h>
// 74HC595 connections
const uint8_t dataPin = 23; // DS
const uint8_t clockPin = 18; // SHCP
const uint8_t latchPin = 22; // STCP

const uint8_t joystickXPin = 34;
const uint8_t joystickYPin = 35;
const uint8_t joystickSWPin = 32;

const uint32_t JOYSTICK_INTERVAL_MS = 150;
uint32_t lastJoystickReadMs = 0;

const uint8_t displayDigits[4] = {25, 26, 27, 33};
const uint8_t displayCount = 4;
const bool COMMON_ANODE = false;
const uint8_t DIGIT_ON = COMMON_ANODE ? HIGH : LOW;
const uint8_t DIGIT_OFF = COMMON_ANODE ? LOW : HIGH;
const uint8_t byteEncodings[16] = {
    0b11111100, // 0
    0b01100000, // 1
    0b11011010, // 2
    0b11110010, // 3
    0b01100110, // 4
    0b10110110, // 5
    0b10111110, // 6
    0b11100000, // 7
    0b11111110, // 8
    0b11110110, // 9
    0b11101110, // A
    0b00111110, // b
    0b10011100, // C
    0b01111010, // d
    0b10011110, // E
    0b10001110 // F
};

enum GameState {
    WAITING_TO_START,
    COUNTING_DOWN,
    STOPPED,
    HACKER_MODE
};

GameState currentState = WAITING_TO_START;

uint32_t lastChangeMs = 0;
bool showSecondNumber = false;


uint32_t lastCountdownTime;
const uint32_t INTERVAL_COUNTDOWN = 2;
uint16_t targetNumber;
uint16_t currentCountdown;

uint16_t bestScore = 9999;
int8_t hackerDigit = 0;


void deactivateAllDigits() {
    for (uint8_t i = 0; i < displayCount; i++) {
    digitalWrite(displayDigits[i], DIGIT_OFF);
    }
}

void activateDisplay(uint8_t displayNumber) {
    deactivateAllDigits();
    if (displayNumber < displayCount) {
        digitalWrite(
        displayDigits[displayNumber],
        DIGIT_ON
        );
    }
}

void writeReg(uint8_t logicalPattern) {
    uint8_t pattern = COMMON_ANODE
    ? static_cast<uint8_t>(~logicalPattern)
    : logicalPattern;
    digitalWrite(latchPin, LOW);
    for (int i = 7; i >= 0; i--) {
        uint8_t bit = (pattern >> i) & 0x01;
        digitalWrite(clockPin, LOW);
        digitalWrite(dataPin, bit);
        digitalWrite(clockPin, HIGH);
        digitalWrite(clockPin, LOW);
    }
    digitalWrite(latchPin, HIGH);
}


uint8_t displayBuffer[4] = {
    byteEncodings[1],
    byteEncodings[2],
    byteEncodings[3],
    byteEncodings[4]
};
const uint32_t REFRESH_INTERVAL_MS = 2;
uint32_t lastRefreshMs = 0;
uint8_t currentDigit = 0;


void refreshDisplay() {
    uint32_t now = millis();
    if (now - lastRefreshMs < REFRESH_INTERVAL_MS) {
        return;
    }
    lastRefreshMs = now;
    deactivateAllDigits();
    writeReg(displayBuffer[currentDigit]);
    activateDisplay(currentDigit);
    currentDigit = (currentDigit + 1) % displayCount;
}



void setDisplayNumber(uint16_t number) {
    number %= 10000;
    for (int i = displayCount - 1; i >= 0; i--) {
        if(number == 0 && i < displayCount - 1) {
            displayBuffer[i] = 0b00000000;
        } 
        else {
            uint8_t digit = number % 10;
            displayBuffer[i] = byteEncodings[digit];
            number /= 10;
        }
    }
}

void setup() {
    pinMode(dataPin, OUTPUT);
    pinMode(clockPin, OUTPUT);
    pinMode(latchPin, OUTPUT);
    digitalWrite(dataPin, LOW);
    digitalWrite(clockPin, LOW);
    digitalWrite(latchPin, LOW);

    for (uint8_t i = 0; i < displayCount; i++) {
    digitalWrite(displayDigits[i], DIGIT_OFF);
    pinMode(displayDigits[i], OUTPUT);
    }
    writeReg(0b00000000);

    currentCountdown=9999;
    targetNumber=5000;

    pinMode(joystickSWPin, INPUT_PULLUP);
    analogReadResolution(12);
    Serial.begin(115200);

    randomSeed(analogRead(39));
    targetNumber = random(1000, 9000);

}


void printScore() {
    Serial.print("\n");
    Serial.print("Current Countdown: ");
    Serial.println(currentCountdown);
    Serial.print("Target Number: ");
    Serial.println(targetNumber);
    uint16_t error = (currentCountdown >= targetNumber) ? (currentCountdown - targetNumber) : (targetNumber - currentCountdown);
    Serial.print("Error = ");
    Serial.println(error);
    

    if (error < bestScore) {
        bestScore = error;
        Serial.print("  NEW HIGH SCORE! ");
        Serial.println("\n");
    }
}


void loop() {

uint32_t now = millis();

if (now - lastJoystickReadMs >= JOYSTICK_INTERVAL_MS) {
    lastJoystickReadMs = now;
    
    const int yCenter = 2000;
    const int deadZone = 450;
    const int xCenter = 2000;
    int xValue = analogRead(joystickXPin);
    int yValue = analogRead(joystickYPin);
    bool buttonPressed = digitalRead(joystickSWPin) == LOW;

    if (currentState == HACKER_MODE) {
        if (xValue < xCenter - deadZone) hackerDigit = (hackerDigit + 1) % 4;
        else if (xValue > xCenter + deadZone) hackerDigit = (hackerDigit - 1 + 4) % 4;
        
        uint16_t pwr[] = {1000, 100, 10, 1};
        if (yValue < yCenter - deadZone && currentCountdown + pwr[hackerDigit] <= 9999) {
            currentCountdown += pwr[hackerDigit];
        }
        else if (yValue > yCenter + deadZone && currentCountdown >= pwr[hackerDigit]) {
            currentCountdown -= pwr[hackerDigit];
        }
        
        if (buttonPressed) {
            currentState = STOPPED;
            Serial.println("\nHACKED SCORE");
            printScore();
        }
    } 
    else {

        if (currentState == STOPPED && xValue > xCenter + deadZone) {
            currentState = HACKER_MODE;
            hackerDigit = 0;
        }
        else if (yValue < yCenter - deadZone && currentState == WAITING_TO_START) {
            currentState = COUNTING_DOWN;
        }
        else if (yValue > yCenter + deadZone && currentState != WAITING_TO_START) {
            currentState = WAITING_TO_START;
            targetNumber = random(1000, 9000);
        }
        else if (buttonPressed && currentState == COUNTING_DOWN) {
            currentState = STOPPED;
            printScore();
        }
    }
}

switch(currentState){
    case WAITING_TO_START:
        setDisplayNumber(targetNumber);
        currentCountdown=9999;
        break;
    case COUNTING_DOWN:
        setDisplayNumber(currentCountdown);
        if(now - lastCountdownTime >= INTERVAL_COUNTDOWN){
            lastCountdownTime = now;
            if(currentCountdown > 0)
            {
                currentCountdown--;
            }
            else
            {
                currentCountdown = 0;
                currentState = STOPPED;
                printScore();
            }
        }
        break;
    case STOPPED:
        setDisplayNumber(currentCountdown);
        break;
    case HACKER_MODE:
        setDisplayNumber(currentCountdown);
        displayBuffer[hackerDigit] |= 0b00000001; 
        break;
}

refreshDisplay();

}

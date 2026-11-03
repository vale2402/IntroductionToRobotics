// TEMA - lab4

#include <Arduino.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

const int buttonPin = 21;
const int ledPin = 18;
const unsigned long debounceDelay = 30;

enum LampMode {
MODE_OFF,
MODE_DIM,
MODE_MEDIUM,
MODE_FULL,
MODE_BLINK,
MODE_BREATHING
};

LampMode currentMode = MODE_OFF;

int lastReading = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned int buttonPushCounter = 0;
unsigned long pressStartTime = 0;
const unsigned long longButtonPressTime = 1000;
const unsigned long blinkIntervalExt = 500;
const unsigned long blinkIntervalInt = 500;
unsigned long previousMillisExt = 0;
unsigned long previousMillisInt = 0;
bool ledStateExt = LOW;
bool ledStateInt = LOW;
bool longPressHandled = false;
volatile bool buttonEvent = false;
bool isMonitoring = false;

const unsigned long doubleClickTimeout = 350;
unsigned long lastReleaseTime = 0;
byte clickCount = 0;

unsigned long previousMillisBreath = 0;
int breathValue = 0;
int breathFadeAmount = 5;

volatile unsigned int rawInterruptCount = 0;
unsigned int validPressCount = 0;

void IRAM_ATTR handleButtonInterrupt() {
  buttonEvent = true;
  rawInterruptCount++;
}

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);

  Serial.begin(115200);

  analogWrite(ledPin, 0);

  lastReading = digitalRead(buttonPin);
  buttonState = lastReading;
  lastDebounceTime = millis();

  attachInterrupt(
    digitalPinToInterrupt(buttonPin),
    handleButtonInterrupt,
    FALLING
  );
}


void loop() {
  
  unsigned long currentTime = millis();

  unsigned long currentMillisInt = millis();
    if (currentMillisInt - previousMillisInt >= blinkIntervalInt) {
      previousMillisInt = currentMillisInt;
      ledStateInt = !ledStateInt;
      digitalWrite(LED_BUILTIN, ledStateInt);
    }

  if (currentMode == MODE_BLINK) {
    if (currentTime - previousMillisExt >= blinkIntervalExt) {
      previousMillisExt = currentTime;
      ledStateExt = !ledStateExt;
      if (ledStateExt) {
        analogWrite(ledPin, 255);
      } else {
        analogWrite(ledPin, 0);
      }
    }
  }

  if (currentMode == MODE_BREATHING) {
    if (currentTime - previousMillisBreath >= 20) {
      previousMillisBreath = currentTime;
      
      breathValue = breathValue + breathFadeAmount;
      
      if (breathValue <= 0 || breathValue >= 255) {
        breathFadeAmount = -breathFadeAmount; 
      }
      analogWrite(ledPin, breathValue);
    }
  }
  
  if (buttonEvent== true) {
    buttonEvent=false;
    isMonitoring = true;
  }
  
  if (isMonitoring == true) {
    int reading = digitalRead(buttonPin);
    
    if (reading != lastReading) {
      lastDebounceTime = currentTime;
    }

    if (currentTime - lastDebounceTime >= debounceDelay) {
      if (reading != buttonState) {
        buttonState = reading;

        if (buttonState == LOW) {
          pressStartTime = currentTime;
          longPressHandled = false;

          validPressCount++;
          
          Serial.print("Raw Interrupts: ");
          Serial.print(rawInterruptCount);
          Serial.print(" | Valid Presses: ");
          Serial.println(validPressCount);
        }


        if (buttonState == HIGH) {
          if (!longPressHandled) {
            clickCount++;
            lastReleaseTime = currentTime;
          } else {
            isMonitoring = false;
            clickCount = 0;
          }
        }
      }


      if (buttonState == LOW && !longPressHandled) {
        if (currentTime - pressStartTime >= longButtonPressTime) {
          longPressHandled = true; 
          buttonPushCounter = 0; 
          clickCount = 0;
          currentMode = MODE_OFF;
          analogWrite(ledPin, 0);
          Serial.println("Long press detected. Mode: OFF");
        }
      }

      if (buttonState == HIGH && clickCount > 0) {
        
        if (clickCount == 1 && (currentTime - lastReleaseTime >= doubleClickTimeout)) {
          buttonPushCounter++;
          currentMode = (LampMode)(buttonPushCounter % 6);
          
          switch (currentMode) {
            case MODE_OFF: analogWrite(ledPin, 0); Serial.println("Mode: OFF"); break;
            case MODE_DIM: analogWrite(ledPin, 64); Serial.println("Mode: DIM"); break;
            case MODE_FULL: analogWrite(ledPin, 255); Serial.println("Mode: FULL"); break;
            case MODE_BLINK: 
              Serial.println("Mode: BLINK");
              previousMillisExt = millis(); 
              ledStateExt = HIGH;
              analogWrite(ledPin, 255); 
              break;
              case MODE_MEDIUM: 
                analogWrite(ledPin, 128); Serial.println("Mode: MEDIUM"); break;
              case MODE_BREATHING:
                Serial.println("Mode: BREATHING");
                previousMillisBreath = millis();
                breathValue = 0;
                break;  
          }
          isMonitoring = false;
          clickCount = 0;
        }
        
        else if (clickCount == 2) {
          currentMode = MODE_FULL;
          buttonPushCounter = 3;
          
          analogWrite(ledPin, 255);
          Serial.println("Double Click detected! Mode: FULL");
          
          isMonitoring = false;
          clickCount = 0;
        }
      }
    }
    lastReading = reading;
  }
}

// lab3

//#include <Arduino.h>
// #ifndef LED_BUILTIN
// #define LED_BUILTIN 2
// #endif
// const int ledPin = 18;
// const unsigned long blinkIntervalExt = 1000;
// const unsigned long blinkIntervalInt = 250;
// unsigned long previousMillis = 0;
// unsigned long previousMillis2 = 0;
// bool ledState = LOW;
// bool ledState1 = LOW;


// void setup() {
//     pinMode(ledPin, OUTPUT);
//     pinMode(LED_BUILTIN, OUTPUT);
// }

// void loop() {
//     unsigned long currentMillis = millis();
//     if (currentMillis - previousMillis >= blinkIntervalExt) {
//     previousMillis = currentMillis;
//     ledState = !ledState;
//     digitalWrite(ledPin, ledState);
//     }
//     unsigned long currentMillis2 = millis();
//     if (currentMillis2 - previousMillis2 >= blinkIntervalInt) {
//     previousMillis2 = currentMillis2;
//     ledState1 = !ledState1;
//     digitalWrite(LED_BUILTIN, ledState1);
//     }
// }


// #include <Arduino.h>
// #ifndef LED_BUILTIN
// #define LED_BUILTIN 2
// #endif
// const unsigned long blinkIntervalBreak = 1000;
// const unsigned long blinkIntervalInstant = 100;
// unsigned long previousMillis = 0;
// unsigned long previousMillisInstant = 0;

// bool ledState = LOW;

// void setup() {
//     pinMode(LED_BUILTIN, OUTPUT);
// }

// void loop() {
//     unsigned long currentMillis = millis();
//     if (currentMillis - previousMillis >= blinkIntervalBreak) {
//         previousMillis = currentMillis;
//         ledState = !ledState;
//         digitalWrite(LED_BUILTIN, ledState);
//     }

//     unsigned long currentMillisInstant = millis();
//     if (currentMillisInstant - previousMillisInstant >= blinkIntervalInstant) {
//         previousMillisInstant = currentMillisInstant;
//         ledState = !ledState;
//         digitalWrite(LED_BUILTIN, ledState);
//     }

// }


// #include <Arduino.h>
// const int potPin = 34;
// const int ledPin = 18;
// void setup() {
// pinMode(ledPin, OUTPUT);
// }
// void loop() {
// int potValue = analogRead(potPin);
// int brightness = map(potValue, 0, 4095, 0, 255);
// analogWrite(ledPin, brightness);
// }


//TEMA - lab3

#include <Arduino.h>
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
#define NOTE_C4  262
#define NOTE_DS4 311
#define NOTE_F4  349
#define NOTE_G4  392
#define REST     0

const int ExternalLedPin = 18;
const int PotentiometerPin = 34;
const int RedLedPin = 25;
const int GreenLedPin = 26;
const int BlueLedPin = 27;
const int PassiveBuzzerPin = 23;

bool commonAnode = false;
bool hasBeeped = false;
bool isPlaying = false;
bool ledStateInt = LOW;

int buzzerTone = 1000;
int currentNote = 0;
int rgbState = 0;
float smoothPot = 0;
const int totalNotes = 9;
String operatingLevel = "";


int melody[] = {
  NOTE_C4, NOTE_DS4, NOTE_F4, NOTE_G4, 
  NOTE_C4, NOTE_F4, NOTE_C4, NOTE_DS4, REST
};

int noteDurations[] = {
  167, 167, 167, 1000, 
  333, 167, 500, 500, 500
};

const unsigned long serialInterval = 500;
const unsigned long blinkIntervalInt = 250;
const unsigned long rgbInterval = 150;
unsigned long previousMillisMelody = 0;
unsigned long previousMillisSerial = 0;
unsigned long previousMillisInt = 0;
unsigned long previousMillisRGB = 0;


void setup() {
    pinMode(ExternalLedPin, OUTPUT);
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(RedLedPin, OUTPUT);
    pinMode(GreenLedPin, OUTPUT);
    pinMode(BlueLedPin, OUTPUT);
    pinMode(PassiveBuzzerPin, OUTPUT);
    Serial.begin(115200);
}



void setColor(int redValue, int greenValue, int blueValue) {
    
    analogWrite(RedLedPin, redValue);
    analogWrite(GreenLedPin, greenValue);
    analogWrite(BlueLedPin, blueValue);
}

void loop() {
    smoothPot = 0.1 * analogRead(PotentiometerPin) + 0.9 * smoothPot;
    int potValue = (int)smoothPot;
    int pwmValue = map(potValue, 0, 4095, 0, 255);
    analogWrite(ExternalLedPin, pwmValue);

    unsigned long currentMillisSerial = millis();
    if (currentMillisSerial - previousMillisSerial >= serialInterval) {
        previousMillisSerial = currentMillisSerial;
        Serial.print("Potentiometer Value: ");
        Serial.println(potValue);
        Serial.print("PWM Value: ");
        Serial.println(pwmValue);
        Serial.print("Operating Level: ");
        Serial.println(operatingLevel);
    }

    unsigned long currentMillisInt = millis();
        if (currentMillisInt - previousMillisInt >= blinkIntervalInt) {
        previousMillisInt = currentMillisInt;
        ledStateInt = !ledStateInt;
        digitalWrite(LED_BUILTIN, ledStateInt);
    }
    
    int margin = 50;

    if(potValue <=1365 - (operatingLevel == "Low" ? 0 : margin)) {
        setColor(0, 0, 255);
        hasBeeped = false;
        operatingLevel = "Low";
        noTone(PassiveBuzzerPin); 
        isPlaying = false;
    }
    else if (potValue<=2730 - (operatingLevel == "Medium" ? 0 : margin)) {
        setColor(255, 255, 0);
        hasBeeped = false;
        operatingLevel = "Medium";
        noTone(PassiveBuzzerPin);
        isPlaying = false;
    }
    else if (potValue<=4000 - (operatingLevel == "High" ? 0 : margin)) {
        setColor(255, 0, 0);
        operatingLevel = "High";
        if (hasBeeped == false) {
            isPlaying = true;
            currentNote = 0;
            previousMillisMelody = millis();
            tone(PassiveBuzzerPin, melody[currentNote]);
            
            hasBeeped = true;
        };
    }
    else {
        operatingLevel = "Max (Anim)";

        if (hasBeeped == false) {
            isPlaying = true;
            currentNote = 0;
            previousMillisMelody = millis();
            tone(PassiveBuzzerPin, melody[currentNote]);
            hasBeeped = true;
        }

        unsigned long currentMillisRGB = millis();
        if (currentMillisRGB - previousMillisRGB >= rgbInterval) {
            previousMillisRGB = currentMillisRGB;
            rgbState = (rgbState + 1) % 3;
            
            if (rgbState == 0) setColor(255, 0, 0);
            else if (rgbState == 1) setColor(0, 255, 0);
            else if (rgbState == 2) setColor(0, 0, 255);
        }
    };


    if (isPlaying == true) {
        unsigned long currentMillisMelody = millis();
        
        if (currentMillisMelody - previousMillisMelody >= noteDurations[currentNote]) {
            previousMillisMelody = currentMillisMelody;
            currentNote = currentNote + 1;
            
            if (currentNote >= totalNotes) {
                isPlaying = false;
                noTone(PassiveBuzzerPin);
            } else {
                if (melody[currentNote] == REST) {
                    noTone(PassiveBuzzerPin);
                } else {
                    tone(PassiveBuzzerPin, melody[currentNote]);
                }
            }
        }
    }
}


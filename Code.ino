// Pin definitions - CORRECTED
const int dotButton = 0;     // D0 - Dot button
const int dashButton = 1;    // D1 - Dash button
const int dataPin = 2;       // D2 - SER on first 74HC595
const int clockPin = 3;      // D3 - SRCLK on all registers
const int latchPin = 4;      // D4 - RCLK on all registers
const int spaceButton = 5;   // D5 - Submit/Decode button

// LED state array - each LED is a letter A-Z
byte ledStates[4] = {0, 0, 0, 0};

// Current Morse pattern being entered
String currentPattern = "";

// Debouncing
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 200;

// Morse code lookup table (A-Z)
const String morseCode[26] = {
  ".-",    // A
  "-...",  // B
  "-.-.",  // C
  "-..",   // D
  ".",     // E
  "..-.",  // F
  "--.",   // G
  "....",  // H
  "..",    // I
  ".---",  // J
  "-.-",   // K
  ".-..",  // L
  "--",    // M
  "-.",    // N
  "---",   // O
  ".--.",  // P
  "--.-",  // Q
  ".-.",   // R
  "...",   // S
  "-",     // T
  "..-",   // U
  "...-",  // V
  ".--",   // W
  "-..-",  // X
  "-.--",  // Y
  "--.."   // Z
};

void setup() {
  // Set shift register pins as outputs
  pinMode(dataPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  
  // Set button pins as inputs with pull-up resistors
  pinMode(dotButton, INPUT_PULLUP);
  pinMode(dashButton, INPUT_PULLUP);
  pinMode(spaceButton, INPUT_PULLUP);
  
  clearAllLEDs();
  updateShiftRegisters();
  
  Serial.begin(115200);
  Serial.println("Morse Code Decoder Ready!");
  Serial.println("D0 = Dot, D1 = Dash, D5 = Submit");
}

void loop() {
  bool dotPressed = (digitalRead(dotButton) == LOW);
  bool dashPressed = (digitalRead(dashButton) == LOW);
  bool spacePressed = (digitalRead(spaceButton) == LOW);
  
  if (millis() - lastDebounceTime > debounceDelay) {
    
    if (dotPressed) {
      currentPattern += ".";
      Serial.print(".");
      lastDebounceTime = millis();
    }
    else if (dashPressed) {
      currentPattern += "-";
      Serial.print("-");
      lastDebounceTime = millis();
    }
    else if (spacePressed) {
      decodeMorse();
      lastDebounceTime = millis();
    }
  }
  
  updateShiftRegisters();
}

// Decode the current pattern and light the corresponding LED
void decodeMorse() {
  if (currentPattern.length() == 0) {
    // Empty pattern - clear all LEDs
    clearAllLEDs();
    Serial.println("\nCleared all LEDs");
    return;
  }
  
  // Search for matching letter
  for (int i = 0; i < 26; i++) {
    if (currentPattern == morseCode[i]) {
      // Found a match! Light up LED i (letter A=0, B=1, ... Z=25)
      setLED(i, true);
      char letter = 'A' + i;
      Serial.print(" = ");
      Serial.println(letter);
      currentPattern = ""; // Reset for next letter
      return;
    }
  }
  
  // No match found - blink error
  Serial.println(" = INVALID!");
  for (int blink = 0; blink < 3; blink++) {
    allLEDsOn();
    updateShiftRegisters();
    delay(200);
    clearAllLEDs();
    updateShiftRegisters();
    delay(200);
  }
  currentPattern = "";
}

// Send data to shift registers
void updateShiftRegisters() {
  digitalWrite(latchPin, LOW);
  
  for (int i = 3; i >= 0; i--) {
    shiftOut(dataPin, clockPin, MSBFIRST, ledStates[i]);
  }
  
  digitalWrite(latchPin, HIGH);
}

// Turn all LEDs off
void clearAllLEDs() {
  for (int i = 0; i < 4; i++) {
    ledStates[i] = 0;
  }
}

// Turn all LEDs on (for error indication)
void allLEDsOn() {
  ledStates[0] = 0xFF;
  ledStates[1] = 0xFF;
  ledStates[2] = 0xFF;
  ledStates[3] = 0x03; // Only first 2 bits (LEDs 25-26)
}

// Set individual LED on/off
void setLED(int ledNumber, bool state) {
  if (ledNumber < 0 || ledNumber >= 26) return;
  
  int byteIndex = ledNumber / 8;
  int bitIndex = ledNumber % 8;
  
  if (state) {
    ledStates[byteIndex] |= (1 << bitIndex);
  } else {
    ledStates[byteIndex] &= ~(1 << bitIndex);
  }
}
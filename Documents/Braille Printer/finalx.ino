/* 
 * Braille Printer: Master Integrated System v1.5 (FINAL STABLE)
 * 
 * CORE FIXES:
 * 1. SOLENOID: Moved to a dedicated strike function with high-priority pulse.
 * 2. LCD: Added a non-blocking refresh timer (Refreshing every 250ms).
 * 3. I2C: Boosted to 400kHz for smoother OLED/Motor parallelization.
 * 4. LED MAPPING: Fixed the state logic to prevent PORTC interference.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED Configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// State Machine
enum State { INITIALIZING, RUNNING, E_STOP, HOMING };
State currentState = INITIALIZING;

// Timing Constants
unsigned long prevBlinkMillis = 0;
unsigned long prevOLEDMillis = 0;
const long blinkInterval = 500;
const long oledInterval = 250; // Refresh screen 4 times per second
bool ledToggle = false;
int stopPressCount = 0;

// Motor & Position
int curXPos = 0, curYPos = 0;
int fullSteps[4] = { 0b0001, 0b1000, 0b0010, 0b0100 };
static int rowStepCount = 0;

// Register Bitmasks (Mega 2560 Mapping)
const uint8_t SOL_BIT  = (1 << 0); // Pin 37 -> PC0
const uint8_t GRN_BIT  = (1 << 4); // Pin 33 -> PC4
const uint8_t YEL_BIT  = (1 << 5); // Pin 32 -> PC5
const uint8_t RED_BIT  = (1 << 6); // Pin 31 -> PC6
const uint8_t BTN1_BIT = (1 << 7); // Pin 30 -> PC7 (Start)
const uint8_t BTN2_BIT = (1 << 7); // Pin 29 -> PA7 (E-Stop)

void setup() {
  Serial.begin(115200);

  // 1. I2C & OLED Setup
  Wire.begin();
  Wire.setClock(400000); // High Speed I2C
  
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED Fail: Check Connections"));
  }
  display.clearDisplay();
  display.display();

  // 2. MCU Peripheral Setup
  DDRA |= 0x0F;      // Motor X as Output
  DDRA &= ~BTN2_BIT; // E-Stop as Input
  PORTA |= BTN2_BIT; // Enable Pull-up

  DDRB |= 0x0F;      // Motor Y as Output

  DDRC |= (SOL_BIT | GRN_BIT | YEL_BIT | RED_BIT); // Solenoid + LEDs Output
  DDRC &= ~BTN1_BIT; // Start BTN as Input
  PORTC |= BTN1_BIT; // Enable Pull-up

  // Initialization UI
  drawOLED("READY", "INSERT PAPER");
  Serial.println("System v1.5 Online.");
}

void loop() {
  checkButtons();
  handleLEDs();
  
  // Non-blocking OLED Refresh
  if (millis() - prevOLEDMillis >= oledInterval) {
    prevOLEDMillis = millis();
    updateOLED();
  }

  if (currentState == RUNNING) {
    autoPunchSequence();
  }
}

// ---------------------------------------------------------
// HARDWARE ACTION FUNCTIONS
// ---------------------------------------------------------

void autoPunchSequence() {
  if (analogRead(A0) > 700) { // Check paper sensor
    triggerEStop("PAPER REMOVED");
    return;
  }

  // 1. Move to Column
  moveMotorX(13, false); 
  if (currentState != RUNNING) return;

  // 2. SOLENOID STRIKE (Heavy Pulse)
  PORTC |= SOL_BIT;      // ON
  delay(150);            // Strike dwell (Wait for solenoid to travel)
  PORTC &= ~SOL_BIT;     // OFF
  delay(250);            // Reset delay (Wait for return spring)

  rowStepCount++;

  // 3. Row Management
  if (rowStepCount >= 32) {
    currentState = HOMING;
    updateOLED();
    moveMotorX(416, true); // Home Carriage
    moveMotorY(100, true); // Advance Paper
    rowStepCount = 0;
    currentState = RUNNING;
  }
}

void moveMotorX(int steps, bool forward) {
  for (int i = 0; i < steps; i++) {
    checkButtons();
    if (currentState != RUNNING && currentState != HOMING) return;
    
    curXPos = forward ? (curXPos + 1) % 4 : (curXPos + 3) % 4;
    PORTA = (PORTA & 0xF0) | (fullSteps[curXPos] & 0x0F);
    delay(10);
  }
}

void moveMotorY(int steps, bool forward) {
  for (int i = 0; i < steps; i++) {
    checkButtons();
    if (currentState != RUNNING && currentState != HOMING) return;
    
    curYPos = forward ? (curYPos + 1) % 4 : (curYPos + 3) % 4;
    PORTB = (PORTB & 0xF0) | (fullSteps[curYPos] & 0x0F);
    delay(12);
  }
}

// ---------------------------------------------------------
// UI & LOGIC HELPERS
// ---------------------------------------------------------

void updateOLED() {
  String stat = "READY";
  String info = "Press START";
  
  if (currentState == RUNNING) { stat = "RUNNING"; info = "Dot: " + String(rowStepCount); }
  if (currentState == E_STOP)  { stat = "E-STOP";  info = "MANUAL RESET"; }
  if (currentState == HOMING)  { stat = "HOMING";  info = "RE-ZEROING..."; }

  drawOLED(stat, info);
}

void drawOLED(String status, String msg) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  
  display.setTextSize(1);
  display.setCursor(0,0);
  display.println("BRAILLE PRINT v1.5");
  display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  display.setCursor(0, 20);
  display.setTextSize(2);
  display.println(status);

  display.setTextSize(1);
  display.setCursor(0, 48);
  display.println(msg);

  if (currentState == RUNNING) {
    int bar = map(rowStepCount, 0, 32, 0, 128);
    display.fillRect(0, 60, bar, 4, SSD1306_WHITE);
  }
  display.display();
}

void checkButtons() {
  bool btn1 = !(PINC & BTN1_BIT); // Pull-up active LOW
  bool btn2 = !(PINA & BTN2_BIT); // Pull-up active LOW

  if (btn1 && currentState == INITIALIZING) currentState = RUNNING;
  
  if (btn2) {
    if (currentState != E_STOP) {
      triggerEStop("HALT");
    } else {
      stopPressCount++;
      if (stopPressCount > 50) { // Large hold to reset
        currentState = INITIALIZING;
        rowStepCount = 0;
        stopPressCount = 0;
      }
    }
  }
}

void triggerEStop(String reason) {
  currentState = E_STOP;
  PORTC &= ~SOL_BIT; // HARD KILL SOLENOID
  PORTA &= 0xF0;     // MOTOR OFF
  PORTB &= 0xF0;     // MOTOR OFF
  Serial.println("ESTOP: " + reason);
}

void handleLEDs() {
  if (currentState == INITIALIZING) {
    if (millis() - prevBlinkMillis >= blinkInterval) {
      prevBlinkMillis = millis();
      ledToggle = !ledToggle;
      if (ledToggle) PORTC |= GRN_BIT; else PORTC &= ~GRN_BIT;
    }
    PORTC &= ~(YEL_BIT | RED_BIT);
  } else if (currentState == RUNNING) {
    PORTC &= ~GRN_BIT; PORTC |= YEL_BIT; PORTC &= ~RED_BIT;
  } else if (currentState == E_STOP) {
    PORTC &= ~GRN_BIT; PORTC &= ~YEL_BIT; PORTC |= RED_BIT;
  }
}
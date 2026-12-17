/* 
 * Braille Printer: Master Integrated System v2.4 (FINAL)
 * 
 * HARDWARE MAPPING:
 * - OLED: I2C (Pins 20 SDA, 21 SCL)
 * - Motor X (Axis): PORTA Bits 0-3 (Pins 22-25)
 * - Motor Y (Paper): PORTB Bits 0-3 (Pins 50-53)
 * - Solenoid (Punch): PORTC Bit 0 (Pin 37)
 * - Paper Sensor A: Pin A0 (Reflective)
 * - Paper Sensor B: Pin 36 (PC1 - Break Beam)
 * - Homing IR (X): Pin A1 (End stop)
 * - Homing Hall (Y): Pin 3 (PD3 - Mega)
 * - Start Button: Pin 30 (PC7)
 * - Stop Button: Pin 29 (PA7)
 * - Green LED: Pin 33 (PC4) - READY / BLINK
 * - Yellow LED: Pin 32 (PC5) - PRINTING / SOLID
 * - Red LED: Pin 31 (PC6)   - PAUSED / RED
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// State Machine
enum State { INITIALIZING,
             FEEDING,
             RUNNING,
             PAUSED,
             E_STOP };
State currentState = INITIALIZING;

// --- CALIBRATION ---
#define INVERT_SOLENOID false
const int ADC_THRESHOLD = 600;
const int row_limit = 9;
const int col_limit = 12;

// Motor Steps
const int steps_dot = 13;
const int steps_cell_x = 31;
const int steps_cell_y = 52;

// Timing
unsigned long prevBlinkMillis = 0;
const long blinkInterval = 500;
bool ledToggle = false;

// Buffers
int curXPos = 0, curYPos = 0;
int fullSteps[4] = { 0b0001, 0b1000, 0b0010, 0b0100 };
int rowProgress = 0;
char printBuffer[110];

// Bit Masks (ATmega2560)
const uint8_t SOL_BIT = (1 << 0);   // Pin 37 (PC0)
const uint8_t GRN_BIT = (1 << 4);   // Pin 33 (PC4)
const uint8_t YEL_BIT = (1 << 5);   // Pin 32 (PC5)
const uint8_t RED_BIT = (1 << 6);   // Pin 31 (PC6)
const uint8_t BTN1_BIT = (1 << 7);  // Pin 30 (PC7) - Start
const uint8_t BTN2_BIT = (1 << 7);  // Pin 29 (PA7) - Stop

#define SOL_ON() (INVERT_SOLENOID ? (PORTC &= ~SOL_BIT) : (PORTC |= SOL_BIT))
#define SOL_OFF() (INVERT_SOLENOID ? (PORTC |= SOL_BIT) : (PORTC &= ~SOL_BIT))

bool lastBtn1 = true;
bool lastBtn2 = true;

unsigned char brailleAlpha[26] = {
  0b000001, 0b000011, 0b001001, 0b011001, 0b010001,
  0b001011, 0b011011, 0b010011, 0b001010, 0b011010,
  0b000101, 0b000111, 0b001101, 0b011101, 0b010101,
  0b001111, 0b011111, 0b010111, 0b001110, 0b011110,
  0b100101, 0b100111, 0b111010, 0b101101, 0b111101,
  0b110101
};

// ================= SETUP =================

void setup() {
  Serial.begin(9600);

  // I2C / OLED
  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("Display Error");
  display.clearDisplay();
  display.display();

  // Registers
  DDRA |= 0x0F;
  DDRA &= ~BTN2_BIT;
  PORTA |= BTN2_BIT;                                // X-Motors + Stop Pin
  DDRB |= 0x0F;                                     // Y-Motors
  DDRC |= (SOL_BIT | GRN_BIT | YEL_BIT | RED_BIT);  // Solenoid + LEDs
  DDRC &= ~(BTN1_BIT | (1 << 1));                   // Start Pin + Paper Sensor Pin 36
  PORTC |= (BTN1_BIT | (1 << 1));                   // Enable Pull-ups

  DDRD &= ~(1 << 3);
  PORTD |= (1 << 3);  // Hall Sensor PD3 (Input Pullup)

  SOL_OFF();
  pinMode(A0, INPUT);  // IR Paper A
  pinMode(A1, INPUT);  // IR Home X

  updateOLED("v2.4 READY", "Wait for Input...");
  Serial.println("System v2.4 Online.");
}

void loop() {
  checkButtons();
  runStateLogic();

  if (currentState == FEEDING) {
    moveMotorY(1, true);
    delay(2);
  }

  if (currentState == RUNNING && Serial.available()) {
    int len = Serial.readBytesUntil('\n', printBuffer, 109);
    printBuffer[len] = '\0';
    if (len > 0) processPrintJob(printBuffer, len);
  }
}

// ================= PRINT ENGINE =================

void processPrintJob(char* str, int len) {
  updateOLED("HOMING", "Homing X and Y...");
  returnHomeX();
  returnHomeY();

  int charIdx = 0;
  for (int row = 0; row < row_limit && charIdx < len; row++) {
    if (currentState == E_STOP) return;
    returnHomeX();

    for (int col = 0; col < col_limit && charIdx < len; col++) {
      rowProgress = charIdx;

      // PAUSE LOOP
      while (currentState == PAUSED) {
        updateOLED("PAUSED", "Press Start to Resume");
        checkButtons();
        runStateLogic();
        delay(30);
      }

      if (currentState == E_STOP) return;

      updateOLED("RUNNING", "Char: " + String(charIdx + 1) + "/" + String(len));
      printCell(translateChar(str[charIdx]));
      charIdx++;
    }
    moveMotorY(steps_cell_y, true);
  }

  updateOLED("FINISHED", "All dots complete.");
  returnHomeX();
  returnHomeY();
  currentState = INITIALIZING;
}

void printCell(unsigned char pattern) {
  // Left Dots (1-2-3)
  if (pattern & (1 << 0)) strike();
  moveMotorY(steps_dot, true);
  if (pattern & (1 << 1)) strike();
  moveMotorY(steps_dot, true);
  if (pattern & (1 << 2)) strike();

  // Shift to Right Column (4-5-6)
  moveMotorX(steps_dot, true);
  moveMotorY(steps_dot * 2, false);

  if (pattern & (1 << 3)) strike();
  moveMotorY(steps_dot, true);
  if (pattern & (1 << 4)) strike();
  moveMotorY(steps_dot, true);
  if (pattern & (1 << 5)) strike();

  // Reset head for next cell
  moveMotorY(steps_dot * 2, false);
  moveMotorX(steps_cell_x - steps_dot, true);
}

void strike() {
  SOL_ON();
  responsiveDelay(95);
  SOL_OFF();
  responsiveDelay(350);
}

// ================= SENSORS =================

bool isPaperPresent() {
  int valReflective = analogRead(A0);
  bool paperA = (valReflective < 700 && valReflective > 20);
  bool paperB = (PINC & (1 << 1));  // Pin 36 (PC1)
  return (paperA || paperB);
}

bool isHomeX() {
  return (analogRead(A1) < ADC_THRESHOLD);
}
bool isHomeY() {
  return ((PIND & (1 << 3)) == 0);
}

void returnHomeX() {
  while (!isHomeX() && currentState != E_STOP) {
    moveMotorX(1, false);
  }
}

void returnHomeY() {
  while (!isHomeY() && currentState != E_STOP) {
    moveMotorY(1, false);
  }
}

// ================= HELPERS / MOTORS =================

unsigned char translateChar(char c) {
  if (c >= 'a' && c <= 'z') return brailleAlpha[c - 'a'];
  if (c >= 'A' && c <= 'Z') return brailleAlpha[c - 'A'];
  return 0x00;
}

void moveMotorX(int steps, bool forward) {
  for (int i = 0; i < steps; i++) {
    checkButtons();
    if (currentState == E_STOP) return;

    while (currentState == PAUSED) {
      updateOLED("PAUSED", "Press Start to Resume");
      checkButtons();
      runStateLogic();
      delay(20);
    }

    curXPos = (forward) ? (curXPos + 1) % 4 : (curXPos + 3) % 4;
    PORTA = (PORTA & 0xF0) | (fullSteps[curXPos] & 0x0F);
    delay(9);
  }
}

void moveMotorY(int steps, bool forward) {
  for (int i = 0; i < steps; i++) {
    checkButtons();
    if (currentState == E_STOP) return;

    while (currentState == PAUSED) {
      updateOLED("PAUSED", "Press Start to Resume");
      checkButtons();
      runStateLogic();
      delay(20);
    }

    curYPos = (forward) ? (curYPos + 1) % 4 : (curYPos + 3) % 4;
    PORTB = (PORTB & 0xF0) | (fullSteps[curYPos] & 0x0F);
    delay(10);
  }
}

void responsiveDelay(long duration) {
  unsigned long start = millis();
  while (millis() - start < duration) {
    checkButtons();
    if (currentState == E_STOP) break;
    if (currentState == PAUSED) {
      while (currentState == PAUSED) {
        updateOLED("PAUSED", "Resuming soon...");
        checkButtons();
        runStateLogic();
        delay(20);
      }
    }
    delay(5);
  }
}

// ================= BUTTONS =================

void checkButtons() {
  // Reading directly from PIN registers for speed
  bool btn1 = (PINC & BTN1_BIT);  // PC7
  bool btn2 = (PINA & BTN2_BIT);  // PA7

  // START / PAUSE / FEED (Button 1)
  if (lastBtn1 == true && btn1 == false) {
    delay(50);  // Debounce
    switch (currentState) {
      case INITIALIZING:
        if (isPaperPresent()) {
          currentState = FEEDING;
          Serial.println("Action: Feed");
        } else {
          updateOLED("ERROR", "NO PAPER!");
        }
        break;
      case FEEDING: currentState = RUNNING; break;
      case RUNNING: currentState = PAUSED; break;
      case PAUSED: currentState = RUNNING; break;
    }
  }
  lastBtn1 = btn1;

  // STOP / RESET (Button 2)
  if (lastBtn2 == true && btn2 == false) {
    delay(50);
    if (currentState != E_STOP) {
      currentState = E_STOP;
      SOL_OFF();
      updateOLED("STOPPED", "Stop Again to Reset");
      Serial.println("Action: Emergency Stop");
    } else {
      currentState = INITIALIZING;
      rowProgress = 0;
      updateOLED("READY", "Insert Paper");
      Serial.println("Action: System Reset");
    }
  }
  lastBtn2 = btn2;
}

void updateOLED(String status, String info) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("BRAILLE PRINTER v2.4");
  display.drawFastHLine(0, 14, 128, SSD1306_WHITE);

  display.setCursor(0, 20);
  display.setTextSize(2);
  display.println(status);

  display.setTextSize(1);
  display.setCursor(0, 46);
  display.println(info);

  if (status == "RUNNING" || status == "PAUSED") {
    int bar = map(rowProgress, 0, 108, 0, 128);
    display.fillRect(0, 58, (bar > 128 ? 128 : bar), 6, SSD1306_WHITE);
  }
  display.display();
}

void runStateLogic() {
  switch (currentState) {
    case INITIALIZING:
      PORTC &= ~(YEL_BIT | RED_BIT);
      if (millis() - prevBlinkMillis >= blinkInterval) {
        prevBlinkMillis = millis();
        ledToggle = !ledToggle;
        if (ledToggle) PORTC |= GRN_BIT;
        else PORTC &= ~GRN_BIT;
      }
      break;
    case FEEDING:
    case RUNNING:
      PORTC &= ~GRN_BIT;
      PORTC |= YEL_BIT;
      PORTC &= ~RED_BIT;
      break;
    case PAUSED:
    case E_STOP:
      PORTC &= ~(GRN_BIT | YEL_BIT);
      if (millis() - prevBlinkMillis >= 250) {
        prevBlinkMillis = millis();
        ledToggle = !ledToggle;
        if (ledToggle) PORTC |= RED_BIT;
        else PORTC &= ~RED_BIT;
      }
      break;
  }
}
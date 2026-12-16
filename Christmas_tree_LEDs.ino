// Arduino Nano/Pro Mini 2-String Christmas Tree Lighting Controller
// Slider2732_ December 2026
//
// Wiring: Pin D3 -> 150 ohm resistor -> String 1 (+) -> String 1 (-) to GND
//         Pin D11 -> 150 ohm resistor -> String 2 (+) -> String 2 (-) to GND
//         Pin D10 -> 150 ohm resistor -> Extra lights instead of 'keep alive' circuit
//         Pin 4   -> To the Base of the 'keep alive' transistor
// Note - some powerbanks may still switch off with an extra string, so you can keep the 
//        'keep alive' circuit, or, you could add another string.  


const int PIN_STRING_1 = 3;  // PWM Pin D3
const int PIN_STRING_2 = 11; // PWM Pin D11
const int PIN_STRING_3 = 10; // Extra static lights on Pin D10
const int PIN_KEEPALIVE = 4;  // Connects to 1k resistor -> 2N2222 Base (nearly any NPN)
const int PIN_LDR       = A0; // 10K resistor from A0 to GND

// --- DUSK / DAWN SETTINGS --- (set to no LDR !!! Change if LDR required))
const int DUSK_THRESHOLD = 1023; // Change to 300; // Lights turn ON below this reading
const int DAWN_THRESHOLD = 1500; // Change to 450; // Lights turn OFF above this reading

// --- POWERBANK KEEP-ALIVE SETTINGS ---
const unsigned long KEEPALIVE_INTERVAL = 10000; // Pulse every 10 seconds (well under 30s timeout)
const unsigned long KEEPALIVE_DURATION = 60;    // Pulse length in ms (60ms @ ~100mA)

const unsigned long EFFECT_DURATION = 6000; // 6 seconds per effect

const uint8_t gammaTable[256] = {
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,
    1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,
    2,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  5,  5,  5,
    5,  6,  6,  6,  6,  7,  7,  7,  7,  8,  8,  8,  9,  9,  9, 10,
   10, 10, 11, 11, 11, 12, 12, 13, 13, 13, 14, 14, 15, 15, 16, 16,
   17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 24, 24, 25,
   25, 26, 27, 27, 28, 29, 29, 30, 31, 32, 32, 33, 34, 35, 35, 36,
   37, 38, 39, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 50,
   51, 52, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 66, 67, 68,
   69, 70, 72, 73, 74, 75, 77, 78, 79, 81, 82, 83, 85, 86, 87, 89,
   90, 92, 93, 95, 96, 98, 99,101,102,104,105,107,109,110,112,114,
  115,117,119,120,122,124,126,127,129,131,133,135,137,138,140,142,
  144,146,148,150,152,154,156,158,160,162,164,167,169,171,173,175,
  177,180,182,184,186,189,191,193,196,198,200,203,205,208,210,213,
  215,218,220,223,225,228,231,233,236,239,241,244,247,249,252,255
};

const int playlist[] = { 0, 3, 2, 5, 1, 4, 7, 6, 0, 8 };
const int TOTAL_EFFECTS = sizeof(playlist) / sizeof(playlist[0]);

int currentStep = 0;
unsigned long effectStartTime = 0;
unsigned long lastLightCheck = 0;
unsigned long lastKeepAlive = 0;
bool isDark = false;

void setup() {
  pinMode(PIN_STRING_1, OUTPUT);
  pinMode(PIN_STRING_2, OUTPUT);
  pinMode(PIN_STRING_3, OUTPUT);
  pinMode(PIN_KEEPALIVE, OUTPUT);
  digitalWrite(PIN_KEEPALIVE, LOW);
  pinMode(PIN_LDR, INPUT);
  
  digitalWrite(PIN_STRING_3, HIGH); // Enable lights string number 3

  randomSeed(analogRead(A1));
  
  isDark = (analogRead(PIN_LDR) < DUSK_THRESHOLD);
  effectStartTime = millis();
}

void loop() {
  unsigned long now = millis();

  // 1. Non-blocking Keep-Alive Pulse for USB Powerbank
  if (now - lastKeepAlive >= KEEPALIVE_INTERVAL) {
    lastKeepAlive = now;
  }
  if (now - lastKeepAlive < KEEPALIVE_DURATION) {
    digitalWrite(PIN_KEEPALIVE, HIGH);
  } else {
    digitalWrite(PIN_KEEPALIVE, LOW);
  }

  // 2. Check LDR every 2 seconds
  if (now - lastLightCheck >= 2000) {
    lastLightCheck = now;
    int lightLevel = analogRead(PIN_LDR);

    if (!isDark && lightLevel < DUSK_THRESHOLD) {
      isDark = true;
      effectStartTime = now;
      currentStep = 0;
    } else if (isDark && lightLevel > DAWN_THRESHOLD) {
      isDark = false;
      setStrings(0, 0);
    }
  }

  // 3. Daytime idle (keep-alive continues running above)
  if (!isDark) {
    setStrings(0, 0);
    return;
  }

  // 4. Nighttime light show
  unsigned long elapsed = now - effectStartTime;
  if (elapsed >= EFFECT_DURATION) {
    currentStep = (currentStep + 1) % TOTAL_EFFECTS;
    effectStartTime = now;
    elapsed = 0;
  }

  runEffect(playlist[currentStep], elapsed);
}

void setStrings(uint8_t val1, uint8_t val2) {
  analogWrite(PIN_STRING_1, gammaTable[val1]);
  analogWrite(PIN_STRING_2, gammaTable[val2]);
}

uint8_t triangleWave(unsigned long elapsed, unsigned long period) {
  unsigned long phase = elapsed % period;
  unsigned long half = period / 2;
  if (phase < half) {
    return map(phase, 0, half, 0, 255);
  } else {
    return map(phase, half, period, 255, 0);
  }
}

void runEffect(int effectID, unsigned long elapsed) {
  switch (effectID) {
    case 0: { // 2Hz Solar Light Twinkle
      bool state = ((elapsed / 250) % 2) == 0;
      setStrings(state ? 255 : 0, state ? 0 : 255);
      break;
    }
    case 1: { // Slower Alternating Flash
      bool state = ((elapsed / 500) % 2) == 0;
      setStrings(state ? 255 : 0, state ? 0 : 255);
      break;
    }
    case 2: { // Fast Alternating Flash
      bool state = ((elapsed / 100) % 2) == 0;
      setStrings(state ? 255 : 0, state ? 0 : 255);
      break;
    }
    case 3: { // Slow Smooth Fade
      uint8_t b = triangleWave(elapsed, 3000);
      setStrings(b, b);
      break;
    }
    case 4: { // Fast Smooth Fade
      uint8_t b = triangleWave(elapsed, 1200);
      setStrings(b, b);
      break;
    }
    case 5: { // Even Faster Alternating Cross-Fade
      uint8_t b1 = triangleWave(elapsed, 600);
      uint8_t b2 = triangleWave(elapsed + 300, 600);
      setStrings(b1, b2);
      break;
    }
    case 6: { // Steady Full Glow
      setStrings(255, 255);
      break;
    }
    case 7: { // Gentle Sparkle / Shimmer
      static unsigned long lastSparkle = 0;
      static uint8_t s1 = 200, s2 = 200;
      if (elapsed - lastSparkle >= 80 || elapsed < 80) {
        lastSparkle = elapsed;
        s1 = random(90, 256);
        s2 = random(90, 256);
      }
      setStrings(s1, s2);
      break;
    }
    case 8: { // Double-Pulse / Heartbeat Fade
      unsigned long phase = elapsed % 1500;
      uint8_t b = 0;
      if (phase < 250) b = triangleWave(phase, 250);
      else if (phase >= 300 && phase < 550) b = triangleWave(phase - 300, 250);
      setStrings(b, b);
      break;
    }
  }
}

// Arduino Nano 2-String Christmas Tree Lighting Controller
// Wiring: Pin D3 -> 150 ohm resistor -> String 1 (+) -> String 1 (-) to GND
//         Pin D11 -> 150 ohm resistor -> String 2 (+) -> String 2 (-) to GND

const int PIN_STRING_1 = 3;  // PWM Pin D3
const int PIN_STRING_2 = 11; // PWM Pin D11

const unsigned long EFFECT_DURATION = 6000; // 6 seconds per effect (in ms)

// Gamma correction lookup table so LED fades look smooth to the eye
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

// Playlist order: Jumbled so fades, flashes, and alternations mix naturally
const int playlist[] = {
  0, // 2Hz Solar Light Alternating Twinkle
  3, // Slow Smooth Fade (Together)
  2, // Fast Alternating Flash
  5, // Even Faster Alternating Fade (Cross-fade)
  1, // Slower Alternating Flash
  4, // Fast Smooth Fade (Together)
  7, // Sparkle / Candle Flicker (Bonus effect)
  6, // Steady Warm Glow
  0, // Back to 2Hz Solar Light Twinkle
  8  // Heartbeat Double-Pulse (Bonus effect)
};

const int TOTAL_EFFECTS = sizeof(playlist) / sizeof(playlist[0]);
int currentStep = 0;
unsigned long effectStartTime = 0;

void setup() {
  pinMode(PIN_STRING_1, OUTPUT);
  pinMode(PIN_STRING_2, OUTPUT);
  randomSeed(analogRead(A0)); // Seed randomness from floating analog pin
  effectStartTime = millis();
}

void loop() {
  unsigned long now = millis();
  unsigned long elapsed = now - effectStartTime;

  // Move to the next effect every 6 seconds
  if (elapsed >= EFFECT_DURATION) {
    currentStep = (currentStep + 1) % TOTAL_EFFECTS;
    effectStartTime = now;
    elapsed = 0;
  }

  runEffect(playlist[currentStep], elapsed);
}

// Helper to apply gamma correction before writing PWM
void setStrings(uint8_t val1, uint8_t val2) {
  analogWrite(PIN_STRING_1, gammaTable[val1]);
  analogWrite(PIN_STRING_2, gammaTable[val2]);
}

// Helper to generate a smooth triangle wave (0 -> 255 -> 0) over a given period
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
    
    case 0: { // 2Hz Solar Light Twinkle (alternates every 250ms = 2 full cycles/sec)
      bool state = ((elapsed / 250) % 2) == 0;
      setStrings(state ? 255 : 0, state ? 0 : 255);
      break;
    }

    case 1: { // Slower Alternating Flash (1Hz, switches every 500ms)
      bool state = ((elapsed / 500) % 2) == 0;
      setStrings(state ? 255 : 0, state ? 0 : 255);
      break;
    }

    case 2: { // Fast Alternating Flash (5Hz, switches every 100ms)
      bool state = ((elapsed / 100) % 2) == 0;
      setStrings(state ? 255 : 0, state ? 0 : 255);
      break;
    }

    case 3: { // Slow Smooth Fade (3-second cycle, both strings together)
      uint8_t b = triangleWave(elapsed, 3000);
      setStrings(b, b);
      break;
    }

    case 4: { // Fast Smooth Fade (1.2-second cycle, both strings together)
      uint8_t b = triangleWave(elapsed, 1200);
      setStrings(b, b);
      break;
    }

    case 5: { // Even Faster Alternating Cross-Fade (600ms cycle, out of phase)
      uint8_t b1 = triangleWave(elapsed, 600);
      uint8_t b2 = triangleWave(elapsed + 300, 600); // Shifted by half a cycle
      setStrings(b1, b2);
      break;
    }

    case 6: { // Steady Full Glow (classic static tree light break)
      setStrings(255, 255);
      break;
    }

    case 7: { // Gentle Sparkle / Shimmer (random brightness dips every 80ms)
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

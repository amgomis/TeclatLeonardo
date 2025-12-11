
#include <HID-Project.h>
#include <HID-Settings.h>

// 18 entrades: D2..D13 + A0..A5 (sense A6/A7 per prova estable)
const uint8_t btnPins[18] = {
  2,3,4,5,6,7,8,9,10,11,12,13,
  A0,A1,A2,A3,A4,A5
};

// Assigna LLETRES només (per descartar layouts i símbols)
const KeyboardKeycode keyCodes[18] = {
  KEY_A,KEY_W,KEY_D, 
  KEY_J,KEY_I,KEY_L, 
  KEY_LEFT_ARROW,KEY_UP_ARROW,KEY_RIGHT_ARROW,
  KEY_F,KEY_T,KEY_H,

  KEY_M,KEY_N,KEY_O,
  KEY_P,KEY_Q,KEY_R
};

// --- Comportament per tecla ---
// TIPUS: 
//   TAP    -> un sol toc (press+release immediat)
//   HOLD   -> manté la tecla premuda fins que el botó s'allibera (ideal jocs: WASD, fletxes…)
//   REPEAT -> auto-repeat: envia tocs a interval mentre es manté premuda

enum Behavior : uint8_t { TAP=0, HOLD=1, REPEAT=2 };

// Configura aquí quines tecles són HOLD/REPEAT/TAP en el mateix ordre que keyCodes[]
// EXEMPLE: WASD i fletxes en HOLD; la resta TAP (ajusta-ho al teu gust)
const Behavior keyBehavior[18] = {
  HOLD, HOLD, HOLD,      // per KEY_A, KEY_W, KEY_D
  HOLD, HOLD, HOLD,       // per J, I, L (exemple)
  HOLD, HOLD, HOLD,      // fletxes ← ↑ →
  HOLD, HOLD, HOLD,       // F, T, H (exemple)
  TAP,  TAP,  TAP,       // completa segons el teu mapping
  TAP,  TAP,  TAP
};


//bool lastState[18];
unsigned long lastChange[18];

const unsigned long debounceMs = 8;
const unsigned long scanMs = 10;
unsigned long lastScan = 0;
// Paràmetres rebot i auto-repeat
const unsigned long DEBOUNCE_MS      = 12;
const unsigned long REPEAT_DELAY_MS  = 300;  // temps abans de començar a repetir
const unsigned long REPEAT_RATE_MS   = 60;   // interval entre tocs repetits

// Estat
bool lastState[18] = {0};
unsigned long lastDebounceMs[18] = {0};
unsigned long nextRepeatAtMs[18] = {0};


void setup() {
  for (uint8_t i=0; i<18; i++) {
    pinMode(btnPins[i], INPUT_PULLUP);        // HIGH repòs, LOW premut
    lastState[i]  = digitalRead(btnPins[i]);
    lastChange[i] = 0;
  }
  NKROKeyboard.begin();
  // Per seguretat, arrenca sense res premut
  NKROKeyboard.removeAll();
  NKROKeyboard.send();
}

void loop() {
  const unsigned long now = millis();

  for (int i = 0; i < 18; ++i) {
    // Lectura amb pull-up: LOW = premut, HIGH = alliberat
    bool raw = (digitalRead(btnPins[i]) == LOW);

    // Debounce bàsic per flanc
    if (raw != lastState[i] && (now - lastDebounceMs[i]) >= DEBOUNCE_MS) {
      lastDebounceMs[i] = now;

      if (raw) {
        // --- TRANSICIÓ: NO premut -> PREMUT ---
        switch (keyBehavior[i]) {
          case TAP:
            // Toc únic
            NKROKeyboard.add(keyCodes[i]); NKROKeyboard.send();
            NKROKeyboard.remove(keyCodes[i]); NKROKeyboard.send();
            break;

          case HOLD:
            // Mantén premuda
            NKROKeyboard.add(keyCodes[i]); NKROKeyboard.send();
            break;

          case REPEAT:
            // Un primer toc i programa l’auto-repeat
            NKROKeyboard.add(keyCodes[i]); NKROKeyboard.send();
            NKROKeyboard.remove(keyCodes[i]); NKROKeyboard.send();
            nextRepeatAtMs[i] = now + REPEAT_DELAY_MS;
            break;
        }
      } else {
        // --- TRANSICIÓ: PREMUT -> NO premut ---
        switch (keyBehavior[i]) {
          case TAP:
            // Res a fer (ja es va alliberar en el toc)
            break;
          case HOLD:
            // Allibera
            NKROKeyboard.remove(keyCodes[i]); NKROKeyboard.send();
            break;
          case REPEAT:
            // Atura el cicle de repetició
            nextRepeatAtMs[i] = 0;
            break;
        }
      }

      lastState[i] = raw;
    }

    // --- Auto-repeat per tecles en REPEAT mentre es manté premut ---
    if (keyBehavior[i] == REPEAT && lastState[i]) { // encara premut
      if (nextRepeatAtMs[i] != 0 && now >= nextRepeatAtMs[i]) {
        // Envia un toc (press+release)
        NKROKeyboard.add(keyCodes[i]); NKROKeyboard.send();
        NKROKeyboard.remove(keyCodes[i]); NKROKeyboard.send();
        nextRepeatAtMs[i] = now + REPEAT_RATE_MS;
      }
    }
  }
}

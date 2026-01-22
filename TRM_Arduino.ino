/*
  Tiny Recursive Model (TRM) - Arduino
  Compatible amb:
   - Arduino UNO R4 WiFi
   - Arduino Nano 33 BLE Sense

  Entrada: u (float) via Serial (ex: 0.5)
  x = [u, sin(t), 1.0]
  Estat intern N=8
  s_{t+1} = tanh(Ws*s_t + Wi*x + b)
  y = Wo·s
  LED:
   - y >  0.35  -> LED ON
   - y < -0.35  -> LED OFF
   - altrament  -> BLINK lent
*/

#include <Arduino.h>
#include <math.h>

static const int N = 8;
static const int IN = 3;

float state[N] = {0};

// Pesos (mateixos que a Python)
const float Ws[N][N] = {
  {0.55, 0.05, 0.00, 0.00, 0.10, 0.00, 0.00, 0.00},
  {0.00, 0.50, 0.08, 0.00, 0.00, 0.10, 0.00, 0.00},
  {0.00, 0.00, 0.52, 0.07, 0.00, 0.00, 0.10, 0.00},
  {0.10, 0.00, 0.00, 0.48, 0.07, 0.00, 0.00, 0.10},
  {0.00, 0.10, 0.00, 0.00, 0.50, 0.07, 0.00, 0.00},
  {0.00, 0.00, 0.10, 0.00, 0.00, 0.50, 0.07, 0.00},
  {0.00, 0.00, 0.00, 0.10, 0.00, 0.00, 0.52, 0.07},
  {0.07, 0.00, 0.00, 0.00, 0.10, 0.00, 0.00, 0.50}
};

const float Wi[N][IN] = {
  { 0.60, 0.20, 0.00},
  {-0.30, 0.25, 0.10},
  { 0.15,-0.35, 0.05},
  { 0.10, 0.10, 0.00},
  {-0.20, 0.15, 0.05},
  { 0.05, 0.30, 0.00},
  { 0.25,-0.10, 0.05},
  {-0.10, 0.05, 0.10}
};

const float b[N]  = {0.00, 0.02, -0.01, 0.00, 0.01, 0.00, -0.02, 0.01};
const float Wo[N] = {0.30, -0.10, 0.25, 0.05, -0.20, 0.15, 0.10, 0.05};

float u = 0.0f;

static inline float clampf(float x, float lo, float hi) {
  if (x < lo) return lo;
  if (x > hi) return hi;
  return x;
}

// Tanh “segura” (evita saturacions rares)
static inline float tanh_safe(float x) {
  x = clampf(x, -8.0f, 8.0f);
  return tanhf(x);
}

float trm_step(float x0, float x1, float x2) {
  float new_state[N];

  for (int i = 0; i < N; i++) {
    float acc = b[i];

    // Ws * state
    for (int j = 0; j < N; j++) {
      acc += Ws[i][j] * state[j];
    }

    // Wi * x
    acc += Wi[i][0] * x0;
    acc += Wi[i][1] * x1;
    acc += Wi[i][2] * x2;

    new_state[i] = tanh_safe(acc);
  }

  // actualitza estat
  for (int i = 0; i < N; i++) state[i] = new_state[i];

  // y = Wo·state
  float y = 0.0f;
  for (int i = 0; i < N; i++) y += Wo[i] * state[i];
  return y;
}

bool readFloatFromSerial(float &out) {
  // Llegeix una línia; si és un float vàlid, retorna true
  static String buf;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (buf.length() == 0) continue;
      out = buf.toFloat();  // Arduino: parse tolerant
      buf = "";
      return true;
    } else {
      buf += c;
      if (buf.length() > 32) buf.remove(0, 16); // evita buffers infinits
    }
  }
  return false;
}

unsigned long lastTick = 0;
unsigned long lastBlink = 0;
bool blinkState = false;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  delay(300);

  Serial.println("\nTRM Arduino en execució.");
  Serial.println("Entra un número per u i prem Enter (ex: 0.5).");
  Serial.println("x = [u, sin(t), 1.0]");
  Serial.println("Sortida y controla LED. També imprimeixo y i un resum d'estat.\n");
}

void loop() {
  float val;
  if (readFloatFromSerial(val)) {
    u = clampf(val, -2.0f, 2.0f);
    Serial.print("Nou u = ");
    Serial.println(u, 4);
  }

  unsigned long now = millis();
  const unsigned long dt_ms = 150;

  if (now - lastTick >= dt_ms) {
    lastTick = now;

    float t = (float)now / 1000.0f;
    float x0 = u;
    float x1 = sinf(t);
    float x2 = 1.0f;

    float y = trm_step(x0, x1, x2);

    // LED policy
    if (y > 0.35f) {
      digitalWrite(LED_BUILTIN, HIGH);
    } else if (y < -0.35f) {
      digitalWrite(LED_BUILTIN, LOW);
    } else {
      // blink lent
      if (now - lastBlink >= 500) {
        lastBlink = now;
        blinkState = !blinkState;
        digitalWrite(LED_BUILTIN, blinkState ? HIGH : LOW);
      }
    }

    // Log per Serial
    Serial.print("u=");
    Serial.print(u, 3);
    Serial.print(" sin=");
    Serial.print(x1, 3);
    Serial.print(" y=");
    Serial.print(y, 4);
    Serial.print(" state=[");
    Serial.print(state[0], 2); Serial.print(",");
    Serial.print(state[1], 2); Serial.print(",");
    Serial.print(state[2], 2); Serial.print(",...,");
    Serial.print(state[N-1], 2);
    Serial.println("]");
  }
}

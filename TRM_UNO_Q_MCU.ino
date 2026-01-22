#include <Arduino.h>
#include <math.h>

// Mateix TRM que abans (8 estats, 3 inputs)
static const int N = 8;
static const int IN = 3;

float state[N] = {0};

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

static inline float clampf(float x, float lo, float hi){ return x<lo?lo:(x>hi?hi:x); }
static inline float tanh_safe(float x){ x=clampf(x,-8.0f,8.0f); return tanhf(x); }

float trm_step(float x0, float x1, float x2){
  float ns[N];
  for(int i=0;i<N;i++){
    float acc=b[i];
    for(int j=0;j<N;j++) acc += Ws[i][j]*state[j];
    acc += Wi[i][0]*x0 + Wi[i][1]*x1 + Wi[i][2]*x2;
    ns[i]=tanh_safe(acc);
  }
  for(int i=0;i<N;i++) state[i]=ns[i];
  float y=0.0f; for(int i=0;i<N;i++) y += Wo[i]*state[i];
  return y;
}

bool readFloatLine(float &out){
  static String buf;
  while(Serial.available()){
    char c=(char)Serial.read();
    if(c=='\n' || c=='\r'){
      if(buf.length()==0) continue;
      out = buf.toFloat();
      buf="";
      return true;
    } else {
      buf += c;
      if(buf.length()>64) buf.remove(0,32);
    }
  }
  return false;
}

unsigned long lastTick=0;

void setup(){
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);

  Serial.println("\nUNO Q MCU TRM ready.");
  Serial.println("Protocol: envia 'u=<float>' o directament un float + Enter.");
}

void loop(){
  // accepta línia; tolerant
  float val;
  if(readFloatLine(val)){
    u = clampf(val, -2.0f, 2.0f);
  }

  unsigned long now = millis();
  if(now - lastTick >= 100){
    lastTick = now;
    float t = now/1000.0f;
    float y = trm_step(u, sinf(t), 1.0f);

    // LED policy
    if(y > 0.35f) digitalWrite(LED_BUILTIN, HIGH);
    else if(y < -0.35f) digitalWrite(LED_BUILTIN, LOW);
    else digitalWrite(LED_BUILTIN, (now/500)%2);

    // retorna una línia fàcil de parsejar des de Linux
    Serial.print("y=");
    Serial.print(y, 6);
    Serial.print(" u=");
    Serial.print(u, 4);
    Serial.print(" s0=");
    Serial.print(state[0], 4);
    Serial.print(" s7=");
    Serial.println(state[N-1], 4);
  }
}

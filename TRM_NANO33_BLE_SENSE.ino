#include <Arduino.h>
#include <math.h>

// --- IMU auto-include: Nano 33 BLE Sense (LSM9DS1) vs Rev2 (BMI270) ---
#if __has_include(<Arduino_LSM9DS1.h>)
  #include <Arduino_LSM9DS1.h>
  #define IMU_LIB_LSM9DS1 1
#elif __has_include(<Arduino_BMI270_BMM150.h>)
  #include <Arduino_BMI270_BMM150.h>
  #define IMU_LIB_BMI270 1
#else
  #error "No trobo llibreria IMU. Instal·la Arduino_LSM9DS1 o Arduino_BMI270_BMM150."
#endif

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
      if(buf.length()>32) buf.remove(0,16);
    }
  }
  return false;
}

unsigned long lastTick=0;

void setup(){
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);

  if(!IMU.begin()){
    Serial.println("ERROR: IMU.begin() ha fallat.");
    while(1){ delay(500); digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); }
  }

  Serial.println("\nTRM Nano 33 BLE Sense (u + IMU magnitude)");
  Serial.println("Entra u (float) i Enter. Mou la placa per afectar l'entrada IMU.");
}

void loop(){
  float val;
  if(readFloatLine(val)){
    u = clampf(val, -2.0f, 2.0f);
    Serial.print("u=");
    Serial.println(u, 3);
  }

  unsigned long now = millis();
  if(now - lastTick >= 150){
    lastTick = now;

    float ax=0, ay=0, az=0;

    // Accel available API differs slightly; these work for both libs:
    if(IMU.accelerationAvailable()){
      IMU.readAcceleration(ax, ay, az);
    }

    // Magnitud acceleració (aprox, inclou gravetat). Normalitza a rang ~[0..2]
    float amag = sqrtf(ax*ax + ay*ay + az*az);   // en g (normalment ~1.0 en repòs)
    float x1 = clampf((amag - 1.0f) * 2.0f, -1.0f, 1.0f); // moviment -> [-1..1] aprox
    float y = trm_step(u, x1, 1.0f);

    // LED policy
    if(y > 0.35f) digitalWrite(LED_BUILTIN, HIGH);
    else if(y < -0.35f) digitalWrite(LED_BUILTIN, LOW);
    else digitalWrite(LED_BUILTIN, (now/500)%2);

    Serial.print("amag=");
    Serial.print(amag, 3);
    Serial.print(" x1(IMU)=");
    Serial.print(x1, 3);
    Serial.print(" y=");
    Serial.print(y, 4);
    Serial.println();
  }
}

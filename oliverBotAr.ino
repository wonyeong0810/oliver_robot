#include <SoftwareWire.h>

int RPWM1 = 5;
int LPWM1 = 6;
int R_EN1 = 13;
int L_EN1 = 8;
int RPWM2 = 9;
int LPWM2 = 10;
int R_EN2 = 11;
int L_EN2 = 12;

int RPWM3 = 7;
int LPWM3 = A3;
int R_EN3 = A2;
int L_EN3 = A1;

int cruisePWM = 60;
int kickPWM = 100;
int kickDuration = 40;
bool isStopped = true;

const uint8_t ENC1_A = 2;
const uint8_t ENC1_B = 4;
const uint8_t ENC2_A = 3;
const uint8_t ENC2_B = A0;

volatile long enc1Count = 0;
volatile long enc2Count = 0;
unsigned long lastPrintMs = 0;
long lastCount1 = 0;
long lastCount2 = 0;

#define MPU_ADDR 0x68
int16_t gz_offset = 0;
const int MPU_SDA = 14;
const int MPU_SCL = 15;
SoftwareWire MpuWire(MPU_SDA, MPU_SCL);

void setupMPU6050() {
  MpuWire.begin();
  delay(100);
  MpuWire.beginTransmission(MPU_ADDR);
  MpuWire.write(0x6B);
  MpuWire.write(0x00);
  MpuWire.endTransmission();
  delay(100);
}

bool readMPU6050Raw(int16_t &ax, int16_t &ay, int16_t &az,
                    int16_t &gx, int16_t &gy, int16_t &gz) {
  MpuWire.beginTransmission(MPU_ADDR);
  MpuWire.write(0x3B);
  MpuWire.endTransmission();
  MpuWire.requestFrom(MPU_ADDR, 14);

  if (MpuWire.available() == 14) {
    ax = (MpuWire.read() << 8) | MpuWire.read();
    ay = (MpuWire.read() << 8) | MpuWire.read();
    az = (MpuWire.read() << 8) | MpuWire.read();
    MpuWire.read(); MpuWire.read();
    gx = (MpuWire.read() << 8) | MpuWire.read();
    gy = (MpuWire.read() << 8) | MpuWire.read();
    gz = (MpuWire.read() << 8) | MpuWire.read();
    return true;
  }
  return false;
}

void calibrateIMU() {
  long gz_sum = 0;
  int16_t ax, ay, az, gx, gy, gz;
  for (int i = 0; i < 200; i++) {
    if (readMPU6050Raw(ax, ay, az, gx, gy, gz)) gz_sum += gz;
    delay(10);
  }
  gz_offset = (int16_t)(gz_sum / 200);
}

void isrEnc1A() {
  enc1Count += (digitalRead(ENC1_A) == digitalRead(ENC1_B)) ? -1 : 1;
}

void isrEnc2A() {
  enc2Count += (digitalRead(ENC2_A) == digitalRead(ENC2_B)) ? 1 : -1;
}

void motorStop() {
  analogWrite(RPWM1, 0); analogWrite(LPWM1, 0);
  analogWrite(RPWM2, 0); analogWrite(LPWM2, 0);
  analogWrite(RPWM3, 0); analogWrite(LPWM3, 0);
  isStopped = true;
}

void motorForward(int pwm) {
  int s = isStopped ? kickPWM : cruisePWM;
  analogWrite(RPWM1, s); analogWrite(LPWM1, 0);
  analogWrite(RPWM2, 0); analogWrite(LPWM2, s);
  if (isStopped) {
    delay(kickDuration);
    analogWrite(RPWM1, pwm); analogWrite(LPWM1, 0);
    analogWrite(RPWM2, 0); analogWrite(LPWM2, pwm);
  }
  isStopped = false;
}

void motorBackward(int pwm) {
  int s = isStopped ? kickPWM : cruisePWM;
  analogWrite(RPWM1, 0); analogWrite(LPWM1, s);
  analogWrite(RPWM2, s); analogWrite(LPWM2, 0);
  if (isStopped) {
    delay(kickDuration);
    analogWrite(RPWM1, 0); analogWrite(LPWM1, pwm);
    analogWrite(RPWM2, pwm); analogWrite(LPWM2, 0);
  }
  isStopped = false;
}

void motorLeft(int pwm) {
  int s = isStopped ? kickPWM : cruisePWM;
  analogWrite(RPWM1, s); analogWrite(LPWM1, 0);
  analogWrite(RPWM2, s); analogWrite(LPWM2, 0);
  if (isStopped) {
    delay(kickDuration);
    analogWrite(RPWM1, pwm); analogWrite(LPWM1, 0);
    analogWrite(RPWM2, pwm); analogWrite(LPWM2, 0);
  }
  isStopped = false;
}

void motorRight(int pwm) {
  int s = isStopped ? kickPWM : cruisePWM;
  analogWrite(RPWM1, 0); analogWrite(LPWM1, s);
  analogWrite(RPWM2, 0); analogWrite(LPWM2, s);
  if (isStopped) {
    delay(kickDuration);
    analogWrite(RPWM1, 0); analogWrite(LPWM1, pwm);
    analogWrite(RPWM2, 0); analogWrite(LPWM2, pwm);
  }
  isStopped = false;
}

void motorExtraForward() {
  analogWrite(RPWM3, 120);
  analogWrite(LPWM3, 0);
}

void motorExtraBackward() {
  analogWrite(RPWM3, 0);
  analogWrite(LPWM3, 120);
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(RPWM1, OUTPUT); pinMode(LPWM1, OUTPUT);
  pinMode(R_EN1, OUTPUT); pinMode(L_EN1, OUTPUT);
  digitalWrite(R_EN1, HIGH); digitalWrite(L_EN1, HIGH);

  pinMode(RPWM2, OUTPUT); pinMode(LPWM2, OUTPUT);
  pinMode(R_EN2, OUTPUT); pinMode(L_EN2, OUTPUT);
  digitalWrite(R_EN2, HIGH); digitalWrite(L_EN2, HIGH);

  pinMode(RPWM3, OUTPUT); pinMode(LPWM3, OUTPUT);
  pinMode(R_EN3, OUTPUT); pinMode(L_EN3, OUTPUT);
  digitalWrite(R_EN3, HIGH); digitalWrite(L_EN3, HIGH);

  pinMode(ENC1_A, INPUT_PULLUP); pinMode(ENC1_B, INPUT_PULLUP);
  pinMode(ENC2_A, INPUT_PULLUP); pinMode(ENC2_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC1_A), isrEnc1A, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC2_A), isrEnc2A, CHANGE);

  setupMPU6050();
  calibrateIMU();
  lastPrintMs = millis();
}

void loop() {
  if (Serial.available() > 0) {
    char key = Serial.read();

    if (key == 'W' || key == 'w') motorForward(cruisePWM);
    else if (key == 'S' || key == 's') motorBackward(cruisePWM);
    else if (key == 'A' || key == 'a') motorLeft(cruisePWM);
    else if (key == 'D' || key == 'd') motorRight(cruisePWM);
    else if (key == 'R' || key == 'r') motorExtraForward();
    else if (key == 'T' || key == 't') motorExtraBackward();
    else if (key == 'X' || key == 'x') motorStop();
  }

  unsigned long now = millis();
  if (now - lastPrintMs >= 100) {
    noInterrupts();
    long c1 = enc1Count;
    long c2 = enc2Count;
    interrupts();

    float cps1 = (c1 - lastCount1) * 10.0f;
    float cps2 = (c2 - lastCount2) * 10.0f;

    int16_t ax, ay, az, gx, gy, gz;
    int16_t gz_cal = 0;
    if (readMPU6050Raw(ax, ay, az, gx, gy, gz)) {
      gz_cal = gz - gz_offset;
    }

    Serial.print(cps1); Serial.print(",");
    Serial.print(cps2); Serial.print(",");
    Serial.println(gz_cal);

    lastCount1 = c1;
    lastCount2 = c2;
    lastPrintMs = now;
  }
}

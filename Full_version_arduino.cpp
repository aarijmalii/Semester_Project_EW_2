#include <Servo.h>
#include <Wire.h>

// ── Motor Pins ────────────────────────────────
#define IN1 4
#define IN2 5
#define IN3 6
#define IN4 7

// ── Sensor Pins ───────────────────────────────
#define SERVO_PIN  8
#define TRIG_PIN   A0
#define ECHO_PIN   A1

// ── MPU6050 ───────────────────────────────────
#define MPU 0x68

Servo scanServo;
int scanAngle        = 0;
int scanStep         = 3;
bool scanDir         = true;
unsigned long lastScan  = 0;
unsigned long lastGyro  = 0;
float heading        = 0;
float posX           = 0;
float posY           = 0;
float gyroZoffset    = 0;

// ─────────────────────────────────────────────
void setupMPU() {
  Wire.beginTransmission(MPU);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission();
  long sum = 0;
  for (int i = 0; i < 200; i++) {
    Wire.beginTransmission(MPU);
    Wire.write(0x47);
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)MPU,(uint8_t)2,(uint8_t)true);
    int16_t gz = Wire.read() << 8 | Wire.read();
    sum += gz;
    delay(5);
  }
  gyroZoffset = sum / 200.0;
  Serial.println("MPU Ready!");
}

void updateHeading() {
  if (millis() - lastGyro > 20) {
    float dt = (millis() - lastGyro) / 1000.0;
    lastGyro = millis();
    Wire.beginTransmission(MPU);
    Wire.write(0x47);
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)MPU,(uint8_t)2,(uint8_t)true);
    int16_t gz = Wire.read() << 8 | Wire.read();
    float gyroZ = (gz - gyroZoffset) / 131.0;
    if (abs(gyroZ) > 0.5) heading += gyroZ * dt;
    if (heading > 360) heading -= 360;
    if (heading < 0)   heading += 360;
  }
}

void setup() {
  Serial.begin(115200); // Kept the faster baud rate for smooth scanning
  Wire.begin();
  
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  scanServo.attach(SERVO_PIN);
  scanServo.write(0);
  delay(500);
  setupMPU();
  stopCar();
  Serial.println("READY");
}

float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long dur = pulseIn(ECHO_PIN, HIGH, 30000);
  if (dur == 0) return 400.0;
  return (dur * 0.0343) / 2.0;
}

void doScan() {
  if (millis() - lastScan > 50) {
    lastScan = millis();
    scanServo.write(scanAngle);
    float dist = getDistance();
    Serial.print(scanAngle);   Serial.print(",");
    Serial.print(dist);        Serial.print(",");
    Serial.print(heading);     Serial.print(",");
    Serial.print(posX);        Serial.print(",");
    Serial.println(posY);
    
    if (scanDir) {
      scanAngle += scanStep;
      if (scanAngle >= 180) scanDir = false;
    } else {
      scanAngle -= scanStep;
      if (scanAngle <= 0) scanDir = true;
    }
  }
}

void moveForward() {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  posX += 2 * sin(radians(heading));
  posY += 2 * cos(radians(heading));
}

void moveBackward() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  posX -= 2 * sin(radians(heading));
  posY -= 2 * cos(radians(heading));
}

void turnLeft() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnRight() {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}

void stopCar() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

void loop() {
  updateHeading();
  
  if (Serial.available()) {
    char cmd = Serial.read();
    if      (cmd == 'F') moveForward();
    else if (cmd == 'B') moveBackward();
    else if (cmd == 'L') turnLeft();
    else if (cmd == 'R') turnRight();
    else if (cmd == 'S') stopCar();
  }
  
  doScan();
}
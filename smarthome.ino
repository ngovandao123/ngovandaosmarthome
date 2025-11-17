#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// --- LCD I2C 16x2, địa chỉ 0x27 ---
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- Chân ---
const int gasSensorPin = A0;
const int lightSensorPin1 = A1;
const int lightSensorPin2 = A2;
const int lightSensorPin3 = A3;
const int buzzerPin = 8;
const int ledGasPin = 7;
const int ledLightPin1 = 6;
const int ledLightPin2 = 5;
const int ledLightPin3 = 4;
const int servoGasPin = 9;
const int servoFacePin = 10;
const int lcdPowerPin = 3; // Bật/tắt LCD qua transistor/relay

// --- Ngưỡng ---
const int gasThreshold = 300;
const int lightThreshold1 = 500;
const int lightThreshold2 = 500;
const int lightThreshold3 = 500;

// --- Servo ---
Servo gasServo;    // Servo 1: cửa gas
Servo faceServo;   // Servo 2: nhận diện

bool faceRecognized = false;
bool led1Allow = true;
bool led2Allow = true;

// --- Trạng thái cửa khí gas ---
bool doorOpen = false;
bool gasAlert = false;
unsigned long gasDetectedTime = 0;
const unsigned long gasOpenDuration = 5000; // 5 giây

// --- Serial buffer ---
String inBuffer = "";

// --- LCD trạng thái ---
bool lcdOn = false;

void setup() {
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledGasPin, OUTPUT);
  pinMode(ledLightPin1, OUTPUT);
  pinMode(ledLightPin2, OUTPUT);
  pinMode(ledLightPin3, OUTPUT);
  pinMode(lcdPowerPin, OUTPUT);
  digitalWrite(lcdPowerPin, LOW); // LCD tắt lúc khởi động

  gasServo.attach(servoGasPin);
  faceServo.attach(servoFacePin);
  gasServo.write(0);
  faceServo.write(0);

  Serial.begin(9600);
  Serial.setTimeout(50);

  lcd.init();
  lcd.backlight();
  lcd.clear();
}

void processCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  Serial.print("CMD recv: "); Serial.println(cmd);

  if (cmd == "FACE_ON" || cmd == "1") {
    faceRecognized = true;
    faceServo.write(90);   // mở ngay
    Serial.println("CMD -> FACE ON");
  } 
  else if (cmd == "FACE_OFF" || cmd == "0") {
    faceRecognized = false;
    faceServo.write(0);    // đóng ngay
    Serial.println("CMD -> FACE OFF");
  } 
  else if (cmd == "L1_ON") { led1Allow = true; Serial.println("CMD -> L1_ON"); }
  else if (cmd == "L1_OFF") { led1Allow = false; Serial.println("CMD -> L1_OFF"); }
  else if (cmd == "L2_ON") { led2Allow = true; Serial.println("CMD -> L2_ON"); }
  else if (cmd == "L2_OFF") { led2Allow = false; Serial.println("CMD -> L2_OFF"); }
}

void showGasAlertLCD(String line1, String line2){
  if(!lcdOn){
    digitalWrite(lcdPowerPin, HIGH);
    lcdOn = true;
  }
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(line1);
  lcd.setCursor(0,1); lcd.print(line2);
}

void hideLCD(){
  if(lcdOn){
    lcd.clear();
    digitalWrite(lcdPowerPin, LOW);
    lcdOn = false;
  }
}

void loop() {
  unsigned long currentMillis = millis();

  // --- 1) Đọc Serial ---
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      processCommand(inBuffer);
      inBuffer = "";
    } else {
      inBuffer += c;
      if (inBuffer.length() > 64) inBuffer = inBuffer.substring(inBuffer.length()-64);
    }
  }

  // --- 2) Đọc cảm biến ---
  int gasValue = analogRead(gasSensorPin);
  int lightValue1 = analogRead(lightSensorPin1);
  int lightValue2 = analogRead(lightSensorPin2);
  int lightValue3 = analogRead(lightSensorPin3);

  // --- 3) Xử lý khí gas (servo 1) ---
  if (gasValue > gasThreshold && !doorOpen){
    gasServo.write(90);       // mở ngay
    doorOpen = true;
    gasDetectedTime = currentMillis;
    gasAlert = true;
    digitalWrite(ledGasPin, HIGH);
    digitalWrite(buzzerPin, HIGH);
    Serial.println("GAS_DETECTED");
    showGasAlertLCD("GAS_DETECTED","DOOR OPEN");
  }

  if (doorOpen && (currentMillis - gasDetectedTime > gasOpenDuration)){
    gasServo.write(0);        // đóng ngay
    doorOpen = false;
    gasAlert = false;
    digitalWrite(ledGasPin, LOW);
    digitalWrite(buzzerPin, LOW);
    Serial.println("GAS_CLEARED");
    hideLCD();
  }

  // --- 4) LED ánh sáng ---
  digitalWrite(ledLightPin1, (lightValue1 < lightThreshold1) && led1Allow ? HIGH : LOW);
  digitalWrite(ledLightPin2, (lightValue2 < lightThreshold2) && led2Allow ? HIGH : LOW);
  digitalWrite(ledLightPin3, lightValue3 < lightThreshold3 ? HIGH : LOW);

  // --- 5) Debug Serial ---
  static unsigned long lastPrint = 0;
  if (currentMillis - lastPrint > 1000){
    lastPrint = currentMillis;
    Serial.print("Gas: "); Serial.print(gasValue);
    Serial.print(" | L1: "); Serial.print(lightValue1);
    Serial.print(" | L2: "); Serial.print(lightValue2);
    Serial.print(" | L3: "); Serial.println(lightValue3);
  }

  delay(5);
}

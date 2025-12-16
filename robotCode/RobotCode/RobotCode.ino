#include <esp_now.h>
#include <WiFi.h>

// --- PIN DEFINITIONS ---
// Motor A (Left)
#define ENA 25
#define IN1 26
#define IN2 27

// Motor B (Right)
#define ENB 14
#define IN3 12
#define IN4 13

// Sensors & LEDs
#define TRIG_PIN 5
#define ECHO_PIN 18 
#define FRONT_LEDS 23
#define LEFT_LED 33
#define RIGHT_LED 32

const int freq = 1000; 
const int resolution = 8;

// --- DATA STRUCTURE ---
typedef struct struct_message {
  int x; // You assigned VRy (Forward/Back) to this
  int y; // You assigned VRx (Left/Right) to this
  bool lightToggle;
  bool flashBtn;
} struct_message;

struct_message incomingData;

// --- VARIABLES ---
long duration;
int distance;
bool obstacleDetected = false;

// Motor Control Functions
void setLeftMotor(int speed) {
  if (speed > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else if (speed < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }
  ledcWrite(ENA, abs(speed));
}

void setRightMotor(int speed) {
  if (speed > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (speed < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }
  ledcWrite(ENB, abs(speed));
}

void OnDataRecv(const esp_now_recv_info_t * info, const uint8_t *incomingDataPtr, int len) {
  memcpy(&incomingData, incomingDataPtr, sizeof(incomingData));
}

void setup() {
  Serial.begin(115200);
  
  // Set Safe Center Values (based on your readings)
  incomingData.x = 1827; 
  incomingData.y = 1729; 

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  ledcAttach(ENA, freq, resolution);
  ledcAttach(ENB, freq, resolution);

  pinMode(FRONT_LEDS, OUTPUT);
  pinMode(LEFT_LED, OUTPUT);
  pinMode(RIGHT_LED, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
  // 1. MEASURE DISTANCE
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH);
  distance = duration * 0.034 / 2;

  if (distance > 0 && distance < 20) {
    obstacleDetected = true;
  } else {
    obstacleDetected = false;
  }

  // 2. LOGIC MAPPING (Matches your XY Plan)
  
  // THROTTLE (Forward/Back) comes from X Data
  // Input 0 (Forward) -> Output 255 (Positive Speed)
  // Input 4095 (Back) -> Output -255 (Reverse)
  int throttle = map(incomingData.x, 0, 4095, 255, -255);

  // STEERING (Left/Right) comes from Y Data
  // Input 4095 (Left) -> Output -255 (Turn Left)
  // Input 0 (Right) -> Output 255 (Turn Right)
  int steering = map(incomingData.y, 0, 4095, 255, -255);

  // DEADZONE
  if (abs(throttle) < 50) throttle = 0;
  if (abs(steering) < 50) steering = 0;

  // 3. MIXING ALGORITHM (Differential Drive)
  int leftSpeed = throttle + steering;
  int rightSpeed = throttle - steering;

  // Limit Max Speed
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  // 4. OBSTACLE SAFETY
  // If obstacle detected AND we are trying to go forward (throttle > 0) -> STOP
  if (obstacleDetected && throttle > 0) {
    leftSpeed = 0; 
    rightSpeed = 0;
  }

  // 5. DRIVE MOTORS
  setLeftMotor(leftSpeed);
  setRightMotor(rightSpeed);

  // 6. LED LOGIC
  if (incomingData.lightToggle || incomingData.flashBtn) {
    digitalWrite(FRONT_LEDS, HIGH);
  } else {
    digitalWrite(FRONT_LEDS, LOW);
  }

  // Use 'steering' variable for turn signals
  if (steering < -50) { 
    digitalWrite(LEFT_LED, HIGH);
    digitalWrite(RIGHT_LED, LOW);
  } 
  else if (steering > 50) { 
    digitalWrite(LEFT_LED, LOW);
    digitalWrite(RIGHT_LED, HIGH);
  } 
  else {
    digitalWrite(LEFT_LED, LOW);
    digitalWrite(RIGHT_LED, LOW);
  }

  delay(10);
}
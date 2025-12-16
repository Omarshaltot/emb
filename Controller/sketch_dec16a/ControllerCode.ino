#include <esp_now.h>
#include <WiFi.h>

// 1. YOUR ROBOT'S MAC ADDRESS
uint8_t broadcastAddress[] = {0x08, 0x3A, 0xF2, 0x70, 0x00, 0xE4};

// 2. PIN DEFINITIONS
// IMPORTANT: Make sure your wires are physically on 34 and 35!
#define VRX_PIN 34  
#define VRY_PIN 35  
#define BTN1_PIN 23 
#define BTN2_PIN 22 

// 3. DATA STRUCTURE
typedef struct struct_message {
  int x;
  int y;
  bool lightToggle; 
  bool flashBtn;    
} struct_message;

struct_message myData;

// VARIABLES
bool lastBtn1State = HIGH;
bool currentLightState = false;
bool isConnected = false;      
bool wasConnected = false;     

esp_now_peer_info_t peerInfo;

// --- 4. CALLBACK FUNCTION ---
void OnDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  if (status == ESP_NOW_SEND_SUCCESS) {
    isConnected = true;
  } else {
    isConnected = false;
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  // Buttons use Internal Pullup resistor
  pinMode(BTN1_PIN, INPUT_PULLUP);
  pinMode(BTN2_PIN, INPUT_PULLUP);

  // Analog pins (34, 35) are Input Only by default, 
  // but adding this ensures they are ready.
  pinMode(VRX_PIN, INPUT);
  pinMode(VRY_PIN, INPUT);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_register_send_cb(OnDataSent);

  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
  
  Serial.print("Waiting for connection ");
}

void loop() {
  // 1. Read Joystick
  myData.x = analogRead(VRX_PIN);
  myData.y = analogRead(VRY_PIN);

  // --- YOUR DEBUG PRINTS ---
  Serial.println("analog readings :");
  Serial.print("analog X : ");
  Serial.println(myData.x);
  Serial.print("analog y : ");
  Serial.println(myData.y);
  // -------------------------

  // 2. Read Button 2
  myData.flashBtn = (digitalRead(BTN2_PIN) == LOW); 

  // 3. Toggle Logic (Button 1)
  bool btn1Read = digitalRead(BTN1_PIN);
  if (lastBtn1State == HIGH && btn1Read == LOW) {
    currentLightState = !currentLightState; 
  }
  lastBtn1State = btn1Read;
  myData.lightToggle = currentLightState;

  // Turn off toggle if flash button is pressed (Priority Logic)
  if(myData.flashBtn == 1){
    currentLightState = 0;
  }

  // 4. Send Data
  esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  
  // 5. PRINT CONNECTION STATUS
  if (isConnected) {
    if (!wasConnected) {
      Serial.println(); 
      Serial.println("Connected ✅");
      wasConnected = true;
    }
  } 
  else {
    if (wasConnected) {
      Serial.println();
      Serial.print("Connection Lost! Waiting ");
      wasConnected = false;
    }
    Serial.print("."); 
  }
  
  delay(100); 
}
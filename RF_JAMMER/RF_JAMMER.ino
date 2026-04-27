  #include <ELECHOUSE_CC1101_SRC_DRV.h>

#define CC1101_SCK   18
#define CC1101_MISO  19
#define CC1101_MOSI  23
#define CC1101_CSN   5
#define BOOT_BUTTON  0    // Tombol BOOT pada ESP32
#define LED_PIN      2    // LED internal biru ESP32

bool jam = false;
bool lastButtonState = HIGH;
bool currentButtonState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  // Setup pin
  pinMode(BOOT_BUTTON, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  Serial.println("=== FSK JAMMER - 433.92MHz ===");
  Serial.println("Tombol BOOT: Start/Stop Jamming");
  Serial.println("LED Biru: Status Jamming");
  Serial.println("==============================");
  
  // Initialize CC1101
  ELECHOUSE_cc1101.setSpiPin(CC1101_SCK, CC1101_MISO, CC1101_MOSI, CC1101_CSN);
  ELECHOUSE_cc1101.Init();
  ELECHOUSE_cc1101.setModulation(0);  // FSK
  ELECHOUSE_cc1101.setMHZ(433.92);
  ELECHOUSE_cc1101.SetRx();
  
  Serial.println("✅ System Ready");
  Serial.println("📱 Press BOOT button to start/stop jamming");
  Serial.println();
}

void loop() {
  // Read button state with debounce
  bool reading = digitalRead(BOOT_BUTTON);
  
  // Check for button state change
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }
  
  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != currentButtonState) {
      currentButtonState = reading;
      
      // Button pressed (LOW when pressed)
      if (currentButtonState == LOW) {
        toggleJamming();
      }
    }
  }
  
  lastButtonState = reading;
  
  // Jamming transmission
  if (jam) {
    transmitJamming();
  }
  
  delay(10);
}

void toggleJamming() {
  jam = !jam;  // Toggle state
  
  if (jam) {
    // Start jamming
    ELECHOUSE_cc1101.SetTx();
    digitalWrite(LED_PIN, HIGH);  // LED ON
    
    Serial.println();
    Serial.println("🎯 JAMMING STARTED");
    Serial.println("📡 Frequency: 433.92 MHz");
    Serial.println("🔧 Modulation: FSK");
    Serial.println("💡 LED: ON");
    Serial.println();
  } else {
    // Stop jamming
    ELECHOUSE_cc1101.SetRx();
    digitalWrite(LED_PIN, LOW);   // LED OFF
    
    Serial.println();
    Serial.println("🛑 JAMMING STOPPED");
    Serial.println("📡 System in receive mode");
    Serial.println("💡 LED: OFF");
    Serial.println();
  }
}

void transmitJamming() {
  // Generate FSK jamming patterns
  byte data[16];
  static int pattern = 0;
  pattern = (pattern + 1) % 4;
  
  switch(pattern) {
    case 0:
      // Random noise
      for(int i = 0; i < 16; i++) data[i] = random(256);
      break;
    case 1:
      // Alternating pattern
      for(int i = 0; i < 16; i++) data[i] = (i % 2 == 0) ? 0x55 : 0xAA;
      break;
    case 2:
      // Solid pattern
      for(int i = 0; i < 16; i++) data[i] = 0xFF;
      break;
    case 3:
      // Checkerboard
      for(int i = 0; i < 16; i++) data[i] = (i % 4 < 2) ? 0xF0 : 0x0F;
      break;
  }
  
  ELECHOUSE_cc1101.SendData(data, 16);
  
  // Status indicator every 3 seconds
  static unsigned long lastStatus = 0;
  if (millis() - lastStatus > 3000) {
    Serial.println("🔊 Transmitting FSK jamming signal...");
    lastStatus = millis();
  }
  
  delay(15);
}
#include <SPI.h>
#include <LoRa.h>
#include <AESLib.h>

/*
 * ====================================================================
 * HARDWARE WIRING DIAGRAM: ARDUINO NANO / UNO TO AI-THINKER LORA 
 * ====================================================================
 * 
 * VOLTAGE WARNING: LoRa data pins are NOT 5V tolerant! 
 * Use 10k resistor voltage dividers on MOSI, SCK, CS, and RST lines.
 * 
 *   Ai-Thinker LoRa Pin   -->   Arduino Nano / Uno Pin
 *   -------------------         ----------------------
 *   3.3V                        3.3V Pin (Do NOT use 5V!)
 *   GND                         GND Pin
 *   MISO                        D12 (Hardware SPI MISO) -> Connect Directly
 *   MOSI                        D11 (Hardware SPI MOSI) -> Use 10k Resistor
 *   SCK                         D13 (Hardware SPI SCK)  -> Use 10k Resistor
 *   NSS / CS                    D10 (Digital Output)    -> Use 10k Resistor
 *   RST / Reset                 D9  (Digital Output)    -> Use 10k Resistor
 *   DIO0 / Interrupt            D2  (External Interrupt)-> Use 10k Resistor
 * 
 * ====================================================================
 */

// LoRa Pin Configuration for Arduino Nano
const int csPin = 10;          
const int resetPin = 9;        
const int dio0Pin = 2;         

AESLib aes;

// AES-256 requires a 32-byte key (exactly 32 characters)
uint8_t aes_key[] = "MySecret32ByteKeyForAES256Engine";

// Initialization Vector (IV) must be 16 bytes. 
// NOTE: For strong security, this should change per packet, but kept static here for simplicity.
uint8_t aes_iv[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

void setup() {
  Serial.begin(9600);
  while (!Serial);

  Serial.println("\n--- LoRa AES-256 Half-Duplex Node ---");
  
  LoRa.setPins(csPin, resetPin, dio0Pin);
  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa initialization failed! Check wiring.");
    while (1);
  }
  Serial.println("LoRa Hardware Ready.");
  
  showMenu();
}

void loop() {
  if (Serial.available() > 0) {
    char choice = toupper(Serial.read());
    
    if (choice == 'T') {
      handleTransmitMode();
      showMenu(); // Return to menu after transmitting
    } 
    else if (choice == 'R') {
      handleReceiveMode();
      showMenu(); // Return to menu after exiting receive mode
    }
  }
}

void showMenu() {
  Serial.println("\n=================================");
  Serial.println("Select Operation Mode:");
  Serial.println(" [T] - Encrypt & Transmit a Message");
  Serial.println(" [R] - Listen & Decrypt Incoming Messages");
  Serial.println("=================================");
  Serial.print("Enter choice: ");
}

// --- TRANSMIT MODE FUNCTION ---
void handleTransmitMode() {
  Serial.println("\n[TX MODE] Enter text to encrypt and send (max 60 chars):");
  
  // Wait for user input in Serial Monitor
  while (Serial.available() == 0) { delay(10); }
  
  String plaintext = Serial.readStringUntil('\n');
  plaintext.trim();
  
  if (plaintext.length() == 0) {
    Serial.println("Error: Empty message. Aborting TX.");
    return;
  }

  // Calculate padded length required by AES (multiples of 16 bytes)
  int originalLen = plaintext.length();
  int paddedLen = originalLen;
  if (paddedLen % 16 != 0) {
    paddedLen = ((paddedLen / 16) + 1) * 16;
  }

  // Allocate buffers
  char dataBuffer[paddedLen + 1];
  memset(dataBuffer, 0, sizeof(dataBuffer));
  plaintext.toCharArray(dataBuffer, sizeof(dataBuffer));

  // Reset IV before encryption (AESLib modifies it during the process)
  uint8_t current_iv[16];
  memcpy(current_iv, aes_iv, 16);

  Serial.print("Plaintext: ");
  Serial.println(dataBuffer);

  // Encrypt in-place using AES-256 (AES_MODE_256)
  aes.encrypt((uint8_t*)dataBuffer, paddedLen, aes_key, 256, current_iv);

  // Print raw encrypted hex data to Serial
  Serial.print("Encrypted HEX: ");
  for (int i = 0; i < paddedLen; i++) {
    if ((uint8_t)dataBuffer[i] < 0x10) Serial.print("0");
    Serial.print((uint8_t)dataBuffer[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  // Transmit raw encrypted bytes via LoRa
  Serial.println("Sending encrypted payload via LoRa...");
  LoRa.beginPacket();
  LoRa.write((uint8_t*)dataBuffer, paddedLen);
  LoRa.endPacket();
  Serial.println("Transmission Complete!");
}

// --- RECEIVE MODE FUNCTION ---
void handleReceiveMode() {
  Serial.println("\n[RX MODE] Listening for encrypted packets... Press any key to exit RX mode.");
  
  // Stay in receive loop until user presses a key in Serial Monitor
  while (Serial.available() == 0) {
    int packetSize = LoRa.parsePacket();
    
    // Check if packet exists and matches AES block sizes (16, 32, 48, 64 bytes)
    if (packetSize > 0 && packetSize % 16 == 0) {
      uint8_t rxBuffer[packetSize + 1];
      memset(rxBuffer, 0, sizeof(rxBuffer));
      
      int index = 0;
      while (LoRa.available() && index < packetSize) {
        rxBuffer[index++] = LoRa.read();
      }

      Serial.print("\nReceived Encrypted HEX: ");
      for (int i = 0; i < packetSize; i++) {
        if (rxBuffer[i] < 0x10) Serial.print("0");
        Serial.print(rxBuffer[i], HEX);
        Serial.print(" ");
      }
      Serial.println();

      // Reset IV before decryption
      uint8_t current_iv[16];
      memcpy(current_iv, aes_iv, 16);

      // Decrypt in-place
      aes.decrypt(rxBuffer, packetSize, aes_key, 256, current_iv);

      Serial.print("Decrypted Plaintext:  ");
      Serial.println((char*)rxBuffer);
      Serial.print("Signal Strength (RSSI): ");
      Serial.println(LoRa.packetRssi());
      Serial.println("---------------------------------");
    } 
    else if (packetSize > 0) {
      Serial.print("\nIgnored unaligned/corrupted packet size: ");
      Serial.println(packetSize);
    }
    delay(10);
  }
  
  // Flush the key pressed to exit RX mode
  while(Serial.available() > 0) { Serial.read(); }
  Serial.println("\nExiting RX Mode.");
}

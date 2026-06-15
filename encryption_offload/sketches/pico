#include <SPI.h>
#include <LoRa.h>
#include <Crypto.h>
#include <AES.h>

// ====================================================================================
//               COMPLETE HARDWARE PINOUT: LORA MODULE TO RASPBERRY PI PICO
// ====================================================================================
//  LoRa Pin    | Pico GP Pin | Pico Physical Pin | Function / Code Reference
// ------------------------------------------------------------------------------------
//  VCC / 3.3V  | 3V3 (OUT)   | Pin 36            | 3.3V Power Supply
//  GND         | GND         | Pin 38 (or 3, 8)  | Ground
//  NSS / CS    | GP17        | Pin 22            | const int csPin = 17;
//  RST / RESET | GP20        | Pin 26            | const int resetPin = 20;
//  DIO0 / IRQ  | GP21        | Pin 27            | const int irqPin = 21;
//  MISO / RX   | GP16        | Pin 21            | SPI.setRX(16); (SPI0 MISO)
//  MOSI / TX   | GP19        | Pin 25            | SPI.setTX(19); (SPI0 MOSI)
//  SCK / CLK   | GP18        | Pin 24            | SPI.setSCK(18); (SPI0 SCK)
// ====================================================================================

// --- Pin Allocations for Pi Pico ---
const int csPin = 17;          // GP17 (NSS)
const int resetPin = 20;     // GP20 (RST)
const int irqPin = 21;        // GP21 (DIO0)

// --- Cryptographic Configurations ---
const byte aesKey[] = {
  0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
  0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
  0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
  0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F
};

AES256 aes256;
bool isTransmitter = false;

void setup() {
  Serial.begin(115200);
  while (!Serial); // Wait for Serial Monitor

  Serial.println("\n--- Pi Pico LoRa Encrypted Transceiver ---");
  
  // Bind SPI0 hardware pins
  SPI.setRX(16);
  SPI.setTX(19);
  SPI.setSCK(18);
  
  LoRa.setPins(csPin, resetPin, irqPin);

  // Initialize RF (Change 433E6 to 868E6 or 915E6 if needed)
  if (!LoRa.begin(433E6)) {
    Serial.println("Error: LoRa Hardware Init Failed!");
    while (1);
  }
  Serial.println("LoRa Transceiver Hardware Ready.");

  // --- New: Power Level Output Configuration ---
  Serial.println("\nEnter TX Power Level (2 to 20 dBm):");
  while (Serial.available() == 0);
  int powerLevel = Serial.parseInt();
  
  // Constrain power settings within safe, legal hardware limits
  powerLevel = constrain(powerLevel, 2, 20); 
  LoRa.setTxPower(powerLevel);
  
  Serial.print("TX Power Level updated to: ");
  Serial.print(powerLevel);
  Serial.println(" dBm");
  // ----------------------------------------------

  // Mode assignment request via Serial Console
  Serial.println("\nSelect Operational Mode:");
  Serial.println("Type 'T' to Transmit a message.");
  Serial.println("Type 'R' to skip straight to Receive Mode.");
  
  while (true) {
    if (Serial.available() > 0) {
      char choice = toupper(Serial.read());
      if (choice == 'T') {
        isTransmitter = true;
        Serial.println("Selected: Transmit mode.");
        break;
      } else if (choice == 'R') {
        isTransmitter = false;
        Serial.println("Selected: Continuous Receive mode.");
        break;
      }
    }
  }
}

void loop() {
  if (isTransmitter) {
    Serial.println("\nEnter cleartext string to encrypt and transmit:");
    while (Serial.available() == 0);
    
    String rawInput = Serial.readStringUntil('\n');
    rawInput.trim();
    
    if (rawInput.length() > 0) {
      Serial.print("Cleartext payload: ");
      Serial.println(rawInput);
      
      int paddedLength = ((rawInput.length() / 16) + 1) * 16;
      byte blockBuffer[paddedLength];
      byte encryptedBuffer[paddedLength];
      
      memset(blockBuffer, 0, paddedLength);
      rawInput.getBytes(blockBuffer, paddedLength);

      aes256.setKey(aesKey, sizeof(aesKey));
      for (int i = 0; i < paddedLength; i += 16) {
        aes256.encryptBlock(&encryptedBuffer[i], &blockBuffer[i]);
      }

      LoRa.beginPacket();
      LoRa.write(encryptedBuffer, paddedLength);
      LoRa.endPacket();
      
      Serial.println("Data package encrypted and broadcast successfully.");
      Serial.println("Switching transceiver into fallback Receive Mode...");
      
      isTransmitter = false; 
    }
  } else {
    int packetSize = LoRa.parsePacket();
    if (packetSize > 0 && packetSize % 16 == 0) {
      byte cipherBuffer[packetSize];
      byte plainBuffer[packetSize];

      for (int i = 0; i < packetSize; i++) {
        cipherBuffer[i] = LoRa.read();
      }

      aes256.setKey(aesKey, sizeof(aesKey));
      for (int i = 0; i < packetSize; i += 16) {
        aes256.decryptBlock(&plainBuffer[i], &cipherBuffer[i]);
      }

      String decryptedString = "";
      for (int i = 0; i < packetSize; i++) {
        if (plainBuffer[i] != 0) { 
          decryptedString += (char)plainBuffer[i];
        }
      }

      Serial.println("\n--- Received Secure Packet ---");
      Serial.print("Decrypted Content: ");
      Serial.println(decryptedString);
      Serial.print("RSSI Signal strength: ");
      Serial.println(LoRa.packetRssi());
    }
  }
}

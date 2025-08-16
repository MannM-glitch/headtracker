#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// Define service and characteristic UUIDs
#define SERVICE_UUID        "12345678-1234-5678-1234-56789abcdef0"
#define CHARACTERISTIC_UUID "abcdef01-1234-5678-1234-56789abcdef0"

// Button pin
#define BUTTON_PIN 27

// Create an instance of the BNO055 sensor
Adafruit_BNO055 bno = Adafruit_BNO055(55);

// Create BLE characteristic
BLECharacteristic *pCharacteristic;

// Timer for message updates
unsigned long lastUpdateTime = 0;
const unsigned long updateInterval = 100; // Send message every 100 ms

// Gravity vector calibration values
float gravityOffsetX = 0;
float gravityOffsetY = 0;
float gravityOffsetZ = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("Initializing BNO055 and BLE...");

  // Initialize the BNO055 sensor
    if (!bno.begin()) {
    Serial.println("Failed to initialize BNO055! Check wiring or I2C address.");
    while (1); // Halt execution if sensor init fails
  }

  delay(1000); // Wait for the sensor to fully initialize

  bno.setExtCrystalUse(true); // Use external crystal for better accuracy

  Serial.println("BNO055 initialized successfully.");
 

  // Initialize BLE
  BLEDevice::init("testing"); // Set the Bluetooth device name
  BLEServer *pServer = BLEDevice::createServer();

  // Create BLE service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Create BLE characteristic
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ | 
                      BLECharacteristic::PROPERTY_NOTIFY
                    );

  // Add BLE descriptor
  pCharacteristic->addDescriptor(new BLE2902());

  // Start the BLE service
  pService->start();

  // Start advertising the BLE service
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->start();
  Serial.println("BLE advertising started!");

  // Configure the button pin
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {
  // Check if the button is pressed (active LOW)
  if (digitalRead(BUTTON_PIN) == LOW) {
    Serial.println("Button pressed! Calibrating gravity vector...");
    calibrateGravityVector();
    delay(500); // Debounce delay
  }

  // Send message every 100ms
  if (millis() - lastUpdateTime > updateInterval) {
    lastUpdateTime = millis();

    // Get the orientation data from the BNO055
    sensors_event_t event;
    bno.getEvent(&event);

    // Get pitch and yaw
    float pitch = event.orientation.x; // Pitch in -180 to 180 range
    float yaw = event.orientation.z;   // Yaw remains unchanged

    // Convert pitch from -180 to 180 to -90 to 90
    if (pitch > 90) {
      pitch = 180 - pitch;
    } else if (pitch < -90) {
      pitch = -180 - pitch;
    }

    // Format the message
    char message[50];
    sprintf(message, "A:%.2f B:%.2f", pitch, yaw);

    // Send the message over BLE
    pCharacteristic->setValue(message);
    pCharacteristic->notify();

    // Print the message to the serial monitor
    Serial.println(message);
  }
}

void calibrateGravityVector() {
  imu::Vector<3> gravity = bno.getVector(Adafruit_BNO055::VECTOR_GRAVITY);
  gravityOffsetX = gravity.x();
  gravityOffsetY = gravity.y();
  gravityOffsetZ = gravity.z();
  
  Serial.print("Gravity Offset: X=");
  Serial.print(gravityOffsetX);
  Serial.print(" Y=");
  Serial.print(gravityOffsetY);
  Serial.print(" Z=");
  Serial.println(gravityOffsetZ);
}

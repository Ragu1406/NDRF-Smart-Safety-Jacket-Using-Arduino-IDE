#include <Wire.h>
#include <MPU6050.h>
#include <DHT.h>

// ============ PIN DEFINITIONS ============
#define MQ135_PIN     A0
#define MQ7_PIN       A1
#define DHT_PIN       4
#define BUZZER_PIN    8
#define DHT_TYPE      DHT11

// ============ THRESHOLDS ============
#define MQ135_THRESHOLD   400   // Air quality danger level
#define MQ7_THRESHOLD     300   // CO danger level
#define TEMP_THRESHOLD    40    // °C
#define HUMID_THRESHOLD   80    // %
#define ACCEL_THRESHOLD   2.0   // g-force shock detection

// ============ OBJECTS ============
DHT dht(DHT_PIN, DHT_TYPE);
MPU6050 mpu;

void setup() {
  Serial.begin(9600);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // DHT11 Init
  dht.begin();

  // MPU6050 Init
  Wire.begin();
  mpu.initialize();
  if (mpu.testConnection()) {
    Serial.println("MPU6050 connected OK");
  } else {
    Serial.println("MPU6050 connection FAILED");
  }

  Serial.println("=== System Ready ===");
  Serial.println("Waiting for MQ sensors to warm up (30s)...");
  
  // Warm-up countdown
  for (int i = 30; i > 0; i--) {
    Serial.print("Warm-up: ");
    Serial.print(i);
    Serial.println("s remaining...");
    delay(1000);
  }

  Serial.println("=== Sensors Ready! ===\n");
}

void loop() {
  bool buzzerOn = false;

  // ============ MQ-135 ============
  int mq135Val = analogRead(MQ135_PIN);
  Serial.print("MQ-135 (Air Quality): ");
  Serial.print(mq135Val);
  if (mq135Val > MQ135_THRESHOLD) {
    Serial.print("  ⚠ WARNING: Poor Air Quality!");
    buzzerOn = true;
  }
  Serial.println();

  // ============ MQ-7 ============
  int mq7Val = analogRead(MQ7_PIN);
  Serial.print("MQ-7 (CO Level):      ");
  Serial.print(mq7Val);
  if (mq7Val > MQ7_THRESHOLD) {
    Serial.print("  ⚠ WARNING: High CO Detected!");
    buzzerOn = true;
  }
  Serial.println();

  // ============ DHT11 ============
  float temperature = dht.readTemperature();
  float humidity    = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT11: Read FAILED - check wiring!");
  } else {
    Serial.print("Temperature:          ");
    Serial.print(temperature);
    Serial.print(" °C");
    if (temperature > TEMP_THRESHOLD) {
      Serial.print("  ⚠ WARNING: High Temp!");
      buzzerOn = true;
    }
    Serial.println();

    Serial.print("Humidity:             ");
    Serial.print(humidity);
    Serial.print(" %");
    if (humidity > HUMID_THRESHOLD) {
      Serial.print("  ⚠ WARNING: High Humidity!");
      buzzerOn = true;
    }
    Serial.println();
  }

  // ============ MPU-6050 ============
  int16_t ax, ay, az;
  int16_t gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  // Convert raw to g (scale factor 16384 for ±2g range)
  float accelX = ax / 16384.0;
  float accelY = ay / 16384.0;
  float accelZ = az / 16384.0;

  // Convert gyro raw to °/s (scale factor 131 for ±250°/s)
  float gyroX = gx / 131.0;
  float gyroY = gy / 131.0;
  float gyroZ = gz / 131.0;

  Serial.print("Accel (g):            X=");
  Serial.print(accelX, 2);
  Serial.print("  Y=");
  Serial.print(accelY, 2);
  Serial.print("  Z=");
  Serial.println(accelZ, 2);

  Serial.print("Gyro  (°/s):          X=");
  Serial.print(gyroX, 1);
  Serial.print("  Y=");
  Serial.print(gyroY, 1);
  Serial.print("  Z=");
  Serial.println(gyroZ, 1);

  // Shock/tilt detection
  float totalAccel = sqrt(accelX*accelX + accelY*accelY + accelZ*accelZ);
  if (totalAccel > ACCEL_THRESHOLD) {
    Serial.println("  ⚠ WARNING: Shock/Tilt Detected!");
    buzzerOn = true;
  }

  // ============ BUZZER ============
  if (buzzerOn) {
    // Beep pattern for alert
    for (int i = 0; i < 3; i++) {
      digitalWrite(BUZZER_PIN, HIGH);
      delay(200);
      digitalWrite(BUZZER_PIN, LOW);
      delay(200);
    }
  } else {
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println("Status: ALL NORMAL ✓");
  }

  Serial.println("----------------------------------------");
  delay(2000); // Read every 2 seconds
}
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SensirionI2cScd4x.h>
#include "cgAnem.h"

// --- Параметры дисплея ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C

// Инициализируем CG_Anem (анемометр)
CG_Anem cgAnem(ANEM_I2C_ADDR); 
bool cgAnemOK = false; // флаг доступности анемометра

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
SensirionI2cScd4x scd4x;

// Время в формате HH:MM:SS от запуска
String timeStamp() {
  unsigned long ms = millis() / 1000;  
  int s = ms % 60;
  int m = (ms / 60) % 60;
  int h = (ms / 3600) % 24;
  
  char buf[12];
  sprintf(buf, "%02d:%02d:%02d", h, m, s);
  return String(buf);
}

// --- Ручная FRC-калибровка на 400 ppm ---
void calibrateAt400() {
  Serial.println(">>> Останавливаю измерения для калибровки...");
  scd4x.stopPeriodicMeasurement();
  delay(20000);  // стабилизация датчика

  uint16_t frcCorrection;
  uint16_t error = scd4x.performForcedRecalibration(400, frcCorrection);

  if (error) {
    Serial.print("Ошибка FRC, код: ");
    Serial.println(error);
  } else if (frcCorrection == 0xFFFF) {
    Serial.println("FRC не удалась (нет корректировки).");
  } else {
    Serial.print("FRC завершена, коррекция: ");
    Serial.println(frcCorrection);
  }

  error = scd4x.startPeriodicMeasurement();
  if (error) {
    Serial.print("Ошибка запуска измерений после FRC: ");
    Serial.println(error);
  } else {
    Serial.println(">>> Калибровка завершена, измерения возобновлены.");
  }
}

void setup() {
  Wire.begin(21, 22);  // SDA = GPIO21, SCL = GPIO22
  Serial.begin(115200);
  delay(300);

  // --- OLED ---
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println(F("Не удалось инициализировать OLED"));
    while (true);
  }
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("OLED ready!");
  display.clearDisplay();
  display.display();
  
  // --- CG-Anem ---
  if (cgAnem.init()) {
    cgAnemOK = true;
    Serial.println("CG-Anem detected and initialized");
  } else {
    cgAnemOK = false;
    Serial.println("CG-Anem NOT found, continue without it");
  }

  // --- SCD41 ---
  scd4x.begin(Wire, 0x62);
  uint16_t error = scd4x.setAutomaticSelfCalibrationEnabled(1);
  if (error) {
    Serial.println("Ошибка включения ASC");
  } else {
    Serial.println("ASC включена");
  }
  
  scd4x.stopPeriodicMeasurement();
  error = scd4x.startPeriodicMeasurement();
  if (error) {
    Serial.print("Ошибка запуска SCD41, код ошибки: ");
    Serial.println(error);
  } else {
    Serial.println("SCD41: измерения запущены");
  }
}

void loop() {
  // --- Проверка Serial для калибровки ---
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("CALIB")) {
      calibrateAt400();
    }
  }

  // --- Проверка готовности данных SCD41 ---
  bool dataReady = false;
  uint16_t error = scd4x.getDataReadyStatus(dataReady);
  if (error || !dataReady) return;

  uint16_t co2;
  float temperature, humidity;
  error = scd4x.readMeasurement(co2, temperature, humidity);
  if (error) {
    Serial.print("Ошибка чтения SCD41, код ошибки: ");
    Serial.println(error);
    return;
  }

  // --- CG-Anem ---
  float airSpeed = NAN;
  if (cgAnemOK && cgAnem.data_update()) {
    airSpeed = cgAnem.getAirflowRate();
  }

  // --- Serial вывод ---
  Serial.print(timeStamp());
  Serial.print(" | SCD41_T: "); Serial.print(temperature, 1);
  Serial.print(" C | Hum: "); Serial.print(humidity, 1);
  Serial.print(" % | CO2: "); Serial.print(co2); Serial.print(" ppm");
  if (cgAnemOK) {
    Serial.print(" | Air speed: "); Serial.print(airSpeed, 1);
  }
  Serial.println();

  // --- OLED вывод ---
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);

  display.setCursor(0, 0);
  display.print("Tmp: "); display.print(temperature, 1); display.println("C");

  display.setCursor(0, 20);
  display.print("Hum: "); display.print(humidity, 1); display.println("%");

  display.setCursor(0, 40);
  display.print("CO2: "); display.print(co2); display.println(" ppm");

  if (cgAnemOK) {
    display.setCursor(0, 60);
    display.print("v  : "); display.print(airSpeed, 1); display.println(" m/s");
  }

  display.display();

  delay(1000); // задержка между циклами
}

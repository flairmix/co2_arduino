#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SensirionI2cScd4x.h>
#include <Adafruit_BME280.h>

// --- Параметры дисплея ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C

// #define RED_PIN    26
// #define GREEN_PIN  27
// #define BLUE_PIN   25

int counter = 0;


Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
SensirionI2cScd4x scd4x;
// Adafruit_BME280 bme;

void setup() {
  Wire.begin(21, 22);  // SDA = GPIO21, SCL = GPIO22 (проверь свою плату!)
  Serial.begin(115200);
  delay(300);

  // --- Инициализация OLED ---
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


  // --- Инициализация датчика SCD41 ---
  scd4x.begin(Wire, 0x62);  // Адрес SCD41 по умолчанию 0x62

  uint16_t error;
  char errorMessage[256];

  scd4x.stopPeriodicMeasurement();  // на всякий случай перед стартом
  error = scd4x.startPeriodicMeasurement();
  if (error) {
    Serial.print("Ошибка запуска SCD41, код ошибки: ");
    Serial.println(error);
  } else {
    Serial.println("SCD41: измерения запущены");
  }
  
//   if (!bme.begin(0x76)) {  // или 0x77 — зависит от модуля!
//   Serial.println("Не удалось найти BME280!");
//   } else {
//   Serial.println("BME280 найден.");
//   }
//   pinMode(RED_PIN, OUTPUT);
//   pinMode(GREEN_PIN, OUTPUT);
//   pinMode(BLUE_PIN, OUTPUT);
}

// void setColor(bool r, bool g, bool b) {
//   digitalWrite(RED_PIN,   r ? HIGH : LOW);
//   digitalWrite(GREEN_PIN, g ? HIGH : LOW);
//   digitalWrite(BLUE_PIN,  b ? HIGH : LOW);
// }
void loop() {
  delay(1000);

  bool dataReady = false;
  uint16_t error = scd4x.getDataReadyStatus(dataReady);
  if (error || !dataReady) {
    return;
  }

  uint16_t co2;
  float temperature;
  float humidity;

  error = scd4x.readMeasurement(co2, temperature, humidity);
  if (error) {
    Serial.print("Ошибка чтения, код ошибки: ");
    Serial.println(error);
    return;
  }
//   float bmeTemp = bme.readTemperature();
//   float bmeHum = bme.readHumidity();
//   float bmePres = bme.readPressure() / 100.0F;

//   Serial.print("BME280_: ");
//   Serial.print(bmeTemp);
//   Serial.print(" C | Hum: ");
//   Serial.print(bmeHum);
//   Serial.print(" % | Press: ");
//   Serial.print(bmePres);
//   Serial.println(" hPa");


//   // --- Вывод в Serial Monitor ---
//   Serial.print("SCD41_T: ");
//   Serial.print(temperature);
//   Serial.print(" C | Hum: ");
//   Serial.print(humidity);
//   Serial.print(" % | CO2: ");
//   Serial.print(co2);
//   Serial.println(" ppm ");

  // --- Вывод на OLED ---
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print("Tmp: ");
  display.print(temperature, 1);
  display.setTextSize(1);
  display.setCursor(120, 0);
  display.println("C");
  
  display.setTextSize(2);
  display.setCursor(0, 25);
  display.print("Hum: ");
  display.print(humidity, 1);
  display.setTextSize(1);
  display.setCursor(120, 25);
  display.println("%");

  display.setTextSize(2);
  display.setCursor(0, 50);
  display.print("CO2: ");
  display.print(co2);
  display.setTextSize(1);
  display.setCursor(100, 50);
  display.println(" ppm");

  
  display.display();

//   if (co2 > 1000) {
//     setColor(1, 0, 0); 
//   } else if (co2 <1000 and co2 >600){
//     setColor(1, 1, 0);
//   }
//   delay(300);  
//   setColor(0, 0, 0); 
}
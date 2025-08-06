#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SensirionI2cScd4x.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
//Made by Sandzhi-Garia Ochirov
const int R_LEG = 4;
const int Y_LEG = 5;
const int RIGHT_BUTTON = 3;

LiquidCrystal_I2C lcd(0x27, 16, 2);
SensirionI2cScd4x scd4x;
Adafruit_BME280 bme;

int mode = 0;
const int totalModes = 4;

unsigned long lastRightPress = 0;
const unsigned long debounceDelay = 300;

unsigned long lastReadTime = 0;
const unsigned long readInterval = 5000;

unsigned long lastRedBlink = 0;
unsigned long lastYellowBlink = 0;
unsigned long lastErrorTime = 0;
const unsigned long errorDisplayInterval = 10000;

bool redState = false;
bool yellowState = false;

uint16_t co2 = 0;
float temperature = 0;
float humidity = 0;
float pressure = 0;

byte barChar[8][8] = {
  {0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b11111},
  {0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b11111,0b11111},
  {0b00000,0b00000,0b00000,0b00000,0b00000,0b11111,0b11111,0b11111},
  {0b00000,0b00000,0b00000,0b00000,0b11111,0b11111,0b11111,0b11111},
  {0b00000,0b00000,0b00000,0b11111,0b11111,0b11111,0b11111,0b11111},
  {0b00000,0b00000,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
  {0b00000,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
  {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111}
};

const int maxBars = 16;
int co2HourGraph[maxBars] = {0};
int sampleBuffer[4] = {0};
int sampleIndex = 0;
unsigned long lastSampleTime = 0;
const unsigned long sampleInterval = 60000;

int co2DayGraph[maxBars] = {0};
unsigned long lastDailySample = 0;
const unsigned long dailySampleInterval = 90UL * 60 * 1000;

void setup() {
  pinMode(R_LEG, OUTPUT);
  pinMode(Y_LEG, OUTPUT);
  pinMode(RIGHT_BUTTON, INPUT_PULLUP);

  Serial.begin(115200);
  Wire.begin();
  delay(1000);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.print("Starting...");

  for (int i = 0; i < 8; i++) {
    lcd.createChar(i, barChar[i]);
  }

  if (!bme.begin(0x76)) { //checking if BME280 is working
    Serial.println("BME280 not found!");
    lcd.clear();
    lcd.print("BME280 error");
    while (true);
  }

  scd4x.begin(Wire, 0x62);
  delay(500);
  scd4x.stopPeriodicMeasurement();
  delay(500);
  uint16_t error = scd4x.startPeriodicMeasurement();
  if (error) {
    Serial.print("SCD40 start error: ");//checking if SCD40 is working
    Serial.println(error);
    lcd.clear();
    lcd.print("SCD40 error:");
    lcd.setCursor(0, 1);
    lcd.print(error);
    while (true);
  }

  delay(2000);
  error = scd4x.readMeasurement(co2, temperature, humidity);
  pressure = bme.readPressure() / 1000.0;

  lcd.clear();
}

void loop() {
  unsigned long currentMillis = millis();

  static bool rightPrev = HIGH;
  static bool needDisplayUpdate = true;
  int rainChance = getRainChance(pressure, humidity);

  bool rightNow = digitalRead(RIGHT_BUTTON);

  if (rightNow == LOW && rightPrev == HIGH && currentMillis - lastRightPress > debounceDelay) {
    lastRightPress = currentMillis;
    mode = (mode + 1) % totalModes;
    needDisplayUpdate = true;
  }
  rightPrev = rightNow;

  if (currentMillis - lastReadTime >= readInterval) {
    lastReadTime = currentMillis;
    uint16_t error = scd4x.readMeasurement(co2, temperature, humidity);
    pressure = bme.readPressure() / 1000.0;

    if ((error || co2 == 0) && mode == 0) {
      if (currentMillis - lastErrorTime >= errorDisplayInterval) {
        lastErrorTime = currentMillis;
      }
      co2 = readCO2();
    }
    needDisplayUpdate = true;
  }

  if (currentMillis - lastSampleTime >= sampleInterval) {
    lastSampleTime = currentMillis;

    int co2Sample = co2;
    if (co2Sample == 0) co2Sample = readCO2();

    sampleBuffer[sampleIndex++] = co2Sample;

    if (sampleIndex >= 4) {
      int avg = average(sampleBuffer, 4);
      updateHourGraph(avg);
      sampleIndex = 0;
    }
  }

  if (currentMillis - lastDailySample >= dailySampleInterval) {
    lastDailySample = currentMillis;
    int co2Sample = co2;
    if (co2Sample == 0) co2Sample = readCO2();
    updateDayGraph(co2Sample);
  }

  if (needDisplayUpdate) {
    needDisplayUpdate = false;

    if (mode != 2 && mode != 3) {
      lcd.setCursor(0, 0);
      lcd.print("                ");
      lcd.setCursor(0, 1);
      lcd.print("                ");
    }

    if (mode == 0) {
      lcd.setCursor(0, 0);
      lcd.print("CO2:");
      lcd.print(co2);
      lcd.print("ppm");

      lcd.setCursor(0, 1);
      lcd.print("T:");
      lcd.print((int)temperature);
      lcd.print((char)223);
      lcd.print("C  H:");
      lcd.print((int)humidity);
      lcd.print("%");

    } else if (mode == 1) {
      lcd.setCursor(0, 0);
      lcd.print("P:");
      lcd.print(pressure, 1);
      lcd.print("kPa     ");

      lcd.setCursor(0, 1);
      lcd.print("Rain:");
      lcd.print(rainChance);
      lcd.print("%    ");

    } else if (mode == 2) {
      lcd.setCursor(0, 0);
      lcd.print("                ");  
      lcd.setCursor(0, 0);
      lcd.print("CO2/h graph:");
      lcd.print(getHourAverage());
      drawHourGraph();

    } else if (mode == 3) {
      lcd.setCursor(0, 0);
      lcd.print("                ");  
      lcd.setCursor(0, 0);
      lcd.print("CO2/day graph:");
      lcd.print(getDayAverage());
      drawDayGraph();
    }
  }

  if (co2 >= 1500 && co2 < 2500) {
    if (currentMillis - lastRedBlink >= 1000) {
      lastRedBlink = currentMillis;
      redState = !redState;
      digitalWrite(R_LEG, redState ? HIGH : LOW);
    }
  } else if (co2 >= 2500) {
    if (currentMillis - lastRedBlink >= 100) {
      lastRedBlink = currentMillis;
      redState = !redState;
      digitalWrite(R_LEG, redState ? HIGH : LOW);
    }
  } else {
    digitalWrite(R_LEG, LOW);
    redState = false;
  }

  if (co2 > 900 && co2 < 1500) {
    if (currentMillis - lastYellowBlink >= 1000) {
      lastYellowBlink = currentMillis;
      yellowState = !yellowState;
      digitalWrite(Y_LEG, yellowState ? HIGH : LOW);
    }
  } else {
    digitalWrite(Y_LEG, LOW);
    yellowState = false;
  }
}

int readCO2() {
  return 0;
}

int average(int* data, int size) {
  long sum = 0;
  for (int i = 0; i < size; i++) sum += data[i];
  return sum / size;
}

void updateHourGraph(int value) {
  for (int i = 0; i < maxBars - 1; i++) {
    co2HourGraph[i] = co2HourGraph[i + 1];
  }
  co2HourGraph[maxBars - 1] = value;
}

void drawHourGraph() {
  lcd.setCursor(0, 1);
  for (int i = 0; i < maxBars; i++) {
    int level = map(co2HourGraph[i], 150, 2500, 0, 7);
    level = constrain(level, 0, 7);
    lcd.write(level);
  }
}

void updateDayGraph(int value) {
  for (int i = 0; i < maxBars - 1; i++) {
    co2DayGraph[i] = co2DayGraph[i + 1];
  }
  co2DayGraph[maxBars - 1] = value;
}

void drawDayGraph() {
  lcd.setCursor(0, 1);
  for (int i = 0; i < maxBars; i++) {
    int level = map(co2DayGraph[i], 150, 2500, 0, 7);
    level = constrain(level, 0, 7);
    lcd.write(level);
  }
}

int getHourAverage() {
  long sum = 0;
  for (int i = 0; i < maxBars; i++) {
    sum += co2HourGraph[i];
  }
  return sum / maxBars;
}

int getDayAverage() {
  long sum = 0;
  for (int i = 0; i < maxBars; i++) {
    sum += co2DayGraph[i];
  }
  return sum / maxBars;
}

int getRainChance(float pressure, float humidity) {
  int chance = 0;
  if (humidity > 90) chance += 50;
  else if (humidity > 80) chance += 40;
  else if (humidity > 70) chance += 30;
  else if (humidity > 60) chance += 20;
  else chance += 10;

  if (pressure < 1000) chance += 40;
  else if (pressure < 1005) chance += 30;
  else if (pressure < 1010) chance += 20;
  else if (pressure < 1015) chance += 10;

  return constrain(chance, 0, 100);
}

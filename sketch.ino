#include <DHT.h>

#define DHTPIN 2
#define DHTTYPE DHT11

#define GAS A0
#define GAS_D A1

#define WHITE 7
#define BLUE1 6
#define BLUE2 5
#define BUZZER 8

DHT dht(DHTPIN, DHTTYPE);

int mild = 400;
int heavy = 700;

unsigned long lastRead = 0;
unsigned long lastBuzz = 0;
bool buzz = false;

void setup() {
  Serial.begin(9600);

  pinMode(WHITE, OUTPUT);
  pinMode(BLUE1, OUTPUT);
  pinMode(BLUE2, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(GAS_D, INPUT);

  digitalWrite(WHITE, HIGH);
  delay(3000);
  digitalWrite(WHITE, LOW);

  dht.begin();
}

void loop() {

  if (millis() - lastRead >= 1000) {
    lastRead = millis();

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    int gasValue = analogRead(GAS);
    bool gasDetected = digitalRead(GAS_D) == LOW;

    Serial.print("Temp: ");
    Serial.print(t);
    Serial.print(" C  Humidity: ");
    Serial.print(h);
    Serial.print("%  Gas: ");
    Serial.println(gasValue);

    bool heavyLeak = gasValue >= heavy || gasDetected;
    bool mildLeak = gasValue >= mild && !heavyLeak;

    digitalWrite(BLUE1, mildLeak);
    digitalWrite(BLUE2, heavyLeak);

    if (heavyLeak) {
      tone(BUZZER, 2000);
      buzz = true;
    }
    else if (!mildLeak) {
      noTone(BUZZER);
      buzz = false;
    }
  }

  int gasValue = analogRead(GAS);
  bool heavyLeak = gasValue >= heavy || digitalRead(GAS_D) == LOW;
  bool mildLeak = gasValue >= mild && !heavyLeak;

  if (mildLeak) {
    unsigned long timeGap;

    if (buzz)
      timeGap = 200;
    else
      timeGap = 800;

    if (millis() - lastBuzz >= timeGap) {
      lastBuzz = millis();
      buzz = !buzz;

      if (buzz)
        tone(BUZZER, 500);
      else
        noTone(BUZZER);
    }
  }
}

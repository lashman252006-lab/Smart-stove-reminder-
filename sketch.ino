#include <math.h>

#define NTC_PIN 34
#define BUZZER_PIN 27
#define RESET_BUTTON 17

const float SERIES_RESISTOR = 10000.0;
const float NOMINAL_RESISTANCE = 10000.0;
const float NOMINAL_TEMP = 25.0;
const float BETA = 3950.0;


const float STOVE_THRESHOLD = 50.0;      // Stove ON temperature
const unsigned long ALARM_DELAY = 1UL * 15UL * 1000UL; // 15 sec

bool stoveActive = false;
bool alarmTriggered = false;
bool buzzerMuted = false;

unsigned long stoveStartTime = 0;

float readTemperature()
{
  long adcSum = 0;

  for(int i=0;i<10;i++)
  {
    adcSum += analogRead(NTC_PIN);
    delay(5);
  }

  float adc = adcSum / 10.0;

  if(adc >= 4095) adc = 4094;
  if(adc <= 0) adc = 1;

  float resistance =
      SERIES_RESISTOR * adc / (4095.0 - adc);

  float steinhart;

  steinhart = resistance / NOMINAL_RESISTANCE;
  steinhart = log(steinhart);
  steinhart /= BETA;
  steinhart += 1.0 / (NOMINAL_TEMP + 273.15);
  steinhart = 1.0 / steinhart;
  steinhart -= 273.15;

  return steinhart;
}

void setup()
{
  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  analogReadResolution(12);
  pinMode(RESET_BUTTON, INPUT_PULLUP);

  Serial.println("SMART STOVE REMINDER");
}

void loop()
{
  float temp = readTemperature();
  // Reset button pressed
if(digitalRead(RESET_BUTTON) == LOW)
{
  buzzerMuted = true;
  alarmTriggered = false;

  digitalWrite(BUZZER_PIN, LOW);

  Serial.println("Alarm Reset By User");

  delay(300);
}

  Serial.print("Temperature: ");
  Serial.print(temp,1);
  Serial.println(" C");

  if(temp > STOVE_THRESHOLD)
  {
    if(!stoveActive)
    {
      stoveActive = true;
      stoveStartTime = millis();

      Serial.println(" --> Stove Detected");
    }

    unsigned long elapsed =
(millis() - stoveStartTime)/1000;

unsigned long remaining = 0;

if(elapsed < (ALARM_DELAY/1000))
{
  remaining =
  (ALARM_DELAY/1000) - elapsed;
}

Serial.print(" | Elapsed: ");
Serial.print(elapsed);

Serial.print(" sec | Remaining: ");
Serial.print(remaining);

Serial.println(" sec");

    if((millis() - stoveStartTime > ALARM_DELAY))
{
  if(!buzzerMuted)
  {
    alarmTriggered = true;
  }
}
  }
  else
  {
    if(stoveActive)
{
  Serial.println(" --> STOVE OFF");
}

stoveActive = false;
alarmTriggered = false;
buzzerMuted = false;

digitalWrite(BUZZER_PIN, LOW);
  }

  if(alarmTriggered)
  {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(500);
    digitalWrite(BUZZER_PIN, LOW);
    delay(500);

    Serial.println("***** REMINDER: CHECK STOVE *****");
  }

  delay(1000);
}
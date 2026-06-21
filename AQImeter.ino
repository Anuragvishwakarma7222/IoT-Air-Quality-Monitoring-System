#include <ESP8266WiFi.h>
#include <ThingSpeak.h>
#include <SoftwareSerial.h>
#include <DHT.h>
#include <SPI.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 8

#define DATA_PIN D7
#define CS_PIN D8
#define CLK_PIN D5

MD_Parola matrix = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

#define DHTPIN D4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define MQ135 A0

SoftwareSerial pmsSerial(D6, D5);

WiFiClient client;

const char* ssid = "Anurag's Galaxy F15 5G";
const char* password = "anurag7222";

unsigned long channelID = 000000;
const char* writeAPIKey = "jsdgdfusgfw";

float pm25 = 0;
float pm10 = 0;
float humidity;
float temperature;
int gasValue;
float AQI;



// ---------- WIFI CONNECT ----------

void connectWiFi()
{
  matrix.displayText("CONNECT WIFI", PA_CENTER, 50, 0, PA_PRINT, PA_NO_EFFECT);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    matrix.displayAnimate();
    delay(500);
    yield();
  }

  matrix.displayClear();
}



// ---------- STARTUP SCREEN ----------

void startupScreen()
{
  matrix.displayText("INITIALISING", PA_CENTER, 50, 0, PA_PRINT, PA_NO_EFFECT);

  unsigned long start = millis();

  while (millis() - start < 2000)
  {
    matrix.displayAnimate();
    yield();
  }

  matrix.displayClear();
}



// ---------- WELCOME FADE ----------

void welcomeScreen()
{
  unsigned long start = millis();

  int brightness = 0;
  bool increase = true;

  while (millis() - start < 4000)
  {
    matrix.displayText("WELCOME", PA_CENTER, 50, 0, PA_PRINT, PA_NO_EFFECT);
    matrix.displayAnimate();

    matrix.setIntensity(brightness);

    if(increase) brightness++;
    else brightness--;

    if(brightness >= 15) increase = false;
    if(brightness <= 0) increase = true;

    delay(120);
    yield();
  }

  matrix.setIntensity(4);
  matrix.displayClear();
}



// ---------- SENSOR WARMUP ----------

void sensorWarmup()
{
  for(int i=30;i>=0;i--)
  {
    String txt = "WARMUP ";
    txt += i;

    matrix.displayText(txt.c_str(), PA_CENTER, 50, 0, PA_PRINT, PA_NO_EFFECT);

    unsigned long t = millis();

    while(millis() - t < 1000)
    {
      matrix.displayAnimate();
      yield();
    }
  }

  matrix.displayClear();
}



// ---------- READ PMS SENSOR ----------

void readPMS()
{
  if (pmsSerial.available() >= 32)
  {
    if (pmsSerial.read() == 0x42)
    {
      pmsSerial.read();

      byte buffer[30];

      for(int i=0;i<30;i++)
        buffer[i] = pmsSerial.read();

      pm25 = buffer[11];
      pm10 = buffer[13];
    }
  }
}



// ---------- AQI CALCULATION ----------

float calculateAQI(float pm)
{
  if(pm <= 12) return map(pm,0,12,0,50);
  if(pm <= 35) return map(pm,12,35,50,100);
  if(pm <= 55) return map(pm,35,55,100,150);
  if(pm <= 150) return map(pm,55,150,150,200);
  if(pm <= 250) return map(pm,150,250,200,300);
  return 400;
}



// ---------- DISPLAY DATA ----------

void displayData()
{
  static bool newMessage = true;
  static char text[100];

  if(newMessage)
  {
    int temp = (int)temperature;
    int hum  = (int)humidity;
    int aqi  = (int)AQI;
    int pm   = (int)pm25;

    snprintf(text, sizeof(text),
             "AQI %d PM2.5 %d TEMP %dC HUM %d%%",
             aqi, pm, temp, hum);

    matrix.displayText(text, PA_LEFT, 40, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);

    newMessage = false;
  }

  if(matrix.displayAnimate())
    newMessage = true;
}



// ---------- SEND DATA TO THINGSPEAK ----------

void sendData()
{
  ThingSpeak.setField(1, pm25);
  ThingSpeak.setField(2, pm10);
  ThingSpeak.setField(3, temperature);
  ThingSpeak.setField(4, humidity);
  ThingSpeak.setField(5, gasValue);
  ThingSpeak.setField(6, AQI);

  ThingSpeak.writeFields(channelID, writeAPIKey);
}



// ---------- SETUP ----------

void setup()
{
  Serial.begin(9600);
  pmsSerial.begin(9600);

  dht.begin();

  matrix.begin();
  matrix.setIntensity(4);
  matrix.displayClear();

  startupScreen();
  welcomeScreen();

  connectWiFi();

  sensorWarmup();

  ThingSpeak.begin(client);
}



// ---------- LOOP ----------

void loop()
{
  static unsigned long lastUpdate = 0;

  if(millis() - lastUpdate > 20000)
  {
    lastUpdate = millis();

    readPMS();

    temperature = dht.readTemperature();
    humidity = dht.readHumidity();

    gasValue = analogRead(MQ135);

    AQI = calculateAQI(pm25);

    sendData();
  }

  displayData();

  yield();
}
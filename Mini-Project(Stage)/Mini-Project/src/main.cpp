#include <WiFi.h>
#include "Time.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <driver/i2s.h>
#include <driver/dac.h>

#define TFT_CS 4
#define TFT_DC 2
#define TFT_RST 5
#define TOUCH_BUTTON_0 16
#define TOUCH_BUTTON_1 13
#define TOUCH_BUTTON_2 14
#define TOUCH_BUTTON_3 21
#define BUZZER_PIN 22
#define I2S_WS 33
#define I2S_SD 35
#define I2S_SCK 32
#define SAMPLE_RATE 32000

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

const char *ssid = "MINI_PROJECT";
const char *password = "MINI_PROJECT_PASSWORD";
const char *serverIP = "192.168.137.1";
const uint16_t micServerPort = 5001;
const uint16_t playbackServerPort = 5002;
const char *ntpServer = "pool.ntp.org";
int *previousButtonStates = new int[4]{0, 0, 0, 0};
int *currentButtonStates = new int[4]{0, 0, 0, 0};
const long gmtOffset_sec = 3600;
const int daylightOffset_sec = 0;
int pageIndex = 0;
float temp;
int humidity;
float wind;
float timerStartTime;
int seconds = 0;
bool running = false;
unsigned long lastUpdate = 0;
HTTPClient http;
WiFiClient mic_client;
WiFiClient textClient;
const uint16_t USER_COLOR = ST77XX_YELLOW;
const uint16_t AI_COLOR = ST77XX_CYAN;
int cursorY = 0;
const int lineHeight = 16;
String buffer = "";
bool aiMode = false;

void typeChar(char c, uint16_t color);
void newLine();
void typeText(String text, uint16_t color);
void handleStream();
void playTone(int freq, int duration);
void displayTimeInfo();
void displayWeatherInfo();
void displayTimerPage();
void start_listening();
void listen();
void stop_listening();
void setup()
{
  Serial.begin(115200);
  const i2s_config_t i2s_config = {
      .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
      .sample_rate = SAMPLE_RATE,
      .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
      .channel_format = I2S_CHANNEL_FMT_ONLY_RIGHT,
      .communication_format = I2S_COMM_FORMAT_I2S,
      .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
      .dma_buf_count = 8,
      .dma_buf_len = 1024,
      .use_apll = true,
      .tx_desc_auto_clear = false,
      .fixed_mclk = 0};

  i2s_pin_config_t pin_config = {
      .bck_io_num = I2S_SCK,
      .ws_io_num = I2S_WS,
      .data_out_num = I2S_PIN_NO_CHANGE,
      .data_in_num = I2S_SD};

  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("Connected to WiFi");

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  SPI.begin(18, 19, 23, TFT_CS);

  tft.initR(INITR_BLACKTAB);
  tft.fillScreen(ST77XX_BLACK);

  
  playTone(1000, 200);
  delay(50);
  playTone(1500, 200);
  delay(50);
  playTone(2000, 300);

  String url =
      "https://api.open-meteo.com/v1/forecast"
      "?latitude=36.59"
      "&longitude=2.45"
      "&current=temperature_2m,relative_humidity_2m,wind_speed_10m";

  http.begin(url);

  int httpCode = http.GET();

  if (httpCode == 200)
  {
    String payload = http.getString();

    DynamicJsonDocument doc(4096);
    deserializeJson(doc, payload);

    temp = doc["current"]["temperature_2m"];
    humidity = doc["current"]["relative_humidity_2m"];
    wind = doc["current"]["wind_speed_10m"];
  }
  else
  {
    tft.printf("HTTP Error: %d\n", httpCode);
  }
}
void loop()
{
  currentButtonStates[0] = digitalRead(TOUCH_BUTTON_0);
  currentButtonStates[1] = digitalRead(TOUCH_BUTTON_1);
  currentButtonStates[2] = digitalRead(TOUCH_BUTTON_2);
  currentButtonStates[3] = digitalRead(TOUCH_BUTTON_3);
  for (int i = 0; i < 4; i++)
  {
    if (previousButtonStates[i] == 0 && currentButtonStates[i] == 1)
    {
      playTone(100, 50);
      if (i == 0 && pageIndex < 3)
      {
        pageIndex++;
        seconds = 0;
        running = false;
      }
      else if (i == 3 && pageIndex > 0)
      {
        pageIndex--;
        seconds = 0;
        running = false;
      }
      else if (i == 1 && pageIndex == 2)
      {
        running = !running;
      }
      else if (i == 2 && pageIndex == 2)
      {
        running = false;
        seconds = 0;
      }
      else if (pageIndex == 3 && i == 1)
      {
        start_listening();
        tft.fillScreen(ST77XX_BLACK);
        tft.setTextSize(2);
        tft.setTextColor(ST77XX_YELLOW);
        tft.setCursor(10, 20);
        tft.println("AI Assistant");
        tft.setTextColor(ST77XX_CYAN);
        tft.setCursor(10, 50);
        tft.println("Listening...");
      }
    }
    else if (previousButtonStates[i] == 1 && currentButtonStates[i] == 0)
    {
      if (pageIndex == 3 && i == 1)
      {
        stop_listening();
        tft.fillScreen(ST77XX_BLACK);
        tft.setTextSize(2);
        tft.setTextColor(ST77XX_YELLOW);
        tft.setCursor(10, 20);
        tft.println("AI Assistant");
        tft.setTextColor(ST77XX_CYAN);
        tft.setCursor(10, 50);
        tft.println("...");
      }
    }
    else if (currentButtonStates[i] == 1)
    {
      if (pageIndex == 3)
        listen();
    }
    previousButtonStates[i] = currentButtonStates[i];
  }
  switch (pageIndex)
  {
  case 0:
    displayTimeInfo();
    delay(200);
    break;
  case 1:
    displayWeatherInfo();
    delay(200);
    break;
  case 2:
    displayTimerPage();
    delay(200);
    break;
   case 3:
    if(currentButtonStates[1] == 0 && currentButtonStates[2] == 0)
    {
      tft.fillScreen(ST77XX_BLACK);
        tft.setTextSize(2);
        tft.setTextColor(ST77XX_YELLOW);
        tft.setCursor(10, 20);
        tft.println("AI Assistant");
        tft.setTextColor(ST77XX_CYAN);
        tft.setCursor(10, 50);
        tft.println("...");
        delay(200);
    }
    break;
  default:
    break;
  }
}
void playTone(int freq, int duration)
{
  ledcSetup(0, 1000, 8);
  ledcAttachPin(BUZZER_PIN, 0);
  ledcWriteTone(0, 1000);
  delay(200);
  ledcWriteTone(0, 0);
}
void displayTimeInfo()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    Serial.println("Failed to obtain time");
    return;
  }
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.println(&timeinfo, "%A ");
  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(1);
  tft.setCursor(10, 60);
  tft.println(&timeinfo, "%B %d %Y");
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(10, 100);
  tft.println(&timeinfo, "%H:%M:%S");
}

void displayWeatherInfo()
{

  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.println("Weather");
  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(1);
  tft.print("Temp: ");
  tft.print(temp);
  tft.println(" C");

  tft.print("Humidity: ");
  tft.print(humidity);
  tft.println(" %");

  tft.print("Wind: ");
  tft.print(wind);
  tft.println(" km/h");

  http.end();
}
void displayTimerPage()
{
  tft.fillScreen(ST77XX_BLACK);
  if (running && millis() - lastUpdate >= 1000)
  {
    lastUpdate = millis();
    seconds++;
  }
  int mins = seconds / 60;
  int secs = seconds % 60;
  char buf[6];
  sprintf(buf, "%02d:%02d", mins, secs);

  tft.setTextSize(3);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(10, 70);
  tft.print(buf);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.println("Timer");
}

void start_listening()
{
  while (!mic_client.connect(serverIP, micServerPort))
  {
    delay(1000);
    Serial.println("Retrying server connection...");
  }
  Serial.println("Connected to server!");
}
void listen()
{
  size_t bytesRead;
  int32_t i2sBuffer[256];

  i2s_read(I2S_NUM_0, (void *)i2sBuffer, sizeof(i2sBuffer), &bytesRead, portMAX_DELAY);

  int16_t samples16[256];
  int samplesCount = bytesRead / 4;

  for (int i = 0; i < samplesCount; i++)
  {
    samples16[i] = (int16_t)(i2sBuffer[i] >> 14);
  }
  mic_client.write((uint8_t *)samples16, samplesCount * sizeof(int16_t));
}
void stop_listening()
{
  if (mic_client.connected())
  {
    mic_client.stop();
    Serial.println("Client disconnected");
  }
   while (!textClient.connect(serverIP, 5003)) {
    delay(500);
  }
  tft.fillScreen(ST77XX_BLACK);
  handleStream();
}
void typeChar(char c, uint16_t color) {

  tone(BUZZER_PIN, 2500, 5);
  tft.setTextSize(1);
  tft.setTextColor(color);
  tft.print(c);

  delay(120);
}
void newLine() {
  cursorY += lineHeight;

  if (cursorY > tft.height() - lineHeight) {
    tft.fillScreen(ST77XX_BLACK);
    cursorY = 0;
  }

  tft.setCursor(0, cursorY);
}
void handleStream()
{
    while(textClient.connected())
    {
        while(textClient.available())
        {
            char c = textClient.read();

            buffer += c;

            // USER START
            if(buffer.startsWith("U:"))
            {
                aiMode = false;
                tft.setCursor(0, 0);
                tft.setTextColor(USER_COLOR);

                buffer = "You: ";

                continue;
            }

            // AI START
            if(buffer.startsWith("A:"))
            {
                aiMode = true;

                newLine();
                newLine();

                tft.setTextColor(AI_COLOR);

                buffer = "AI Assistant: ";

                continue;
            }

            // END
            if(buffer.endsWith("<END>\n"))
            {
                textClient.stop();

                buffer = "";

                return;
            }

            // Print normal characters
            if(buffer.length() > 2)
            {
                char out = buffer[0];

                if(out == '\n')
                {
                    newLine();
                }
                else
                {
                    if(tft.getCursorX() > tft.width() - 12)
                    {
                        newLine();
                    }

                    typeChar(
                        out,
                        aiMode ? AI_COLOR : USER_COLOR
                    );
                }

                buffer.remove(0, 1);
            }
        }
    }
}

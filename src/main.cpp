/**
 * See README.md for details
 *
 * Modify Config.h for your Wifi and Hue setup
 */
#include <Arduino.h>
#include "Config.h"
#include "PinButton.h"
#include "HueClient.h"
#include "HueGroup.h"
#include <FastLED.h>

#include <WiFi.h>
#include <WiFiMulti.h>

#define USE_SERIAL Serial
#define NUM_LEDS 18
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB
CRGB leds[NUM_LEDS];

bool buttonHeld = false;
unsigned long scrollDelayCount = 0;
unsigned long ledDelayCount = 0;
int sceneIndex = 0;
bool longClick = false;
bool ledOn = false;
WiFiMulti wifiMulti;
PinButton button(BUTTON_PIN);

HueClient conn(HUE_IP, HUE_API_USERNAME);
HueGroup group(conn, HUE_GROUP);

void setup()
{
  USE_SERIAL.begin(115200);
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(50);

  // Connect to wifi

  for (uint8_t t = 4; t > 0; t--)
  {
    USE_SERIAL.printf("[SETUP] WAIT %d...\n", t);
    USE_SERIAL.flush();
  }
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.onEvent([](WiFiEvent_t e, WiFiEventInfo_t info) {
    USE_SERIAL.printf("WiFi disconnected, reason %d\n", info.wifi_sta_disconnected.reason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  wifiMulti.addAP(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (wifiMulti.run() != WL_CONNECTED && attempts < 5)
  {
    USE_SERIAL.printf("WiFi attempt %d failed, retrying...\n", attempts + 1);
    attempts++;
    delay(1000);
  }
  if (WiFi.status() != WL_CONNECTED)
  {
    USE_SERIAL.println("Unable to connect after 5 attempts");
  }
  else
  {
    USE_SERIAL.printf("Connected! IP: %s\n", WiFi.localIP().toString().c_str());
  }
}

void loop()
{
  static unsigned long lastWifiCheck = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiCheck > 5000) {
    lastWifiCheck = millis();
    USE_SERIAL.println("WiFi down, reconnecting");
    WiFi.reconnect();
  }

  button.update();
  if (button.isClick())
  {
    // The LED strip is longer than it needs to be, to avoid stress on the soldered bit
    fill_solid(leds + 4, NUM_LEDS - 4, CRGB::White);
    FastLED.show();
    ledOn = true;
  }

  if (button.isSingleClick())
  {
    group.toggle();
    USE_SERIAL.printf("Single click");
  }
  if (button.isDoubleClick())
  {
    USE_SERIAL.printf("Double click");
    if (sceneIndex >= (sizeof scenes / sizeof scenes[0]))
    {
      sceneIndex = 0;
    }

    group.setScene(scenes[sceneIndex]);

    sceneIndex++;
  }

  if (button.isLongClick())
  {
    USE_SERIAL.printf("Long click");
    scrollDelayCount = 0;
    group.scrollBrightnessStart();
    buttonHeld = true;
    longClick = true;
  }

  if (button.isReleased())
  {
    USE_SERIAL.printf("release");
    buttonHeld = false;
    if (longClick)
    {
      FastLED.clear();
      FastLED.show();
      ledOn = false;
      ledDelayCount = 0;
      longClick = false;
    }
  }

  if (buttonHeld)
  {
    scrollDelayCount++;
    if (scrollDelayCount > 200000)
    {
      group.scrollBrightnessTick();
      scrollDelayCount = 0;
    }
  }

  // Keeps LED on for a short amount of time if button is pressed, but not long pressed
  if (ledOn && !longClick)
  {
    ledDelayCount++;
    if (ledDelayCount > 1500000)
    {
      FastLED.clear();
      FastLED.show();
      ledOn = false;
      ledDelayCount = 0;
      longClick = false;
    }
  }
}

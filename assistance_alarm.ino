/*
 * WeMos D1 R2 & mini
 *
 * 1 button to set alarm state to 1 and 2.
 * 1 LED to indicate status of wifi and alarm level.
 * Publishes and subscribes to assistance/alarm topic.
 * LED blinks fast while WiFi is not found, LED turns off when WiFi is connected.
 * When button is pressed, publish alarm state to assistance/alarm and blink LED according to level.
 *
 * When button is pressed once, alarmlevel 1 is set
 * When button is pressed twice, alarmlevel 2 is set.
 * When button is pressed 3 times, alarmlevel 0 is set.
 * The time between consecutive button presses must be less than 750 ms to be counted as a sequence.
 *
 * Sending side.
 *
 * Receiving side.
 * Connected neopixels shows the alarm level as well.
  */

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_NeoPixel.h>

#define MQTT_SERVER     "192.168.x.x"               // mqtt server
#define MQTT_PORT       1883                        // mqtt port
#define MQTT_USER       ""                          // mqtt user
#define MQTT_PASS       ""                          // mqtt password
#define MQTT_TOPIC      "/home/assistance/alarm"

#define WIFI_SSID       ""                          // wifi ssid
#define WIFI_PASS       ""                          // wifi password

#define MODE_PIN D5
#define BUTTON_PIN D6
#define LED_PIN D7
#define NEO_PIN D8

#define LED_COUNT 16
#define UPDATE_DELAY 40

Adafruit_NeoPixel pixels = Adafruit_NeoPixel(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient, MQTT_SERVER, MQTT_PORT);
int connection_retries = 50;

unsigned long connection_timer = 0;
unsigned long button_timer = 0;
unsigned long button_timer_timeout = 0;
int button_count = 0;
int button_state = HIGH;
unsigned long led_timer = 0;
int led_state = LOW;
unsigned long chase_timer = 0;
int chase_led = 0;
int pulse_color = 16;
int pulse_change = 8;
int chase_count = 0;
int alarm_state = -1;
String MQTT_CLIENT;
bool sending_mode;

void callback(const MQTT::Publish& pub) {
  Serial.print("MQTT message received: ");Serial.println(pub.payload_string());
  if (pub.payload_string() == "1") {
    alarm_state = 1;
  } else if (pub.payload_string() == "2") {
    alarm_state = 2;
  } else {
    alarm_state = 0;
  }
  chase_count = alarm_state ? 0 : 4;
}

void setup() {
  // Init button and button LED pins and turn LED off.
  pinMode(MODE_PIN, INPUT_PULLUP);
  if (digitalRead(MODE_PIN)) {
    MQTT_CLIENT = WiFi.macAddress() + " assistance_sending_unit";
    sending_mode = true;
  } else {
    MQTT_CLIENT = WiFi.macAddress() + " assistance_receiving_unit";
    sending_mode = false;
  }
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.begin(115200);
  Serial.println("");
  Serial.println(MQTT_CLIENT);

  // This initializes the NeoPixel library.
  pixels.begin();
  for(int led = 0; led < LED_COUNT; led++) {
    setChaseLED(led, 0, 0, 0);
  }

  mqttClient.set_callback(callback);

  WiFi.mode(WIFI_STA);
  WiFi.hostname(MQTT_CLIENT);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while ((WiFi.status() != WL_CONNECTED) && connection_retries--) {
    digitalWrite(LED_PIN, HIGH);
    delay(250);
    digitalWrite(LED_PIN, LOW);
    delay(250);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected - IP: ");Serial.println(WiFi.localIP());
    delay(500);
    while (!mqttClient.connect(MQTT::Connect(MQTT_CLIENT).set_keepalive(90).set_auth(MQTT_USER, MQTT_PASS)) && connection_retries--) {
      delay(1000);
    }
    if(mqttClient.connected()) {
      mqttClient.subscribe(MQTT_TOPIC);
      Serial.println("MQTT connected.");
      for(int i=0; i<10; i++)  {
        digitalWrite(LED_PIN, HIGH);
        delay(50);
        digitalWrite(LED_PIN, LOW);
        delay(50);
      }
    } else {
      Serial.print("Could not connect to MQTT server... restarting...");
      delay(1000);
      ESP.restart();
    }
  } else {
    Serial.print("Could not connect to WiFi... restarting...");
    delay(1000);
    ESP.restart();
  }
}

void loop() {
  mqttClient.loop();

  // Check if it is time to read the button
  if (millis() - button_timer >= 20 || millis() < button_timer) {
    button_timer = millis();
    // Read button state and check if it has changed.
    int _button_state = digitalRead(BUTTON_PIN);
    if (_button_state != button_state) {
      led_state = HIGH;
      button_state = _button_state;
      // If the button is pressed
      if (!button_state) {
        button_count++;
        button_timer_timeout = millis() + 750; // Set the time that the event should be sent.
        if (!button_timer_timeout) { // Handle the unlikely event that button_timer_timeout gets set to 0.
          button_timer_timeout = 1;
        }
      }
    }
  }

  // If the button has been pressed and it is time to handle that event.
  if (button_count && millis() >= button_timer_timeout) {
    // Act differently depending on sending mode.
    if (sending_mode) {
      if (button_count > 2) { // If button count is outside alarm state range, set alarm state to 0. Also handles alarm reset on 3 button presses.
        alarm_state = 0;
      } else {
        alarm_state = button_count;
      }
      chase_count = alarm_state ? 0 : 4; // chase_count = 4 if alarm_state is 0.
    } else {
      alarm_state = 0; // If the unit is not in sending mode, the button should set alarm state to 0.
      // Turn off NeoPixels now, not after MQTT publish as that sometimes pauses the pixel animation.
      for(int led = 0; led < LED_COUNT; led++) {
        setChaseLED(led, 0, 0, 0);
      }
    }
    led_state = LOW;
    mqttClient.publish(MQTT_TOPIC, String(alarm_state));

    button_count = 0;
    button_timer_timeout = 0;
  }

  if (alarm_state > 0) {
    if (millis() >= led_timer) {
      led_state = !led_state;
      led_timer = millis() + (alarm_state == 1 ? 700 : 250);
    }
    if (millis() >= chase_timer) {
      chase_timer = millis() + UPDATE_DELAY;
      if (sending_mode) {
        if (alarm_state == 1) {
          setColor(0, pulse_color, 0, 0);
        } else if (alarm_state == 2) {
          setColor(0, pulse_color, pulse_color, 0);
        }
        if (pulse_color == 248 or pulse_color == 0){
          pulse_change = -pulse_change;
        }
        pulse_color += pulse_change;
      } else {
        if (alarm_state == 1) {
          setChaseLED(chase_led, 255, 0, 0);
          setChaseLED((chase_led + LED_COUNT/2)%LED_COUNT, 255, 0, 0);
        } else if (alarm_state == 2) {
          setChaseLED(chase_led, 255, 0, 0);
          setChaseLED((chase_led + LED_COUNT/2)%LED_COUNT, 255, 150, 0);
        }
        chase_led = (chase_led+1) % LED_COUNT;
      }
    }
  } else if (alarm_state == 0) {
    if (millis() >= chase_timer) {
      chase_timer = millis() + UPDATE_DELAY * 1.5;
      if (sending_mode) {
        setColor(0, 0, pulse_color, 0);
        if (pulse_color == 248 or pulse_color == 0){
          pulse_change = -pulse_change;
          chase_count--;
        }
        pulse_color += pulse_change;
      } else {
        setChaseLED(chase_led, 0, 255, 0);
        setChaseLED((chase_led + LED_COUNT/2)%LED_COUNT, 0, 255, 0);
        chase_led++;
        if (chase_led == LED_COUNT) {
          chase_led = 0;
          chase_count--;
        }
      }
    }
    if (!chase_count) {
      alarm_state = -1;
      led_state = LOW;
      pulse_color = 16;
      pulse_change = 8;
      for(int led = 0; led < LED_COUNT; led++) {
        setChaseLED(led, 0, 0, 0);
      }
    }
  }

  digitalWrite(LED_PIN, led_state);

  if ((millis() > connection_timer + 60000) || (millis() < connection_timer)) {
    connection_timer = millis();
    if (WiFi.status() == WL_CONNECTED)  {
      Serial.println("Wifi ok");
      if (!mqttClient.connected()) {
        Serial.println("MQTT NOT ok!");
        ESP.restart();
      } else {
        Serial.println("MQTT ok!");
      }
    } else {
      Serial.println("Wifi NOT ok!");
      ESP.restart();
    }
  }
}

void setChaseLED(int led, int redValue, int greenValue, int blueValue) {
    setColor(led, redValue, greenValue, blueValue);
    if (led == 0) {
      setColor(LED_COUNT-1, redValue>>4, greenValue>>4, blueValue>>4);
      setColor(LED_COUNT-2, 0, 0, 0);
    } else if (led == 1) {
      setColor((led-1), redValue>>4, greenValue>>4, blueValue>>4);
      setColor(LED_COUNT-1, 0, 0, 0);
    } else {
      setColor((led-1), redValue>>4, greenValue>>4, blueValue>>4);
      setColor((led-2), 0, 0, 0);
    }
}

void setColor(int led, int redValue, int greenValue, int blueValue) {
  pixels.setPixelColor(led, pixels.Color(redValue, greenValue, blueValue));
  pixels.show();
}

/*************************************************************
  Blynk IoT Dashboard for STM32 Energy Meter
  
  Hardware connections:
  - ESP8266 RX (GPIO3)  <---> STM32 PA9  (TX)
  - ESP8266 TX (GPIO1)  <---> STM32 PA10 (RX)
  - ESP8266 GND         <---> STM32 GND
  
  Blynk Virtual Pins Setup:
  - V0 : Voltage (Datastream: Double)
  - V1 : Current (Datastream: Double)
  - V2 : Power (Datastream: Double)
  - V3 : Energy kWh (Datastream: Double)
  - V4 : Relay Control (Datastream: Integer, 0-1, Switch mode)
  - V5 : Reset Energy (Datastream: Integer, 0-1, Push mode)
 *************************************************************/

/* Fill-in information from your Blynk Template here */
#define BLYNK_TEMPLATE_ID           "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME         "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN            "YOUR_TOKEN"
#define WIFI_SSID                   "YOUR_WIFI"
#define WIFI_PASSWORD               "YOUR_PASSWORD"

/* Comment this out to disable prints and save space */
// #define BLYNK_PRINT Serial1  // Removed so we don't interfere with STM32 UART

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

// Hardware Pin Definitions
#define RELAY_PIN 5 // D1 on NodeMCU is usually GPIO5. If using ESP-01, use 0.

// Blynk Provisioning
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = WIFI_SSID;
char pass[] = WIFI_PASSWORD;

// Timer for regular Blynk updates
BlynkTimer timer;

// Buffer for incoming STM32 UART frames
const byte MAX_FRAME_LEN = 128;
char rxBuffer[MAX_FRAME_LEN];
byte rxIndex = 0;

// Variables to hold the latest parsed data
float v_rms = 0.0;
float i_rms = 0.0;
float p_real = 0.0;
float energy_kwh = 0.0;

// This function pushes the data to the Blynk Cloud every 1 second
// NOTE: We MUST use a timer. If we push every time the STM32 sends a frame (10 times a second),
// Blynk will instantly block the ESP8266 for "Flood Error".
void pushDataToBlynk()
{
  Blynk.virtualWrite(V0, v_rms);
  Blynk.virtualWrite(V1, i_rms);
  Blynk.virtualWrite(V2, p_real);
  Blynk.virtualWrite(V3, energy_kwh);
}

// BLYNK_WRITE triggers when the user flips the Relay switch on the app
BLYNK_WRITE(V4) {
  int relayState = param.asInt();
  
  // Drive the relay GPIO directly (Assuming Active-Low relay module)
  if (relayState == 1) {
    digitalWrite(RELAY_PIN, LOW); // Energize relay (Load ON)
    Serial.print("RLY,ON\n");     // Inform STM32
  } else {
    digitalWrite(RELAY_PIN, HIGH); // De-energize relay (Load OFF)
    Serial.print("RLY,OFF\n");     // Inform STM32
  }
}

// BLYNK_WRITE triggers when the user pushes the Reset Energy button on the app
BLYNK_WRITE(V5) {
  int buttonState = param.asInt();
  if (buttonState == 1) {
    Serial.print("RST,E\n");     // Inform STM32 to reset energy
  }
}

void parseAndPublishFrame(char* frame) {
  // Ensure it is a Telemetry (T) frame
  if (frame[0] != 'T' || frame[1] != ',') return;

  char* token = strtok(frame + 2, ",");
  
  while (token != NULL) {
    if (strncmp(token, "V=", 2) == 0) {
      v_rms = atof(token + 2);
    } 
    else if (strncmp(token, "I=", 2) == 0) {
      i_rms = atof(token + 2);
    } 
    else if (strncmp(token, "P=", 2) == 0) {
      p_real = atof(token + 2);
    }
    else if (strncmp(token, "E=", 2) == 0) {
      energy_kwh = atof(token + 2);
    }
    token = strtok(NULL, ",");
  }
}

// Non-blocking UART reader and parser
void pollStm32Telemetry() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    
    if (c == '\n') {
      rxBuffer[rxIndex] = '\0'; // Terminate string
      parseAndPublishFrame(rxBuffer);
      rxIndex = 0; // Reset buffer for next frame
    } 
    else if (rxIndex < MAX_FRAME_LEN - 1) {
      rxBuffer[rxIndex++] = c;
    }
  }
}

void setup() {
  // Initialize Relay Pin
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // Default to OFF (Active-Low)

  // Initialize the main Serial port for STM32 communication
  // Must match the STM32 baud rate!
  Serial.begin(115200);

  // Initialize Blynk
  Blynk.begin(auth, ssid, pass);

  // Setup a timer to push data to Blynk every 1000ms
  timer.setInterval(1000L, pushDataToBlynk);
}

void loop() {
  Blynk.run();
  timer.run(); // VERY IMPORTANT: Runs the pushDataToBlynk function every 1 second
  pollStm32Telemetry();
}

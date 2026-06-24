#include <Arduino.h>
#include <WiFi.h>

// WiFi credentials
const char* ssid = "NETGEAR";
const char* password = "69777098982400183";

// LED pin
const int ledPin = 2;

// Web server
WiFiServer server(80);

void setup() {
    Serial.begin(115200);
    pinMode(ledPin, OUTPUT);

    // Connect to WiFi
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.print(".");
        digitalWrite(ledPin, !digitalRead(ledPin)); // Blink LED while connecting
    }

    Serial.println("");
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    server.begin();
    digitalWrite(ledPin, HIGH); // Turn LED on when connected
}

void loop() {
    // Handle web server requests
    WiFiClient client = server.available();

    if (client) {
        Serial.println("New client connected");
        String currentLine = "";

        while (client.connected()) {
            if (client.available()) {
                char c = client.read();
                Serial.write(c);

                if (c == '\n') {
                    if (currentLine.length() == 0) {
                        // HTTP headers
                        client.println("HTTP/1.1 200 OK");
                        client.println("Content-type:text/html");
                        client.println("Connection: close");
                        client.println();

                        // HTML content
                        client.println("<!DOCTYPE html><html>");
                        client.println("<head><title>ESP32 Test</title></head>");
                        client.println("<body><h1>ESP32 WiFi Test</h1>");
                        client.println("<p>IP Address: " + WiFi.localIP().toString() + "</p>");
                        client.println("<p><a href=\"/led/on\">Turn LED ON</a></p>");
                        client.println("<p><a href=\"/led/off\">Turn LED OFF</a></p>");
                        client.println("</body></html>");

                        break;
                    } else {
                        currentLine = "";
                    }
                } else if (c != '\r') {
                    currentLine += c;
                }

                // Handle LED control
                if (currentLine.endsWith("GET /led/on")) {
                    digitalWrite(ledPin, HIGH);
                }
                if (currentLine.endsWith("GET /led/off")) {
                    digitalWrite(ledPin, LOW);
                }
            }
        }

        client.stop();
        Serial.println("Client disconnected");
    }

    // Blink LED every 2 seconds
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 2000) {
        digitalWrite(ledPin, !digitalRead(ledPin));
        lastBlink = millis();
    }
}

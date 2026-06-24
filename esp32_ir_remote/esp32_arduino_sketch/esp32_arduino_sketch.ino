#include <WiFi.h>
#include <WebServer.h>

// WiFi credentials
const char* ssid = "NETGEAR";
const char* password = "69777098982400183";

// LED pin
const int ledPin = 2;

// Web server
WebServer server(80);

// IR pins (θα τα χρησιμοποιήσουμε αργότερα)
const int irReceiverPin = 3;  // GPIO3
const int irTransmitterPin = 4; // GPIO4

void setup() {
    Serial.begin(115200);
    pinMode(ledPin, OUTPUT);
    pinMode(irReceiverPin, INPUT);
    pinMode(irTransmitterPin, OUTPUT);

    // Connect to WiFi
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(1000);
        Serial.print(".");
        digitalWrite(ledPin, !digitalRead(ledPin)); // Blink LED while connecting
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("");
        Serial.println("WiFi connected!");
        Serial.print("IP address: ");
        Serial.println(WiFi.localIP());

        // Setup web server routes
        server.on("/", handleRoot);
        server.on("/led/on", handleLedOn);
        server.on("/led/off", handleLedOff);
        server.on("/status", handleStatus);

        server.begin();
        Serial.println("Web server started");

        digitalWrite(ledPin, HIGH); // Turn LED on when connected
    } else {
        Serial.println("Failed to connect to WiFi!");
        // Continue without WiFi for testing
    }
}

void loop() {
    server.handleClient();

    // Blink LED every 2 seconds if connected
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 2000 && WiFi.status() == WL_CONNECTED) {
        digitalWrite(ledPin, !digitalRead(ledPin));
        lastBlink = millis();
    }
}

void handleRoot() {
    String html = "<!DOCTYPE html><html>";
    html += "<head><title>ESP32 IR Remote</title></head>";
    html += "<body><h1>ESP32 IR Remote Control</h1>";
    html += "<p>IP Address: " + WiFi.localIP().toString() + "</p>";
    html += "<p>WiFi Status: " + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected") + "</p>";
    html += "<p><a href=\"/led/on\">Turn LED ON</a></p>";
    html += "<p><a href=\"/led/off\">Turn LED OFF</a></p>";
    html += "<p><a href=\"/status\">Status</a></p>";
    html += "</body></html>";

    server.send(200, "text/html", html);
}

void handleLedOn() {
    digitalWrite(ledPin, HIGH);
    server.send(200, "text/plain", "LED turned ON");
}

void handleLedOff() {
    digitalWrite(ledPin, LOW);
    server.send(200, "text/plain", "LED turned OFF");
}

void handleStatus() {
    String status = "{";
    status += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
    status += "\"wifi\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + ",";
    status += "\"led\":" + String(digitalRead(ledPin)) + ",";
    status += "\"uptime\":" + String(millis() / 1000);
    status += "}";

    server.send(200, "application/json", status);
}

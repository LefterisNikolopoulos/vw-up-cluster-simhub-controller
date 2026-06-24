# ESP32 IR Remote - Arduino IDE Version

Αυτή είναι μια απλούστερη έκδοση που μπορείς να μεταφέρεις με το Arduino IDE.

## Βήματα:

1. **Άνοιξε το Arduino IDE**

2. **Εγκατέστησε το ESP32 Board:**
   - Πήγαινε σε File → Preferences
   - Στο "Additional Boards Manager URLs" πρόσθεσε:
     ```
     https://dl.espressif.com/dl/package_esp32_index.json
     ```
   - Tools → Board → Boards Manager
   - Αναζήτησε "ESP32" και εγκατέστησε το "esp32 by Espressif Systems"

3. **Επίλεξε το Board:**
   - Tools → Board → ESP32 Arduino → ESP32 Dev Module

4. **Ρύθμισε τις Ports:**
   - Tools → Port → Επίλεξε την θύρα όπου είναι συνδεδεμένο το FT232RL

5. **Άνοιξε το Sketch:**
   - Άνοιξε το αρχείο `esp32_arduino_sketch/esp32_arduino_sketch.ino`

6. **Μεταφόρτωση:**
   - Πατήστε το κουμπί Upload (δεξί βέλος)

## Τι κάνει αυτό το sketch:

- Συνδέεται στο WiFi "NETGEAR"
- Αναβοσβήνει το LED στο GPIO2
- Εκθέτει ένα web server στην θύρα 80
- Μπορείς να ελέγξεις το LED μέσω web interface

## Δοκιμή:

Μετά την επιτυχή μεταφόρτωση:
1. Άνοιξε ένα browser
2. Πήγαινε στην IP που θα δειχνει στο Serial Monitor (π.χ. 192.168.1.xxx)
3. Θα δεις ένα web interface για έλεγχο του LED

## Επόμενα βήματα για IR:

Όταν αυτό δουλέψει, μπορούμε να προσθέσουμε:
- IR Receiver library (π.χ. IRremoteESP8266)
- IR Transmitter functionality
- Έλεγχο των Edifier ηχείων

## Αντιμετώπιση προβλημάτων:

- **Δεν συνδέεται στο WiFi:** Έλεγξε τα credentials
- **Δεν βρίσκει το board:** Έλεγξε ότι είναι επιλεγμένο το ESP32 Dev Module
- **Upload error:** Έλεγξε ότι το FT232RL είναι σωστά συνδεδεμένο και ότι η θύρα είναι σωστή

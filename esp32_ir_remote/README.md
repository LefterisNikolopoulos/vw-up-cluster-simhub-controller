# ESP32 IR Remote Control για Edifier Ηχεία

Αυτό το project περιλαμβάνει ένα ESP32 με υπέρυθρη λειτουργικότητα για τον έλεγχο ηχείων Edifier μέσω WiFi.

## Απαιτούμενα Υλικά

- ESP32 Dev Board
- FT232RL USB to Serial Converter (για προγραμματισμό)
- IR LED για εκπομπή (συνδεδεμένο στο GPIO4)
- IR Receiver module (συνδεδεμένο στο GPIO3)
- Καλώδια σύνδεσης

## Σύνδεση Υλικού

### IR Receiver (TSOP4838 ή παρόμοιο)
- VCC → 3.3V ή 5V (ανάλογα με το module)
- GND → GND
- OUT → GPIO3 του ESP32

### IR LED για εκπομπή
- Ανόδου (+) → GPIO4 μέσω αντίστασης 100Ω
- Κάθοδος (-) → GND

### FT232RL για προγραμματισμό
- TX → RX του ESP32 (GPIO3)
- RX → TX του ESP32 (GPIO1)
- GND → GND
- 3.3V → 3.3V του ESP32

## Εγκατάσταση ESPHome

1. Εγκαταστήστε το ESPHome:
```bash
pip install esphome
```

2. Επεξεργαστείτε το αρχείο `secrets.yaml` και εισάγετε τα στοιχεία του WiFi σας:
```yaml
wifi_ssid: "Το όνομα του WiFi σας"
wifi_password: "Ο κωδικός του WiFi σας"
```

3. Δημιουργήστε ένα τυχαίο encryption key για το API:
```bash
openssl rand -base64 32
```
Και τοποθετήστε το στο `secrets.yaml`.

## Μεταφόρτωση Firmware

1. Συνδέστε το ESP32 στο FT232RL
2. Εκτελέστε:
```bash
cd esp32_ir_remote
esphome run esphome_ir_remote.yaml
```

## Χρήση με Home Assistant

Μετά την επιτυχή σύνδεση, το ESP32 θα εμφανιστεί στο Home Assistant με:

- **Binary Sensors** για λήψη IR εντολών από το τηλεκοντρόλ
- **Switches** για αποστολή IR εντολών στα ηχεία

### Διαθέσιμες Λειτουργίες:

1. **Edifier Power Toggle** - Ενεργοποίηση/Απενεργοποίηση
2. **Edifier Volume Up** - Αύξηση έντασης
3. **Edifier Volume Down** - Μείωση έντασης
4. **Edifier Mute** - Σίγαση
5. **Edifier AUX** - Εναλλαγή σε AUX είσοδο
6. **Edifier Bluetooth** - Εναλλαγή σε Bluetooth

## Δοκιμή

1. Ανοίξτε το Home Assistant
2. Μεταβείτε στο ESP32 device
3. Δοκιμάστε τα switches για αποστολή εντολών
4. Χρησιμοποιήστε το πραγματικό τηλεκοντρόλ των ηχείων για να δείτε αν οι binary sensors ανιχνεύουν τις εντολές

## Αντιμετώπιση Προβλημάτων

### Το ESP32 δεν συνδέεται στο WiFi
- Ελέγξτε τα στοιχεία WiFi στο `secrets.yaml`
- Βεβαιωθείτε ότι το ESP32 είναι κοντά στο router

### Δεν λειτουργεί η IR επικοινωνία
- Ελέγξτε τις συνδέσεις του IR LED και receiver
- Βεβαιωθείτε ότι τα pins είναι σωστά (GPIO3 για receiver, GPIO4 για transmitter)
- Δοκιμάστε να αλλάξετε pins αν υπάρχει σύγκρουση

### ESPHome δεν βρίσκει το device
- Βεβαιωθείτε ότι το FT232RL είναι σωστά συνδεδεμένο
- Δοκιμάστε διαφορετική θύρα COM

## Προσαρμογή για άλλα τηλεκοντρόλ

Για να προσθέσετε υποστήριξη για άλλα IR τηλεκοντρόλ:

1. Χρησιμοποιήστε το ESPHome dashboard για να καταγράψετε νέους κωδικούς
2. Προσθέστε νέους binary sensors και switches στο YAML
3. Μεταφορτώστε το νέο firmware

## Σύνδεση με το VW Cluster Project

Αυτό το ESP32 μπορεί να συνεργαστεί με το VW instrument cluster project μέσω MQTT ή Home Assistant για δημιουργία ενός ολοκληρωμένου συστήματος ελέγχου.

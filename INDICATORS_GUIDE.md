# Οδηγός Ενδείξεων (Flash/Warning Lights) - VW UP Cluster

## Σύνοψη
Όλες οι ενδείξεις (flash/warning lights) είναι τώρα ενεργοποιημένες στον κώδικα. Χρησιμοποιούνται τα σωστά CAN IDs για VW UP/PQ platform.

## Διαθέσιμες Ενδείξεις

### 1. Turn Signals (Φλας) - `IND_CAN_ID 0x470`
**Function:** `setTurnSignal(uint8_t ts)`
- `0` = Off
- `1` = Left
- `2` = Right  
- `3` = Both

**CAN Packet:** `0x470`, Byte 0, Bits 0-1

**Serial Command:** `t=1;` (left), `t=2;` (right), `t=0;` (off)

---

### 2. Battery Warning (Μπαταρία) - `IND_CAN_ID 0x470`
**Function:** `setBatInd(uint8_t st)`
- `0` = Off
- `1` = On (warning light)

**CAN Packet:** `0x470`, Byte 0, Bit 7

**Serial Command:** `BW=1;` (on), `BW=0;` (off)

---

### 3. Fog Light (Αντιαχλιακά) - `IND_CAN_ID 0x470`
**Function:** `setFogLight(uint8_t st)`
- `0` = Off
- `1` = On

**CAN Packet:** `0x470`, Byte 7, Bit 5

**Serial Command:** `f=1;` (on), `f=0;` (off)

---

### 4. High Beam (Φώτα μεγάλης) - `IND_CAN_ID 0x470`
**Function:** `setHighBeam(uint8_t st)`
- `0` = Off
- `1` = On

**CAN Packet:** `0x470`, Byte 7, Bit 6

**Serial Command:** `h=1;` (on), `h=0;` (off)

---

### 5. Tire Pressure Warning (TPMS) - `SPD_CAN_ID 0x5A0` ή `0x320`
**Function:** `setTirePressInd(uint8_t st)`
- `0` = Off
- `1` = On (warning light)

**CAN Packet:** `0x5A0` ή `0x320`, Byte 3, Bit 3

**Serial Command:** `TP=1;` (on), `TP=0;` (off)

---

### 6. EPC Warning - `FCS_CAN_ID 0x480`
**Function:** `setEpcInd(uint8_t st)`
- `0` = Off
- `1` = On (warning light)

**CAN Packet:** `0x480`, Byte 1, Bit 2

**Serial Command:** `EPC=1;` (on), `EPC=0;` (off)

---

### 7. DPF Warning - `FCS_CAN_ID 0x480`
**Function:** `setDpfInd(uint8_t st)`
- `0` = Off
- `1` = On (warning light)

**CAN Packet:** `0x480`, Byte 5, Bit 1

**Serial Command:** `DPF=1;` (on), `DPF=0;` (off)

---

### 8. Handbrake Warning - `FCS_CAN_ID 0x480`
**Function:** `setHandbrakeInd(uint8_t st)`
- `0` = Off
- `1` = On (warning light)

**CAN Packet:** `0x480`, Byte 5, Bit 0

**Serial Command:** `HB=1;` (on), `HB=0;` (off)

---

### 9. Seatbelt Warning - `ABG_CAN_ID 0x050`
**Function:** `setSeatbelt(uint8_t st)`
- `0` = Off
- `1` = On (warning light)

**CAN Packet:** `0x050`, Byte 2, Bit 2

**Serial Command:** `b=1;` (on), `b=0;` (off)

---

### 10. Door Status - `IND_CAN_ID 0x470`
**Function:** `setDoor(uint8_t d)`
- Bit 0 = Front Left door
- Bit 1 = Front Right door
- Bit 2 = Rear Left door
- Bit 3 = Rear Right door
- Bit 4 = Bonnet
- Bit 5 = Trunk

**CAN Packet:** `0x470`, Byte 1, Bits 0-5

**Serial Command:** `D=1;` (FL), `D=2;` (FR), `D=4;` (RL), `D=8;` (RR), `D=16;` (Bonnet), `D=32;` (Trunk)

**Example:** `D=3;` = Both front doors open (1+2)

---

## Πώς να δοκιμάσετε

### Μετά την ανάβαση:
1. Ανοίξτε Serial Monitor (115200 baud)
2. Στείλτε commands όπως:
   ```
   BW=1;
   ```
   Για να δείτε το battery warning light

3. Για να το κλείσετε:
   ```
   BW=0;
   ```

### Παράδειγμα - Δοκιμή όλων:
```
BW=1;TP=1;EPC=1;DPF=1;HB=1;b=1;h=1;f=1;
```
Αυτό θα ενεργοποιήσει όλα τα warning lights.

Για να τα κλείσετε όλα:
```
BW=0;TP=0;EPC=0;DPF=0;HB=0;b=0;h=0;f=0;
```

### Turn Signals:
```
t=1;  // Left
t=2;  // Right
t=0;  // Off
```

---

## CAN IDs Σύνοψη

| Indicator | CAN ID | Byte | Bit | Function |
|-----------|--------|------|-----|----------|
| Turn Signals | `0x470` | 0 | 0-1 | `setTurnSignal()` |
| Battery | `0x470` | 0 | 7 | `setBatInd()` |
| Doors | `0x470` | 1 | 0-5 | `setDoor()` |
| Brightness | `0x470` | 2 | - | `setBacklight()` |
| Fog Light | `0x470` | 7 | 5 | `setFogLight()` |
| High Beam | `0x470` | 7 | 6 | `setHighBeam()` |
| TPMS | `0x5A0` | 3 | 3 | `setTirePressInd()` |
| EPC | `0x480` | 1 | 2 | `setEpcInd()` |
| DPF | `0x480` | 5 | 1 | `setDpfInd()` |
| Handbrake | `0x480` | 5 | 0 | `setHandbrakeInd()` |
| Seatbelt | `0x050` | 2 | 2 | `setSeatbelt()` |

---

## Σημειώσεις

1. **Turn Signals**: Έχουν auto-blinking logic στον κώδικα (με `chr_ts_blinker` timer)

2. **FCS Packet (0x480)**: Αυτό το packet ελέγχει πολλαπλές ενδείξεις:
   - Byte 1, Bit 2: EPC
   - Byte 5, Bit 0: Handbrake
   - Byte 5, Bit 1: DPF

3. **IND Packet (0x470)**: Το κύριο packet για indicators:
   - Byte 0: Turn signals + Battery
   - Byte 1: Door status
   - Byte 2: Brightness
   - Byte 7: Fog + High beam

4. **Στο startup**: Όλα τα indicators καθαρίζονται αυτόματα (clear bits).

---

## Troubleshooting

Αν ένα indicator δεν λειτουργεί:
1. Βεβαιωθείτε ότι στέλνετε το σωστό CAN packet μετά την αλλαγή
2. Ελέγξτε το Serial Monitor για errors
3. Δοκιμάστε να στείλετε το packet πολλές φορές
4. Ελέγξτε ότι το CAN ID είναι σωστό για το cluster σας

---

**Τέλος!** Όλες οι ενδείξεις είναι τώρα διαθέσιμες και λειτουργικές! 🎉

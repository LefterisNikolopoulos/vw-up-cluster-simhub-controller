# Σύγκριση CAN IDs - VW UP/PQ vs VW MQB

## Σύνοψη
Συγκρίνοντας τα δύο repositories, ο κώδικάς σας χρησιμοποιεί VW UP/PQ platform (όπως το an-ven repository), όχι MQB.

## CAN IDs Σύγκριση

### VW UP/PQ Platform (όπως στο an-ven repository - σωστό για το cluster σας)

| Function | CAN ID | Byte/Bit | Description | Status στον κώδικά σας |
|----------|--------|----------|-------------|------------------------|
| **Speed** | `0x5A0` | Byte 1-2 (LSB/MSB) | Speed = value * 148 | ✅ Χρησιμοποιείται |
| **RPM** | `0x280` | Byte 2-3 (LSB/MSB) | RPM = value / 4 | ✅ Χρησιμοποιείται |
| **Indicators** | `0x470` | Byte 0: Bits 0-1 (turn), Bit 7 (battery)<br>Byte 1: Bits 0-5 (doors)<br>Byte 2: brightness<br>Byte 7: Bits 5-6 (fog, high beam) | Indicators & lights | ⚠️ Μερικώς enabled |
| **Airbag/Seatbelt** | `0x050` | Byte 2: Bit 2 | Seatbelt warning | ❌ Disabled |
| **Fuel/Consumption** | `0x480` | Byte 1: Bit 2 (EPC)<br>Byte 5: Bit 1 (DPF), Bit 0 (handbrake) | Fuel consumption + warnings | ⚠️ Μερικώς disabled |
| **Speed (alt)** | `0x320` | Byte 3: Bit 3 (TPMS) | Speed + TPMS indicator | ✅ Χρησιμοποιείται |
| **Coolant Temp** | `0x480` ή `0x288` | Byte 1 ή Byte 4 | Coolant temperature | ✅ Enabled (στο 0x480) |
| **Oil Temp** | `0x588` | Byte 7 | Oil temperature | ❌ Disabled |

### VW MQB Platform (CarCluster repository - ΔΙΑΦΟΡΕΤΙΚΟ platform)

| Function | CAN ID | Description | Σημείωση |
|----------|--------|-------------|----------|
| Speed | `0xFD` (ESP_21) | Speed via ESP module | **ΔΙΑΦΟΡΕΤΙΚΟ** - Μην χρησιμοποιήσετε |
| RPM | `0x107` (MOTOR_04) | RPM via Motor module | **ΔΙΑΦΟΡΕΤΙΚΟ** - Μην χρησιμοποιήσετε |
| Indicators | `0x366` (BLINKMODI_02) | Blinkers | **ΔΙΑΦΟΡΕΤΙΚΟ** - Μην χρησιμοποιήσετε |
| Lights | `0x658` (LICHT_VORNE_01) | High beam, fog lights | **ΔΙΑΦΟΡΕΤΙΚΟ** - Μην χρησιμοποιήσετε |
| Parking Brake | `0x30d` (PARKBRAKE) | Handbrake | **ΔΙΑΦΟΡΕΤΙΚΟ** - Μην χρησιμοποιήσετε |

**⚠️ ΠΡΟΣΟΧΗ**: Το VW MQB cluster έχει διαφορετικό πρωτόκολλο με CRC checksums και διαφορετικά CAN IDs. Ο κώδικάς σας είναι για VW UP/PQ platform!

## Indicator Bit Mappings (VW UP/PQ - όπως στον κώδικά σας)

### `IND_CAN_ID` = `0x470` (Indicator Lights Packet)

```
Byte 0:
  Bits 0-1: Turn signals (0=off, 1=left, 2=right, 3=both)
  Bit 7: Battery warning (1=on, 0=off)

Byte 1:
  Bits 0-5: Door status (Bit0=FL, Bit1=FR, Bit2=RL, Bit3=RR, Bit4=Bonnet, Bit5=Trunk)

Byte 2:
  Brightness level (0-255)

Byte 7:
  Bit 5: Fog light (1=on, 0=off)
  Bit 6: High beam (1=on, 0=off)
```

### `ABG_CAN_ID` = `0x050` (Airbag/Seatbelt Packet)

```
Byte 2:
  Bit 2: Seatbelt warning (1=on, 0=off)
```

### `FCS_CAN_ID` = `0x480` (Fuel Consumption Packet)

```
Byte 1:
  Bit 2: EPC warning (1=on, 0=off)

Byte 5:
  Bit 0: Handbrake warning (1=on, 0=off)
  Bit 1: DPF warning (1=on, 0=off)
```

### `SPD_CAN_ID` = `0x5A0` ή `0x320` (Speed Packet)

```
Byte 3:
  Bit 3: TPMS warning (1=on, 0=off)
```

## Συμπεράσματα

1. ✅ Οι CAN IDs στον κώδικά σας είναι **ΣΩΣΤΟΙ** για VW UP/PQ platform
2. ⚠️ Πολλές indicator functions είναι **DISABLED** (commented out)
3. ✅ Το an-ven repository έχει τις **ΣΩΣΤΕΣ** mappings για το cluster σας
4. ❌ Το CarCluster MQB repository είναι για **ΔΙΑΦΟΡΕΤΙΚΟ** platform - μην το χρησιμοποιήσετε

## Επόμενα Βήματα

1. Ενεργοποιήστε τις disabled indicator functions
2. Βεβαιωθείτε ότι τα bits είναι σωστά mapped
3. Δοκιμάστε κάθε indicator ξεχωριστά

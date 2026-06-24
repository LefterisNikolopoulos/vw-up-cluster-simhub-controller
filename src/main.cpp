#include <mcp_can.h>
#include <SPI.h>
#include <Chrono.h>

#include <EEPROM.h>
#include <avr/io.h>


// Program settings
#define VERSION_STRING  "VW Instrument Cluster Controller v1.0"  // ID/Version message string

#define UPDATE_TIMEOUT  0    // Update timeout period after which instrument readings get set to initial state
#define MAIN_UPD_PERIOD 20      // Main CAN message sending period (RPM, Speed, Odometer,...)
#define AUX_UPD_PERIOD  100     // Aux CAN message sending period (Controll lights, temperatures,...)
#define TS_BLINK_PERIOD 500     // Turn signal indicator light blinking period

// Initial Values
#define INIT_SPEED      0       // Initial speed value
#define INIT_RPM        0     // Initial RPM value
#define INIT_CTP        25      // Initial Coolant Temp. value
#define INIT_OTP        25      // Initial Oil Temp. value
#define INIT_FUEL       50      // Initial fuel gauge value

// General IO definitions and settings
#define SWPW_OUT_PIN    A5      // Switched power controll output pin
#define BACKLIGHT_PIN   44      // PWM pin for cluster backlight control (connect to cluster pin 31)

const uint8_t fuel_gauge_pins[] = {3, 4, 5, 6, 7, 8, 10, 11, 12};

// CAN interface settings
// Use D9 as CS for Seeed CAN-BUS Shield v2.0 (based on CAN_CS_PIN 9 from shield config)
#define MCP2515_CS      9       // MCP2515 slave select pin (Seeed: typically D9 or D10)
#define MCP2515_INT     2       // MCP2515 interrupt pin
#define MCP2515_FCLK    16000000 // MCP2515 clock frequency (16MHz crystal on many Seeed shields)
#define CAN_BITRATE     500000  // CAN bus bitrate

// Global MCP_CAN instance (CS pin defined by MCP2515_CS)
MCP_CAN CAN(MCP2515_CS);

// CAN packet IDs
#define SPD_CAN_ID      0x320   // Speed and distance counter packet ID
#define SPD_CAN_ID_ALT1 0x320   // Alternative speed ID 1
#define SPD_CAN_ID_ALT2 0x1A0   // Alternative speed ID 2
#define SPD_CAN_ID_ALT3 0x3C0   // Alternative speed ID 3
#define SPD_CAN_ID_ALT4 0x5A0   // Alternative speed ID 4
#define RPM_CAN_ID      0x280   // Engine speed packet ID
#define FCS_CAN_ID      0x480   // Fuel consumption packet ID
#define ABG_CAN_ID      0x050   // Airbag and seatbelt warning light packet ID
#define IND_CAN_ID      0x470   // Indicator lights packet ID
#define TURN_CAN_ID     0x531   // Turn signal lights packet ID (VW specific)
#define OTP_CAN_ID      0x588   // Oil temperature packet ID
#define CTP_CAN_ID      0x480   // Coolant temperature packet ID
#define SSM_CAN_ID      0x58C   // Start/Stop system message packet ID
// Try multiple CAN IDs for backlight control
#define BL1_CAN_ID      0x635   // Backlight attempt 1 (Gateway illumination)
#define BL2_CAN_ID      0x667   // Backlight attempt 2 (BCM illumination)  
#define BL3_CAN_ID      0x5C5   // Backlight attempt 3 (Gateway dimmer)
// Warning suppression CAN IDs
#define EPS_CAN_ID      0x39B   // Electric Power Steering status (steering angle sensor)
#define TPMS_CAN_ID     0x6BA   // TPMS status message (tire pressure monitor)
#define BCM_CAN_ID      0x527   // BCM status (washer fluid, etc.) - requires GPIO!
#define EPS2_CAN_ID     0x3D2   // Steering column lock status
#define KOMFORT_CAN_ID  0x65D   // Comfort module (washer level sensor)
#define IMMOBILIZER_CAN_ID 0x3D0 // Immobilizer - disables steering column lock warning!
#define ABS_CAN_ID      0x1A0   // ABS module - CRITICAL for TPMS system OK status!
// CAN packet buffers
uint8_t spd_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // speed and distance
uint8_t rpm_pkt[] = {0x49, 0x0E, 0x00, 0x00, 0x0E, 0x00, 0x1B, 0x0E};   // RPM
uint8_t fcs_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // Fuel consumption and some indicators
uint8_t abg_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // airbag and seatbelt status
uint8_t ind_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // indicator lights
uint8_t turn_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};  // turn signal lights (0x531)
uint8_t otp_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // oil temperature
uint8_t ctp_pkt[] = {0x94, 0x00, 0x4D, 0xE1, 0xFF, 0x00, 0x06, 0x26};   // coolant temperature (diesel engine buffer)
uint8_t ssm_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // Start/Stop system message
// Backlight packets - trying different patterns
uint8_t bl1_pkt[] = {0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // 100 in byte 0
uint8_t bl2_pkt[] = {0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // 100 in byte 1
uint8_t bl3_pkt[] = {0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00};   // 100 in byte 2
// Warning suppression packets
// Steering angle sensor - send valid centered position
uint8_t eps_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};   // EPS OK
// TPMS - all tires OK, no warnings
uint8_t tpms_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // TPMS OK
// BCM - NOTE: Washer fluid often requires grounding a physical pin on the cluster!
uint8_t bcm_pkt[] = {0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00};  // BCM OK
// Steering column lock OK
uint8_t eps2_pkt[] = {0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // EPS2 OK
// Comfort module - washer level
uint8_t komfort_pkt[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // Washer OK
// IMMOBILIZER - KEY MESSAGE: This disables steering column lock warning!
// From CarCluster: byte[1] = 0x80 means "OK, no immobilizer/steering lock fault"
uint8_t immo_pkt[] = {0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // Immobilizer OK
// ABS MODULE - CRITICAL: byte[1] = 0x40 tells cluster TPMS/ABS system is OK!
// Without this, TPMS warning FLASHES (malfunction, not low pressure)
// From CarCluster PQ25: {0x00, 0x40, 0x00, 0x00, 0xFE, 0xFE, 0x00, 0x00}
// byte[1]: 0x40=system OK, 0x48=TPMS pressure OK?, 0xC0=all OK?
uint8_t abs_pkt[] = {0x00, 0xC8, 0x00, 0x00, 0xFE, 0xFE, 0x00, 0x00}; // ABS/TPMS system OK + pressure OK?
// Individual wheel speed packets - all wheels same speed = no TPMS warning
uint8_t wheel_front_pkt[] = {0x00, 0x00, 0x00, 0x00, 0xFE, 0xFE, 0x00, 0x00}; // Front wheels
uint8_t wheel_rear_pkt[] = {0x00, 0x00, 0x00, 0x00, 0xFE, 0xFE, 0x00, 0x00};  // Rear wheels
#define WHEEL_FRONT_ID 0x4A0  // Front wheel speeds
#define WHEEL_REAR_ID  0x4A8  // Rear wheel speeds

// Coolant temperature conversion array (temperature cdoes from -45°c to 130°c in 5°c increments)
const uint8_t ctp_code[] = {
    0x01, 0x08, 0x0E, 0x15, 0x1C, 0x22, 0x29, 0x30, 0x36, 0x3D,
    0x44, 0x4A, 0x51, 0x58, 0x5F, 0x66, 0x6C, 0x72, 0x79, 0x80,
    0x85, 0x89, 0x8E, 0x92, 0x96, 0x9A, 0x9E, 0xA2, 0xD1, 0xD4,
    0xD7, 0xDB, 0xDE, 0xE1, 0xE6, 0xED
};

// Chrono object instantiations
Chrono chr_update_timeout;  // Update timeout timer
Chrono chr_main_update;     // Main CAN message sending loop timer
Chrono chr_aux_update;      // Aux CAN message sending loop timer
Chrono chr_ts_blinker;      // Turn signal light blinking loop timer

// Button pin definitions - Using Digital pins for button inputs
#define MENU_BTN_PIN 51   // Menu OK/Set/Reset button INPUT
#define UP_BTN_PIN   49   // Menu Up button INPUT
#define DOWN_BTN_PIN 47   // Menu Down button INPUT

// Oil pressure switch pin - Connect Arduino pin to Cluster Pin 27
// LOW = oil pressure OK (no warning), HIGH = warning shows
#define OIL_PRESSURE_PIN 43

// Previous button states for debouncing
int prevMenuBtnState = HIGH;
int prevUpBtnState = HIGH;
int prevDownBtnState = HIGH;

// For button debug timing
unsigned long lastButtonDebugTime = 0;
// Send CAN message for menu button (VW PQ cluster)
void sendMenuButton(uint8_t button) {
    // button: 1=Up, 2=OK, 3=Down
    unsigned char buttonCommand[4] = {0, 0, 0, 0};
    switch(button) {
        case 1: buttonCommand[0] = 0x02; break; // Up
        case 2: buttonCommand[0] = 0x28; break; // OK/Set/Reset
        case 3: buttonCommand[0] = 0x29; break; // Down
        default: return;
    }
    Serial.print("Button CAN: "); Serial.println(buttonCommand[0], HEX); // DEBUG
    CAN.sendMsgBuf(0x5C1, 0, 4, buttonCommand);
}

// Forward declarations
void setFuelCons(float fc);
void setInitVal();
uint8_t sendPacket(int16_t id, uint8_t *buf, uint8_t len);
void setRPM(uint16_t n);
void setSpeed(uint16_t v);
void setDist(uint16_t d);
void setFcBytes(uint16_t cnt);
void setBacklight(uint8_t lvl);
void setTurnSignal(uint8_t ts);
void setFogLight(uint8_t st);
void setHighBeam(uint8_t st);
void setCruiseCtl(uint8_t st);
void setBatInd(uint8_t st);
void setTirePressInd(uint8_t st);
void setEpcInd(uint8_t st);
void setDpfInd(uint8_t st);
void setDoor(uint8_t d);
void setSeatbelt(uint8_t st);
void setOilTemp(int t);
void setCoolantTemp(int t);
void setDispMsg(uint8_t msg_id);
void setSwPwr(uint8_t p);
void setFuelLevel(int f);
void getCommands();
void execCmd(String cmd);
void checkCANRx();
void doNeedleSweep();
void sendSpeedBurst(uint16_t duration_ms);

// Dashboard state variables
uint16_t rpm = 0;           // Engine speed in [RPM]
uint16_t spd = 0;           // Vehicle speed in [km/h]
uint16_t dst = 0;           // Distance counter [50 counts/m]
uint8_t ts_state = 0;       // Turn signal state (0...OFF, 1...LEFT, 2...RIGHT, 3...BOTH)
uint8_t spd_counter = 0;    // Speed packet counter (byte[3])
uint8_t absLight = 0;       // ABS warning light (0=off, 1=on)
uint8_t espLight = 0;       // ESP/TC warning light (0=off, 1=on)

// Fuel consumption counter
uint16_t fc_counter = 0;    // Fuel consumption counter [0.25 ml/count]
uint16_t fc_period = 0;     // Fuel consumption count period [ms], 0 -> Stop counting

// Continuous sending control
bool continuous_send = true; // Enable/disable continuous CAN message sending
// Global debug verbosity
bool verbose = false; // Set to false to reduce serial output

// ----------------------------------------------------------------------------
// Setup routine
// ----------------------------------------------------------------------------
void setup() {
    // Capture MCU reset cause flags (MCUSR) early in setup before any library init
    uint8_t reset_flags = MCUSR;
    MCUSR = 0; // clear flags so next reset will show new condition
    // Initialize IO
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(SWPW_OUT_PIN, OUTPUT);
    pinMode(BACKLIGHT_PIN, OUTPUT);  // Initialize backlight PWM pin
    analogWrite(BACKLIGHT_PIN, 255); // Set backlight to FULL ON (255/255)

    // Initialize button pins (with pull-up)
    pinMode(MENU_BTN_PIN, INPUT_PULLUP);
    pinMode(UP_BTN_PIN, INPUT_PULLUP);
    pinMode(DOWN_BTN_PIN, INPUT_PULLUP);
    
    // Initialize oil pressure switch pin - LOW = pressure OK (no warning)
    pinMode(OIL_PRESSURE_PIN, OUTPUT);
    digitalWrite(OIL_PRESSURE_PIN, LOW);  // Clear oil pressure warning

    // Initialize fuel gauge resistor ladder pins 
    for (uint8_t i = 0; i < sizeof(fuel_gauge_pins); i++) {
        digitalWrite(fuel_gauge_pins[i], LOW);  // Make sure output value is lowy
        pinMode(fuel_gauge_pins[i], INPUT);     // Put all pin in Hi-Z mode
    }
    pinMode(fuel_gauge_pins[4], OUTPUT);

    // Initialize USB serial port
    Serial.begin(115200);
    delay(3000);
    // Ensure SPI chip select default states (important on Mega)
    pinMode(SS, OUTPUT);      // SS (hardware) must be OUTPUT on Mega
    digitalWrite(SS, HIGH);   // keep SS high (not selected)
    pinMode(MCP2515_CS, OUTPUT);
    digitalWrite(MCP2515_CS, HIGH);
    // Setup CAN bus interface (MCP2515 via MCP_CAN library)
    Serial.print("Initializing CAN bus interface ... ");
    // Initialize MCP2515: use any ID mode, 500kbps, 16MHz crystal (typical for Seeed shields)
    if (CAN.begin(MCP_ANY, CAN_500KBPS, MCP_16MHZ) == CAN_OK) {
        Serial.println("OK");
    } else {
        Serial.println("FAIL - continuing without CAN (check connections)");
        // Do not loop forever, continue to allow serial testing
    }
    CAN.setMode(MCP_NORMAL);

    // Set some initial values
    setInitVal();
    setFuelLevel(INIT_FUEL);    // Only on power up
        // Do a single FCS send at startup to clear DPF/EPC bits (clear bit 1 in byte5)
        fcs_pkt[5] &= ~(0x02); // clear DPF bit (bit1 in byte5)
        fcs_pkt[5] &= ~(0x01); // clear handbrake bit (bit0 in byte5)
        sendPacket(FCS_CAN_ID, fcs_pkt, sizeof(fcs_pkt));
        // Send cleared ABG and IND to clear indicators
        sendPacket(ABG_CAN_ID, abg_pkt, sizeof(abg_pkt));
        sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));
        
        // ΠΡΟΣΘΗΚΗ: Αποστολή έγκυρης θερμοκρασίας ψυκτικού υγρού για διακοπή του αναβοσβήματος
        // sendPacket(CTP_CAN_ID, ctp_pkt, sizeof(ctp_pkt)); // Disabled

    // Enable switched power (set cluster to ON state assuming wiring into SW pin)
    // setSwPwr(1); // Set switched power output HIGH so cluster goes into ON state

    // Initialize timers
    chr_ts_blinker.restart();   // Start turn signal blinker timer
    chr_main_update.restart();
    chr_aux_update.restart();

    // Turn on backlight before sweep
    setBacklight(255); // Max brightness
    // Send all backlight packets a few times before the sweep
    if (verbose) {
        for (int i = 0; i < 5; i++) {
            sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));
            sendPacket(BL1_CAN_ID, bl1_pkt, sizeof(bl1_pkt));
            sendPacket(BL2_CAN_ID, bl2_pkt, sizeof(bl2_pkt));
            sendPacket(BL3_CAN_ID, bl3_pkt, sizeof(bl3_pkt));
            delay(50);
        }
    }

    // Needle sweep at boot ONLY on first power-up (use EEPROM marker + PORF check)
    uint8_t sweepDone = EEPROM.read(0);
    if ((sweepDone != 0xA5) && (reset_flags & _BV(PORF))) {
        if (verbose) {
            Serial.println("First power-on detected -> doing needle sweep");
        }
        doNeedleSweep();
    } else {
        if (verbose) {
            Serial.print("Reset flags=0x"); Serial.println(reset_flags, HEX);
            if (sweepDone == 0xA5) Serial.println("EEPROM indicates sweep already performed");
            if (!(reset_flags & _BV(PORF))) Serial.println("Not a power-on reset -> skipping sweep");
        }
    }
}

// ----------------------------------------------------------------------------
// Main program loop
// ----------------------------------------------------------------------------
void loop() {
    static uint8_t blink_step;
    static unsigned long fc_next_update;
    // static unsigned long demo_next_update = 0;
    // static int demo_speed = 0;
    // static int demo_rpm = 1000;
    // static bool demo_up = true;

    // // Demo mode: ramp speed and rpm every 1 second
    // if (millis() > demo_next_update) {
    //     demo_next_update = millis() + 1000; // 1 second
    //     if (demo_up) {
    //         demo_speed += 10;
    //         demo_rpm += 1000;
    //         if (demo_speed >= 160) {
    //             demo_up = false;
    //         }
    //     } else {
    //         demo_speed -= 10;
    //         demo_rpm -= 1000;
    //         if (demo_speed <= 0) {
    //             demo_up = true;
    //             demo_speed = 0;
    //             demo_rpm = 1000;
    //         }
    //     }
    //     setSpeed(demo_speed);
    //     setRPM(demo_rpm);
    //     // Removed dst increment to prevent needle reset
    //     sendSpeedBurst(2000); // Longer burst
    //     if (verbose) {
    //         Serial.print("Demo: Speed=");
    //         Serial.print(demo_speed);
    //         Serial.print(" km/h, RPM=");
    //         Serial.println(demo_rpm);
    //     }
    // }

    // Update timout check
    #if UPDATE_TIMEOUT
    if (chr_update_timeout.hasPassed(UPDATE_TIMEOUT)) {
        chr_update_timeout.restart();
        setInitVal();
    }
    #endif

    // Fuel consumption counter
    if (fc_period > 0) {
        if (millis() > (fc_next_update)) {
            fc_next_update += fc_period;
            fc_counter++;
        }
    }

    // Turn signal blinking loop
    static uint8_t last_ts_state = 0;
    static bool blink_on = false;

    if (ts_state != last_ts_state) {
        // State changed
        if (ts_state > 0) {
            // Started blinking: Turn ON immediately and reset timer
            blink_on = true;
            setTurnSignal(ts_state);
            chr_ts_blinker.restart();
        } else {
            // Stopped blinking: Turn OFF immediately
            blink_on = false;
            setTurnSignal(0);
        }
        last_ts_state = ts_state;
    } else if (ts_state > 0) {
        // Continue blinking logic
        if (chr_ts_blinker.hasPassed(TS_BLINK_PERIOD)) {
            chr_ts_blinker.restart();
            blink_on = !blink_on;
            if (blink_on) setTurnSignal(ts_state);
            else setTurnSignal(0);
        }
    }

    // If main CAN message update period has passed
    if (continuous_send && chr_main_update.hasPassed(MAIN_UPD_PERIOD)) {
        digitalWrite(LED_BUILTIN, HIGH);
        chr_main_update.restart();
        // Increment distance counter and constrain
        dst += spd * MAIN_UPD_PERIOD / 72; // Re-enable auto-increment
        if (dst > 30000) dst -= 30000; // Wrap at 30000 as in other places
        setDist(dst);
        // Update fuel consumption counter
        // setFcBytes(fc_counter);
        // Increment speed counter for each send
        // spd_counter++;
        // if (spd_counter > 0xFF) spd_counter = 0;
        // Keep ABS/ESP/TPMS flags while setting counter
        // TPMS bit is bit 3 - MUST be 0 to disable TPMS warning!
        // Format: bit3=TPMS, bit1=ESP, bit0=ABS, bits4-7=counter
        uint8_t tpmsLight = 0;  // Always OFF to suppress TPMS warning
        spd_pkt[3] = (tpmsLight << 3) | (espLight << 1) | absLight | 0x10; // flags + fixed counter
        
        // Send CAN packets
        sendPacket(SPD_CAN_ID, spd_pkt, sizeof(spd_pkt));
        sendPacket(RPM_CAN_ID, rpm_pkt, sizeof(rpm_pkt));
        // Send cleared indicator packets to suppress any active indicators
        //sendPacket(FCS_CAN_ID, fcs_pkt, sizeof(fcs_pkt));
        sendPacket(ABG_CAN_ID, abg_pkt, sizeof(abg_pkt));
        sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));
        // sendPacket(CTP_CAN_ID, ctp_pkt, sizeof(ctp_pkt)); // Disabled to stop blinking
        // Keep backlight always ON
        setBacklight(255);
        sendPacket(BL1_CAN_ID, bl1_pkt, sizeof(bl1_pkt));
        sendPacket(BL2_CAN_ID, bl2_pkt, sizeof(bl2_pkt));
        sendPacket(BL3_CAN_ID, bl3_pkt, sizeof(bl3_pkt));
        // Send warning suppression packets (steering, TPMS, washer fluid)
        sendPacket(EPS_CAN_ID, eps_pkt, sizeof(eps_pkt));
        sendPacket(EPS2_CAN_ID, eps2_pkt, sizeof(eps2_pkt));
        sendPacket(TPMS_CAN_ID, tpms_pkt, sizeof(tpms_pkt));
        sendPacket(BCM_CAN_ID, bcm_pkt, sizeof(bcm_pkt));
        sendPacket(KOMFORT_CAN_ID, komfort_pkt, sizeof(komfort_pkt));
        // IMMOBILIZER - This is the KEY message to disable steering lock warning!
        sendPacket(IMMOBILIZER_CAN_ID, immo_pkt, sizeof(immo_pkt));
        // ABS MODULE - CRITICAL for TPMS! byte[1]=0x40 = system OK, stops TPMS flashing!
        // Trying 0xC8 to also indicate "pressure OK"
        abs_pkt[2] = (uint8_t)(spd & 0x00FF);  // Speed low byte
        abs_pkt[3] = (uint8_t)(spd >> 8);      // Speed high byte  
        abs_pkt[7] = (0x10 | (spd_counter & 0x0F));  // Counter + status flag
        sendPacket(ABS_CAN_ID, abs_pkt, sizeof(abs_pkt));
        
        // Send individual wheel speeds - all equal = no tire pressure difference
        uint16_t wheelSpd = spd * 100;  // Wheel speed value
        wheel_front_pkt[0] = (uint8_t)(wheelSpd & 0xFF);
        wheel_front_pkt[1] = (uint8_t)(wheelSpd >> 8);
        wheel_front_pkt[2] = (uint8_t)(wheelSpd & 0xFF);  // Same for right
        wheel_front_pkt[3] = (uint8_t)(wheelSpd >> 8);
        wheel_front_pkt[7] = (0x10 | (spd_counter & 0x0F));
        sendPacket(WHEEL_FRONT_ID, wheel_front_pkt, sizeof(wheel_front_pkt));
        
        wheel_rear_pkt[0] = (uint8_t)(wheelSpd & 0xFF);
        wheel_rear_pkt[1] = (uint8_t)(wheelSpd >> 8);
        wheel_rear_pkt[2] = (uint8_t)(wheelSpd & 0xFF);  // Same for right
        wheel_rear_pkt[3] = (uint8_t)(wheelSpd >> 8);
        wheel_rear_pkt[7] = (0x10 | (spd_counter & 0x0F));
        sendPacket(WHEEL_REAR_ID, wheel_rear_pkt, sizeof(wheel_rear_pkt));

        digitalWrite(LED_BUILTIN, LOW);
    }

    // If aux CAN message update pereiod has passed
    if (continuous_send && chr_aux_update.hasPassed(AUX_UPD_PERIOD)) {
        digitalWrite(LED_BUILTIN, HIGH);
        chr_aux_update.restart();
        // Send aux function can packets
        //sendPacket(ABG_CAN_ID, abg_pkt, sizeof(abg_pkt));
        
        //sendPacket(OTP_CAN_ID, otp_pkt, sizeof(otp_pkt));
        //sendPacket(CTP_CAN_ID, ctp_pkt, sizeof(ctp_pkt));
        //sendPacket(SSM_CAN_ID, ssm_pkt, sizeof(ssm_pkt));
        // sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));

        // Send speed packets on alternative IDs for redundancy
        sendPacket(SPD_CAN_ID_ALT2, spd_pkt, sizeof(spd_pkt));
        sendPacket(SPD_CAN_ID_ALT3, spd_pkt, sizeof(spd_pkt));
        sendPacket(SPD_CAN_ID_ALT4, spd_pkt, sizeof(spd_pkt));

        digitalWrite(LED_BUILTIN, LOW);
    }

    // Button handling (physical switches)
    int menuBtnState = digitalRead(MENU_BTN_PIN);
    int upBtnState   = digitalRead(UP_BTN_PIN);
    int downBtnState = digitalRead(DOWN_BTN_PIN);

    // Debug: Print button states every 1 second
    if (millis() - lastButtonDebugTime > 1000) {
        lastButtonDebugTime = millis();
        Serial.print("BTN [A8=MENU A9=UP A10=DOWN]: ");
        Serial.print(menuBtnState);
        Serial.print(" ");
        Serial.print(upBtnState);
        Serial.print(" ");
        Serial.println(downBtnState);
    }

    // Simple edge detection (button press = LOW)
    if (prevMenuBtnState == HIGH && menuBtnState == LOW) {
        sendMenuButton(2); // OK/Set/Reset
    }
    if (prevUpBtnState == HIGH && upBtnState == LOW) {
        sendMenuButton(1); // Up
    }
    if (prevDownBtnState == HIGH && downBtnState == LOW) {
        sendMenuButton(3); // Down
    }
    prevMenuBtnState = menuBtnState;
    prevUpBtnState = upBtnState;
    prevDownBtnState = downBtnState;

    // Receive incomming commands over USB serial
    getCommands();
    // Check for incoming CAN messages
    checkCANRx();
    // initial state already set in setup(); keep loop focused on updates only
}

// ----------------------------------------------------------------------------
// CAN message sending routine
// ----------------------------------------------------------------------------

// Send CAN message (id, buffer, length)
uint8_t sendPacket(int16_t id, uint8_t *buf, uint8_t len) {
    // Print hex dump of buffer for debugging
    if (verbose) {
        Serial.print("Sending CAN ID 0x"); Serial.print(id, HEX);
        Serial.print(" bytes:");
        for (uint8_t i = 0; i < len; i++) {
            Serial.print(" 0x");
            if (buf[i] < 16) Serial.print('0');
            Serial.print(buf[i], HEX);
        }
    }

    // Decode some known messages for quick verification
    if (id == SPD_CAN_ID) {
        // speed stored as 16bit AA = v[km/h] * 148 in bytes 1 (LSB) and 2 (MSB)
        uint16_t aa = (uint16_t)buf[1] | ((uint16_t)buf[2] << 8);
        uint16_t decoded_v = aa / 148;
        if (verbose) {
            Serial.print("  -> SPEED raw=0x"); Serial.print(aa, HEX);
            Serial.print(" => v="); Serial.print(decoded_v);
            Serial.print(" km/h, counter="); Serial.print(buf[3]);
            // print distance bytes
            uint16_t bb = (uint16_t)buf[5] | ((uint16_t)buf[6] << 8);
            Serial.print(" ,dst=0x"); Serial.print(bb, HEX);
            Serial.print(" (dec="); Serial.print(bb); Serial.print(")");
        }
    } else if (id == RPM_CAN_ID) {
        // rpm stored as 16bit AA = n[RPM] * 4 in bytes 2 (LSB) and 3 (MSB)
        uint16_t aa = (uint16_t)buf[2] | ((uint16_t)buf[3] << 8);
        uint16_t decoded_r = aa / 4;
        if (verbose) {
            Serial.print("  -> decoded rpm raw=0x"); Serial.print(aa, HEX);
            Serial.print(" => rpm="); Serial.print(decoded_r);
        }
    } else if (id == IND_CAN_ID) {
        if (verbose) {
            Serial.print("  -> IND bits byte0=0x"); Serial.print(buf[0], HEX);
            Serial.print(" byte2(backlight)=0x"); Serial.print(buf[2], HEX);
        }
    }

    if (verbose) Serial.println();

    // Use MCP_CAN sendMsgBuf (id, ext, len, buf)
    uint8_t ret = CAN.sendMsgBuf(id, 0, len, buf);
    if (verbose) {
        Serial.print("CAN send ID 0x"); Serial.print(id, HEX);
        Serial.print(" -> ret="); Serial.println(ret);
        Serial.flush();
    }
    return ret;
}

// ----------------------------------------------------------------------------
// CAN message buffer modifying routines
// ----------------------------------------------------------------------------

// Set RPM value in rpm_pkt Bytes 2(LSB) and 3(MSB)
void setRPM(uint16_t n) {
    rpm = n;
    uint32_t rpmValue = (uint32_t)rpm * 4;  // Use uint32_t to avoid overflow at high RPM
    rpm_pkt[2] = (uint8_t)(rpmValue & 0x00FF);     // update RPM low byte (factor 4 for calibration)
    rpm_pkt[3] = (uint8_t)(rpmValue >> 8);         // update RPM high byte
}

// Set speed value [km/h] in spd_pkt Bytes 1(LSB) and 2(MSB)
// Format: {0xFF, LSB(AA), MSB(AA), CC, 0x00, LSB(BB), MSB(BB), 0xAD}
// AA = speed * 148, CC = counter, BB = distance
void setSpeed(uint16_t v) {
    static uint16_t lastSpeed = 0;
    static uint8_t speedCounter = 0;
    static unsigned long zeroSpeedTimestamp = 0;

    // Αν η νέα ταχύτητα είναι μηδέν, στείλε την προηγούμενη για 2 δευτερόλεπτα
    if (v == 0 && lastSpeed > 0) {
        if (zeroSpeedTimestamp == 0) zeroSpeedTimestamp = millis();
        if (millis() - zeroSpeedTimestamp < 2000) {
            v = lastSpeed;
        }
    } else {
        zeroSpeedTimestamp = 0;
        lastSpeed = v;
    }

    spd = v;
    uint32_t wheelSpeed = (uint32_t)spd * 148;  // Use uint32_t to avoid overflow at high speeds
    uint8_t tpmsLight = 0;  // Always 0 to suppress TPMS warning
    // absLight and espLight are now global variables
    spd_pkt[0] = 0xFF;
    spd_pkt[1] = (uint8_t)(wheelSpeed & 0x00FF);
    spd_pkt[2] = (uint8_t)(wheelSpeed >> 8);
    speedCounter++;
    // TPMS = bit 3, ESP = bit 1, ABS = bit 0, counter = bits 4-7
    // IMPORTANT: tpmsLight MUST be 0 to turn off TPMS warning!
    spd_pkt[3] = (tpmsLight << 3) | (espLight << 1) | absLight | (speedCounter & 0xF0);
    spd_pkt[4] = 0x00;
    spd_pkt[5] = (uint8_t)(dst & 0x00FF);
    spd_pkt[6] = (uint8_t)(dst >> 8);
    spd_pkt[7] = 0xAD;
    sendPacket(0x5A0, spd_pkt, sizeof(spd_pkt));
}

// Send a short burst of packets (force update) to make needles respond quickly
void sendSpeedBurst(uint16_t duration_ms) {
    uint32_t start_ms = millis();
    while ((millis() - start_ms) < duration_ms) {
        sendPacket(SPD_CAN_ID, spd_pkt, sizeof(spd_pkt));
        sendPacket(RPM_CAN_ID, rpm_pkt, sizeof(rpm_pkt));
        // Removed FCS sending from burst to prevent indicator blinking during SimHub updates
        delay(30);
    }
}

// Update distance counter in spd_pkt Bytes 5(LSB) and 6(MSB)
void setDist(uint16_t d) {
    spd_pkt[5] = (uint8_t)(d & 0x00FF);   // update distance low byte
    spd_pkt[6] = (uint8_t)(d >> 8);       // update distance high byte
}

// Update fuel consumption counter: fcs_pkt Bytes 2(MSB) and 3(LSB)
void setFcBytes(uint16_t cnt) {
    // fcs_pkt[3] = (uint8_t)(cnt & 0x00FF);   // Update fuel counter low byte
    // fcs_pkt[2] = (uint8_t)(cnt >> 8);       // Update fuel counter high byte
}

// Set fuel consumption period based on ml/s (0 -> stop counting)
void setFuelCons(float fc) {
    // if (fc == 0.0f) {
    //     fc_period = 0;
    // } else {
    //     fc_period = (uint32_t)(1000.0f / (4.0f * fc));
    // }
}

// Set initial values
void setInitVal() {
    setRPM(INIT_RPM);
    setSpeed(INIT_SPEED);
    // setOilTemp(INIT_OTP);
    setCoolantTemp(INIT_CTP); // ΟΡΙΖΕΙ ΕΓΚΥΡΗ ΑΡΧΙΚΗ ΤΙΜΗ (25°C)
    // setFuelCons(0);
    // Lights out
    setTurnSignal(0);
    setFogLight(0);
    // setHighBeam(0);
    // setBatInd(0);
    // setTirePressInd(0);
    // setEpcInd(0);
    // setDpfInd(0);
    // setDoor(0);
    // setDispMsg(0);
}

// Set instrument cluster backlight level
// Controls physical pin connected to cluster pin 31 (12V_Sw)
void setBacklight(uint8_t lvl) {
    ind_pkt[2] = lvl;            // Set CAN packet byte (may not control backlight)
    analogWrite(BACKLIGHT_PIN, lvl); // Control physical PWM output to cluster pin 31
}

// Set turn signal indicator using CAN ID 0x531
// Byte 2: 0b001 = left, 0b110 = right, 0b111 = hazard (both)
void setTurnSignal(uint8_t ts) {
    // Old 0x470 method (keep for compatibility)
    ind_pkt[0] &= ~(0x03);
    ind_pkt[0] |= ts & 0x03;
    
    // New 0x531 method - Byte 2 controls turn signals
    // ts: 0=off, 1=left, 2=right, 3=both (hazard)
    switch(ts) {
        case 0: turn_pkt[2] = 0x00; break;  // Off
        case 1: turn_pkt[2] = 0x01; break;  // Left (0b001)
        case 2: turn_pkt[2] = 0x06; break;  // Right (0b110)
        case 3: turn_pkt[2] = 0x07; break;  // Hazard/Both (0b111)
        default: turn_pkt[2] = 0x00; break;
    }
    // Send immediately
    sendPacket(TURN_CAN_ID, turn_pkt, sizeof(turn_pkt));
}

// Set fog light indicator (ind_pkt Byte 7: Bit 5)
void setFogLight(uint8_t st) {
    if (st) ind_pkt[7] |= 0x20; else ind_pkt[7] &= ~(0x20);
}

// Set high beam indicator using CAN ID 0x531 Byte 0
// From research: 0x531 1st byte 0x0F for blue high beam indicator
void setHighBeam(uint8_t st) {
    if (st) {
        turn_pkt[0] = 0x0F;  // High beam ON
    } else {
        turn_pkt[0] = 0x00;  // High beam OFF
    }
    // Send immediately
    sendPacket(TURN_CAN_ID, turn_pkt, sizeof(turn_pkt));
}

// Set cruise controll indicator (ctp_pkt Byte 2: Bit 7)
void setCruiseCtl(uint8_t st) {
    // ctp_pkt[2] &= ~(0b10000000);
    // ctp_pkt[2] |= (st<<7) & 0b10000000;
}

// Set Battery warning light
void setBatInd(uint8_t st) {
    // ind_pkt[0] &= ~(0b10000000);
    // ind_pkt[0] |= (st<<7) & 0b10000000;
    
}

// Set Tire Pressure warning light
void setTirePressInd(uint8_t st) {
    // spd_pkt[3] &= ~(0b00001000);
    // spd_pkt[3] |= (st<<3) & 0b00001000;
}

// Set EPC warning light
void setEpcInd(uint8_t st) {
    // fcs_pkt[1] &= ~(0b00000100);
    // fcs_pkt[1] |= (st<<2) & 0b00000100;
}

// Set DPF warning light
void setDpfInd(uint8_t st) {
    // DPF λειτουργία απενεργοποιημένη
}

// Set door status indicator (ind_pkt Byte 1: Bits 0 to 5)
// Open door states (Bit0...FL, Bit1...FR, Bit2...RL, Bit3...RR, Bit4...Bonet, Bit5...Trunk)
void setDoor(uint8_t d) {
    // ind_pkt[1] &= ~(0b00111111);
    // ind_pkt[1] |= d & 0b00111111;
}

// Set seat belt indicator (abg_pkt Byte 2: Bit 2)
void setSeatbelt(uint8_t st) {
    // abg_pkt[2] &= ~(0x04);
    // abg_pkt[2] |= (st<<2)&0x04; 
}

// Set oil temperature in [°c] (otp_pkt Byte 7)
void setOilTemp(int t) {
    // if ((t<195)&&(t>49)) {
    //     otp_pkt[7] = t + 60;
    // } else {
    //     otp_pkt[7] = 0;
    // }
}

// Set coolant temperature in [°c] (ctp_pkt Byte 4)
void setCoolantTemp(int t) {
    // Περιορίζουμε τη θερμοκρασία στο έγκυρο εύρος [-45, 130] για να μην κρασάρει ο κώδικας
    if (t < -45) t = -45;
    if (t > 130) t = 130;

    // Υπολογίζουμε τον δείκτη: η θερμοκρασία είναι σε βήματα 5°c, ξεκινώντας από τους -45°c
    // index = (Θερμοκρασία + 45) / 5
    uint8_t index = (t + 45) / 5;
    
    // Ορίζουμε τον έγκυρο κωδικό θερμοκρασίας από τον πίνακα
    ctp_pkt[4] = ctp_code[index];
}

// Set display message acording to ID parameter (See README.txt for available messages)
void setDispMsg(uint8_t msg_id) {
    // if ((msg_id > 0)&&(msg_id < 16)) {
    //     ssm_pkt[0] = msg_id;
    // } else {
    //     ssm_pkt[0] = 0;
    // }
}

// Perform the boot needle sweep; extracted for re-use via serial command
void doNeedleSweep() {
    if (verbose) Serial.println("Needle sweep...");
    setRPM(7000); // RPM needle max
    setSpeed(160); // Speed needle max (mph)
    for (int i = 0; i < 30; i++) {
        sendPacket(SPD_CAN_ID, spd_pkt, sizeof(spd_pkt));
        // sendPacket(SPD_CAN_ID_ALT1, spd_pkt, sizeof(spd_pkt));
        // sendPacket(SPD_CAN_ID_ALT2, spd_pkt, sizeof(spd_pkt));
        // sendPacket(SPD_CAN_ID_ALT3, spd_pkt, sizeof(spd_pkt));
        sendPacket(RPM_CAN_ID, rpm_pkt, sizeof(rpm_pkt));
        // also keep backlight alive during sweep
        sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));
        sendPacket(BL1_CAN_ID, bl1_pkt, sizeof(bl1_pkt));
        sendPacket(BL2_CAN_ID, bl2_pkt, sizeof(bl2_pkt));
        sendPacket(BL3_CAN_ID, bl3_pkt, sizeof(bl3_pkt));
        delay(30);
    }
    setRPM(0); // RPM needle min
    setSpeed(0); // Speed needle min
    for (int i = 0; i < 30; i++) {
        sendPacket(SPD_CAN_ID, spd_pkt, sizeof(spd_pkt));
        // sendPacket(SPD_CAN_ID_ALT1, spd_pkt, sizeof(spd_pkt));
        // sendPacket(SPD_CAN_ID_ALT2, spd_pkt, sizeof(spd_pkt));
        // sendPacket(SPD_CAN_ID_ALT3, spd_pkt, sizeof(spd_pkt));
        sendPacket(RPM_CAN_ID, rpm_pkt, sizeof(rpm_pkt));
        sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));
        sendPacket(BL1_CAN_ID, bl1_pkt, sizeof(bl1_pkt));
        sendPacket(BL2_CAN_ID, bl2_pkt, sizeof(bl2_pkt));
        sendPacket(BL3_CAN_ID, bl3_pkt, sizeof(bl3_pkt));
        delay(30);
    }
    EEPROM.write(0, 0xA5); // Mark sweep done in EEPROM
}

// ----------------------------------------------------------------------------
// Various IO setting routines
// ----------------------------------------------------------------------------

// Set "Switched power" controll output
void setSwPwr(uint8_t p) {
    // if (p) {
    //     digitalWrite(SWPW_OUT_PIN, HIGH);
    // } else {
    //     digitalWrite(SWPW_OUT_PIN, LOW);
    // }
}

// Fuel level (0...Empty, 100...Full)
void setFuelLevel(int f) {
    // EXPERIMENTAL: Προσπάθεια αποστολής βενζίνης μέσω CAN (ID 0x320)
    // Δοκιμάζουμε να στείλουμε την τιμή στο Byte 4 του πακέτου 0x320
    // Πακέτο: [SpeedL, SpeedH, RPML, RPMH, Fuel, 0x00, OdoL, OdoH]
    uint8_t fuel_pkt[8];
    uint16_t v_raw = spd * 100; // Περίπου κλίμακα ταχύτητας
    uint16_t r_raw = rpm * 4;   // Κλίμακα στροφών
    
    fuel_pkt[0] = v_raw & 0xFF;
    fuel_pkt[1] = v_raw >> 8;
    fuel_pkt[2] = r_raw & 0xFF;
    fuel_pkt[3] = r_raw >> 8;
    fuel_pkt[4] = (uint8_t)map(f, 0, 100, 0, 255); // Μετατροπή 0-100% σε 0-255 (Byte)
    fuel_pkt[5] = 0x00;
    fuel_pkt[6] = dst & 0xFF;
    fuel_pkt[7] = dst >> 8;
    
    sendPacket(0x320, fuel_pkt, 8); // Στέλνουμε το πακέτο στο ID 0x320

    // Determine which resistor ladder pin to pull low
    uint8_t fg_pin_idx = (uint8_t)(constrain(f/12, 0, 8));
    // Set apropriate fuel gauge pin to pull low and the rest high impedance (Hi-Z)
    for (uint8_t i = 0; i < sizeof(fuel_gauge_pins); i++) {
        digitalWrite(fuel_gauge_pins[i], LOW);  // Make sure output value is low
        if (i==fg_pin_idx) {
            pinMode(fuel_gauge_pins[i], OUTPUT);     // Put pin in output mode
        } else {
            pinMode(fuel_gauge_pins[i], INPUT);     // Put pin in Hi-Z mode
        }
    }
}


// ----------------------------------------------------------------------------
// Incomming command processing routine
// ----------------------------------------------------------------------------
// Read incomming characters and parse command strings
void getCommands() {
    static String cmd_string;

    // While new data is available
    while (Serial.available()) {
        digitalWrite(LED_BUILTIN, HIGH);
        // Get next character
        char next_char = Serial.read();
        
        // When next character is command terimination character start processing command string
        if (next_char == '\n') {
            Serial.print("In Command: ");
            Serial.println(cmd_string);
            // Reset update timeout timer
            chr_update_timeout.restart();
            // If message starts with SH; -> structured semicolon-separated protocol (SimHub custom JS plugin)
            if (cmd_string.startsWith("SH;")) {
                int pos = 3; // skip 'SH;'
                auto readToken = [&](void) -> String {
                    int sem = cmd_string.indexOf(';', pos);
                    if (sem < 0) {
                        String t = cmd_string.substring(pos);
                        pos = cmd_string.length();
                        return t;
                    }
                    String t = cmd_string.substring(pos, sem);
                    pos = sem + 1;
                    return t;
                };
                String ignition = readToken();
                String engine_running = readToken();
                String lights_side = readToken();
                String lights_dip = readToken();
                String lights_main = readToken();
                String lights_front_fog = readToken();
                String lights_rear_fog = readToken();
                String lights_indicators = readToken();
                String rpmStr = readToken();
                String spdStr = readToken();
                // Update RPM and Speed
                int rpmVal = rpmStr.toInt();
                int spdVal = spdStr.toInt();
                setRPM(rpmVal);
                setSpeed(spdVal);
                // Update distance and send immediate packets
                // dst += spdVal * MAIN_UPD_PERIOD / 72; // Removed to avoid double increment
                setDist(dst);
                // Also send auxiliary packets once to ensure cluster module is updated
                // sendPacket(FCS_CAN_ID, fcs_pkt, sizeof(fcs_pkt)); // Send FCS packet to control indicators (ABS, ESP, handbrake) - DISABLED
                sendPacket(ABG_CAN_ID, abg_pkt, sizeof(abg_pkt));
                sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));
                sendPacket(SPD_CAN_ID, spd_pkt, sizeof(spd_pkt));
                // indicators and lights
                uint8_t inds = (uint8_t)lights_indicators.toInt();
                ts_state = inds; // Update state, let loop handle blinking
                // Keep backlight alive
                setBacklight(255);
                sendPacket(BL1_CAN_ID, bl1_pkt, sizeof(bl1_pkt));
                sendPacket(BL2_CAN_ID, bl2_pkt, sizeof(bl2_pkt));
                sendPacket(BL3_CAN_ID, bl3_pkt, sizeof(bl3_pkt));
                // Send a short burst of packets so the cluster receives enough frames
                sendSpeedBurst(50);
                    if (verbose) { Serial.print("[SH] RPM:"); Serial.print(rpmVal); Serial.print(" Speed:"); Serial.println(spdVal); }
            }
            else if (cmd_string.indexOf(',') >= 0) {
                // CSV style: rpm,speed[,indicators[,highbeam[,abs[,tc]]]]\n
                // indicators: 0=off, 1=left, 2=right, 3=hazard
                // highbeam: 0=off, 1=on
                // abs: 0=off, 1=on (ABS warning light)
                // tc: 0=off, 1=on (Traction Control/ESP warning light)
                int comma1 = cmd_string.indexOf(',');
                int comma2 = cmd_string.indexOf(',', comma1 + 1);
                int comma3 = cmd_string.indexOf(',', comma2 + 1);
                int comma4 = cmd_string.indexOf(',', comma3 + 1);
                int comma5 = cmd_string.indexOf(',', comma4 + 1);
                int comma6 = cmd_string.indexOf(',', comma5 + 1);
                
                String rpmStr = cmd_string.substring(0, comma1);
                String spdStr;
                String indStr = "0";  // Default off
                String hbStr = "0";   // Default off (high beam)
                String absStr = "0";  // Default off (ABS light)
                String tcStr = "0";   // Default off (TC/ESP light)
                String fuelStr = "0"; // Default empty
                
                if (comma2 >= 0 && comma3 >= 0 && comma4 >= 0 && comma5 >= 0 && comma6 >= 0) {
                    // Seven values: rpm,speed,indicators,highbeam,abs,tc,fuel
                    spdStr = cmd_string.substring(comma1 + 1, comma2);
                    indStr = cmd_string.substring(comma2 + 1, comma3);
                    hbStr = cmd_string.substring(comma3 + 1, comma4);
                    absStr = cmd_string.substring(comma4 + 1, comma5);
                    tcStr = cmd_string.substring(comma5 + 1, comma6);
                    fuelStr = cmd_string.substring(comma6 + 1);
                } else if (comma2 >= 0 && comma3 >= 0 && comma4 >= 0 && comma5 >= 0) {
                    // Six values: rpm,speed,indicators,highbeam,abs,tc
                    spdStr = cmd_string.substring(comma1 + 1, comma2);
                    indStr = cmd_string.substring(comma2 + 1, comma3);
                    hbStr = cmd_string.substring(comma3 + 1, comma4);
                    absStr = cmd_string.substring(comma4 + 1, comma5);
                    tcStr = cmd_string.substring(comma5 + 1);
                } else if (comma2 >= 0 && comma3 >= 0 && comma4 >= 0) {
                    // Five values: rpm,speed,indicators,highbeam,abs
                    spdStr = cmd_string.substring(comma1 + 1, comma2);
                    indStr = cmd_string.substring(comma2 + 1, comma3);
                    hbStr = cmd_string.substring(comma3 + 1, comma4);
                    absStr = cmd_string.substring(comma4 + 1);
                } else if (comma2 >= 0 && comma3 >= 0) {
                    // Four values: rpm,speed,indicators,highbeam
                    spdStr = cmd_string.substring(comma1 + 1, comma2);
                    indStr = cmd_string.substring(comma2 + 1, comma3);
                    hbStr = cmd_string.substring(comma3 + 1);
                } else if (comma2 >= 0) {
                    // Three values: rpm,speed,indicators
                    spdStr = cmd_string.substring(comma1 + 1, comma2);
                    indStr = cmd_string.substring(comma2 + 1);
                } else {
                    // Two values: rpm,speed
                    spdStr = cmd_string.substring(comma1 + 1);
                }
                
                rpmStr.trim(); spdStr.trim(); indStr.trim(); hbStr.trim(); absStr.trim(); tcStr.trim();
                int rpmVal = rpmStr.toInt();
                int spdVal = spdStr.toInt();
                int indVal = indStr.toInt();
                int hbVal = hbStr.toInt();
                int absVal = absStr.toInt();
                int tcVal = tcStr.toInt();
                int fuelVal = fuelStr.toInt();
                
                // Set ABS and TC/ESP warning lights directly
                absLight = (absVal > 0) ? 1 : 0;
                espLight = (tcVal > 0) ? 1 : 0;
                
                setRPM(rpmVal);
                setSpeed(spdVal);
                ts_state = indVal;      // Set turn signals state, let loop handle blinking
                setHighBeam(hbVal);     // Set high beam from SimHub
                if (fuelVal > 0) setFuelLevel(fuelVal); // Set fuel level
                // update distance and send immediate packets
                setDist(dst);
                // Also send auxiliary packets once to ensure cluster module is updated
                sendPacket(SPD_CAN_ID, spd_pkt, sizeof(spd_pkt));
                sendPacket(ABG_CAN_ID, abg_pkt, sizeof(abg_pkt));
                sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));
                // keep backlight alive
                setBacklight(255);
                sendPacket(BL1_CAN_ID, bl1_pkt, sizeof(bl1_pkt));
                sendPacket(BL2_CAN_ID, bl2_pkt, sizeof(bl2_pkt));
                sendPacket(BL3_CAN_ID, bl3_pkt, sizeof(bl3_pkt));
                // Send a short burst of packets so the cluster receives enough frames
                sendSpeedBurst(50);
                if (verbose) { Serial.print("[CSV] RPM:"); Serial.print(rpmVal); Serial.print(" Speed:"); Serial.print(spdVal); Serial.print(" Ind:"); Serial.println(indVal); }
            }
            else {
                // Default: parse subcommand(s) like r=3000;v=50;
                int start_pos = 0;
                int end_pos = cmd_string.indexOf(';', start_pos);
                while (end_pos >= 0) {
                    String sub_cmd = cmd_string.substring(start_pos, end_pos);
                    sub_cmd.trim();
                    start_pos = end_pos + 1;
                    end_pos = cmd_string.indexOf(';', start_pos);
                    execCmd(sub_cmd);
                }
            }
            // Empty command string
            cmd_string = "";
        
        // Else append incomming character to command string
        // (also limit command lenght by droping extra characters)
        } else {
            if (cmd_string.length() < 64) {
                cmd_string += next_char;
            }
        }

        digitalWrite(LED_BUILTIN, LOW);
    }
}

// Execute individual sub commands
void execCmd(String cmd) {
    String c = "";
    String p = "";

    // Separate command in to command and parameter
    int dlm_pos = cmd.indexOf('=');
    if (dlm_pos > 0) {
        c = cmd.substring(0, dlm_pos);
        p = cmd.substring(dlm_pos+1);
    } else {
        c = cmd.substring(0, dlm_pos);
    }

    Serial.print("Cmd: ");
    Serial.print(c);
    Serial.print(", Param: ");
    Serial.println(p);

    // Select apropriate action
    if (c == "ID") {
    Serial.println(VERSION_STRING);
    } else if (c == "v") {  // Set Speed
        setSpeed(p.toInt());
        sendSpeedBurst(50);
    } else if (c == "r") {  // Set RPM
        setRPM(p.toInt());
        sendSpeedBurst(50);
    } else if (c == "c") {  // Set Fuel consumption
        // setFuelCons(p.toFloat());
    } else if (c == "F") {  // Set Fuel level
        setFuelLevel(p.toInt());
    } else if (c == "Tc") { // Set coolant temperature
        // setCoolantTemp(p.toInt());
    } else if (c == "To") { // Set oil temperature
        // setOilTemp(p.toInt());
    } else if (c == "t") {  // Set turn signal
        ts_state = p.toInt();
    } else if (c == "f") {  // Set Fog light indicator
        setFogLight(p.toInt());
    } else if (c == "h") {  // Set High beam indicator
        // setHighBeam(p.toInt());
    } else if (c == "CC") {  // Set Cruise controll indicator
        // setCruiseCtl(p.toInt());
    } else if (c == "BW") {  // Set Battery warning indicator
        // setBatInd(p.toInt());
    } else if (c == "TP") {  // Set Tire Pressure indicator
        // setTirePressInd(p.toInt());
    } else if (c == "EPC") { // Set EPC indicator
        // setEpcInd(p.toInt());
    } /* DPF command removed */
    else if (c == "b") {  // Set seat belt indicator
        // setSeatbelt(p.toInt());
    } else if (c == "D") {  // Set open door status display
        // setDoor(p.toInt());
    } else if (c == "p") {  // Set switched power state
        // setSwPwr(p.toInt());
    } else if (c == "M") {  // Display message
        // setDispMsg(p.toInt());
    } else if (c == "BL") { // Set Backlight level
        setBacklight(p.toInt());
    } else if (c == "stop") { // Stop continuous sending
        continuous_send = false;
        Serial.println("Continuous sending STOPPED");
    } else if (c == "start") { // Start continuous sending
        continuous_send = true;
        Serial.println("Continuous sending STARTED");
    } else if (c == "once") { // Send all packets once
        Serial.println("Sending all packets once...");
        setDist(dst);
        // setFcBytes(fc_counter);
        sendPacket(SPD_CAN_ID, spd_pkt, sizeof(spd_pkt));
        sendPacket(RPM_CAN_ID, rpm_pkt, sizeof(rpm_pkt));
        sendPacket(FCS_CAN_ID, fcs_pkt, sizeof(fcs_pkt));
        sendPacket(ABG_CAN_ID, abg_pkt, sizeof(abg_pkt));
        sendPacket(IND_CAN_ID, ind_pkt, sizeof(ind_pkt));
        // sendPacket(OTP_CAN_ID, otp_pkt, sizeof(otp_pkt));
        // sendPacket(CTP_CAN_ID, ctp_pkt, sizeof(ctp_pkt));
        // sendPacket(SSM_CAN_ID, ssm_pkt, sizeof(ssm_pkt));
        Serial.println("Done.");
    } else {                // Print "unknown "
        Serial.println("Unknown subcommand");
    }

    // Admin commands handled here: VERBOSE, STATUS
    if (c == "VERBOSE") {
        if (p.toInt() > 0) {
            verbose = true;
            Serial.println("VERBOSE ON");
        } else {
            verbose = false;
            Serial.println("VERBOSE OFF");
        }
    } else if (c == "STATUS") {
        // Return quick status string
        Serial.print("r="); Serial.print(rpm);
        Serial.print(";v="); Serial.print(spd);
        Serial.print(";dst="); Serial.print(dst);
        Serial.println(";");
    }

    // Additional admin commands
    if (c == "SWEEP") { // re-trigger sweep
        if (p.toInt() > 0) {
            doNeedleSweep();
            Serial.println("Sweep re-triggered via serial");
        }
    } else if (c == "CLR") { // clear sweep flag in EEPROM -> next power-cycle will sweep
        if (p.toInt() > 0) {
            EEPROM.write(0, 0x00);
            Serial.println("EEPROM sweep flag cleared");
        }
    } else if (c == "TPMSRESET") { // Try to reset TPMS via menu navigation
        Serial.println("Attempting TPMS reset via menu...");
        // Send a sequence of button presses to navigate menu and reset TPMS
        // This simulates: Menu -> Settings -> TPMS -> Reset -> Confirm
        for (int i = 0; i < 3; i++) {
            sendMenuButton(2); // OK to enter menu
            delay(500);
        }
        for (int i = 0; i < 5; i++) {
            sendMenuButton(3); // Down to find Settings/TPMS
            delay(300);
        }
        sendMenuButton(2); // OK to select
        delay(500);
        for (int i = 0; i < 3; i++) {
            sendMenuButton(3); // Down to TPMS option
            delay(300);
        }
        sendMenuButton(2); // OK to select TPMS
        delay(500);
        sendMenuButton(2); // OK to confirm reset
        delay(500);
        Serial.println("TPMS reset sequence sent - check cluster display");
    }

}

// ----------------------------------------------------------------------------
// CAN RX monitoring
// ----------------------------------------------------------------------------
void checkCANRx() {
    // Check if there's a message available
    if (CAN.checkReceive() == CAN_MSGAVAIL) {
        uint8_t len = 0;
        uint8_t buf[8];
        unsigned long id = 0;
        uint8_t ext = 0;
        // Read message into buffer using MCP_CAN API: readMsgBuf(&id, &len, buf)
        if (CAN.readMsgBuf(&id, &len, buf) == CAN_OK) {
            // Filter out unwanted IDs
            if (id == 0x621 || id == 0x420 || id == 0x520 || id == 0x51A || id == 0x727 || id == 0x62F ||
                id == 0x529 || id == 0x52B || id == 0x5F3 || id == 0x62E || id == 0x6C9 || id == 0x67C || id == 0x6C8 || id == 0x320) {
                return; // Skip printing these
            }
            Serial.print("CAN RX ID 0x"); Serial.print(id, HEX);
            Serial.print(" len="); Serial.print(len);
            Serial.print(" bytes:");
            for (uint8_t i = 0; i < len; i++) {
                Serial.print(" 0x");
                if (buf[i] < 16) Serial.print('0');
                Serial.print(buf[i], HEX);
            }
            Serial.println();

        }
    }
}
#include <Arduino.h>
#include <Crypto.h>
#include <AES.h>
#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SS    PA4
#define RST   PB0
#define DIO0  PB1

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define PACKET_CONTROL   0xA1
#define PACKET_TELEMETRY 0xB2

// حداکثر زمانی که بعد از ارسال، منتظر تلمتری می‌مونیم (ms)
// با SF7/BW500 برای 16 بایت، Time on Air ~6-7ms است؛
// این عدد باید رفت + پردازش + برگشت را پوشش بدهد.
#define TELEMETRY_TIMEOUT_MS 30

// --- تنظیمات بازر هشدار RSSI ---
#define BUZZER_BEEP_MS 100   // مدت زمان روشن بودن هر بوق

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    -1
);
AES128 aes;

class Control{
private:
struct __attribute__((packed)) Input
{
    uint8_t type;
    uint16_t throttle;
    uint16_t roll;
    uint16_t pitch;
    uint16_t yaw;

    uint8_t sw;
    uint32_t counter;

    uint8_t reserve[2];
};
struct __attribute__((packed)) Telemetry
{
        uint8_t type;       
        int16_t rssi;      
        int8_t  snr;       
        uint16_t voltage;
        uint32_t counter;
        
        uint8_t reverse[6];
};
uint8_t key[16] = {
  0xB9, 0x39, 0xA0, 0x14,
  0xAB, 0x95, 0xEF, 0x15, 
  0x0C, 0x21, 0x5B, 0x63, 
  0x18, 0x80, 0x86, 0x5F
};
Telemetry telemtry;
bool haveTelemetry = false;

uint16_t throttleFiltered;
uint16_t rollFiltered;
uint16_t pitchFiltered;
uint16_t yawFiltered;

#define THROTTLE_PIN PA2
#define ROLL_PIN PA0
#define YAW_PIN PA3
#define PITCH_PIN PA1

#define BUZZER PA8
int last_throttle = -1;
int last_pitch = 0;
int last_roll = 0;
int last_yaw = 0;
int last_RSSI = 0;
int16_t rssiFiltered = -120;
uint32_t counter = 0;

// --- متغیرهای بازر (non-blocking) ---
unsigned long lastBeepStart = 0;
bool buzzerOn = false;

Input get_control_input(){ 
    Input Packet; 
 
    Packet.type = PACKET_CONTROL; 
 
    throttleFiltered = (throttleFiltered * 3 + analogRead(THROTTLE_PIN)) / 4; 
    pitchFiltered    = (pitchFiltered    * 3 + analogRead(PITCH_PIN))    / 4; 
    rollFiltered     = (rollFiltered     * 3 + analogRead(ROLL_PIN))     / 4; 
    yawFiltered      = (yawFiltered      * 3 + analogRead(YAW_PIN))      / 4; 

    Packet.sw = 0; 

    // ---------- Throttle Curve ----------
    float throttle = 0.0f;

    if (throttleFiltered <= 520) {
        throttle = 0;
    }
    else {
        float x = (throttleFiltered - 520.0f) / (1024.0f - 520.0f);
        x = powf(x, 1.7f);
        throttle = 520.0f + x * (1024.0f - 520.0f);
    }

    Packet.throttle = (uint16_t)throttle;

    Packet.pitch = pitchFiltered; 
    Packet.roll = rollFiltered; 
    Packet.yaw = yawFiltered; 
     
    Packet.counter = counter++; 
    memset(Packet.reserve, 0, sizeof(Packet.reserve)); 

    return Packet; 
}
public:
Control() {
    throttleFiltered = analogRead(THROTTLE_PIN);
    rollFiltered     = analogRead(ROLL_PIN);
    pitchFiltered    = analogRead(PITCH_PIN);
    yawFiltered      = analogRead(YAW_PIN);
    aes.setKey(key,16);
    pinMode(THROTTLE_PIN, INPUT);
    pinMode(PITCH_PIN, INPUT);
    pinMode(YAW_PIN, INPUT);
    pinMode(ROLL_PIN, INPUT);
    pinMode(BUZZER, OUTPUT);
    delay(100);
    
    for(int i = 0; i < 3; i++) {
    digitalWrite(BUZZER, 1);
    delay(200);
    digitalWrite(BUZZER, 0);
    delay(150);
    }
    delay(100);
    digitalWrite(BUZZER, 1);
    delay(500);
    digitalWrite(BUZZER, 0);
}
void send_data(){
    Input packet = get_control_input();
    uint8_t encrypted[16];

    aes.encryptBlock(encrypted, (uint8_t*)&packet);

    LoRa.beginPacket();
    LoRa.write(encrypted, 16);
    LoRa.endPacket();

    receive_data();
    OLED_display(packet);
}
void receive_data(){
    LoRa.receive();

    unsigned long start = millis();
    int packetSize = 0;

    // به‌جای یک چک آنی، تا TELEMETRY_TIMEOUT_MS منتظر پکت می‌مانیم
    while (millis() - start < TELEMETRY_TIMEOUT_MS) {
        packetSize = LoRa.parsePacket();
        if (packetSize == 16) break;
    }

    if (packetSize != 16)
        return; // چیزی نرسید، تلمتری قدیمی روی صفحه می‌ماند

    uint8_t encrypted[16];
    if (LoRa.readBytes(encrypted, 16) != 16)
        return;

    Telemetry temp;
    aes.decryptBlock((uint8_t *)&temp, encrypted);

    if (temp.type != PACKET_TELEMETRY)
        return;

    telemtry = temp;
    haveTelemetry = true;
}
void OLED_display(Input &packet)
{
    const uint8_t lineSpace = 11;   
    const uint8_t padding_up = 20;   

    if(haveTelemetry && telemtry.rssi != last_RSSI){
        display.fillRect(36, lineSpace * 0, 60, 8, SSD1306_BLACK);
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, lineSpace * 0);
        display.print("RSSI: ");
        rssiFiltered =
           (rssiFiltered * 7 + telemtry.rssi) / 8;
        display.print(rssiFiltered);
        display.print("dBm");
        last_RSSI = telemtry.rssi;
    }
    if(packet.throttle != last_throttle) {
        display.fillRect(60, padding_up + lineSpace * 0, 60, 8, SSD1306_BLACK);
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, padding_up + lineSpace * 0);
        display.print("Throttle: ");
        int filtred_throttle = map(packet.throttle, 0, 1024, -100, 100);
        display.print((filtred_throttle > -1) ? filtred_throttle : 0);
        display.print('%');
        last_throttle = packet.throttle;
    }

    if(packet.roll != last_roll) {
        display.fillRect(54, padding_up + lineSpace * 1, 60, 8, SSD1306_BLACK);
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, padding_up + lineSpace * 1);
        display.print("Aileron: ");
        display.print(map(packet.roll, 0, 1024, 100, -100));
        display.print('%');
        last_roll = packet.roll;
    }

    if(packet.pitch != last_pitch) {
        display.fillRect(60, padding_up + lineSpace * 2, 60, 8, SSD1306_BLACK);
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, padding_up + lineSpace * 2);
        display.print("Elevator: ");
        display.print(map(packet.pitch, 0, 1024, -100, 100));
        display.print('%');
        last_pitch = packet.pitch;
    }

    if(packet.yaw != last_yaw) {
        display.fillRect(48, padding_up + lineSpace * 3, 60, 8, SSD1306_BLACK);
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, padding_up + lineSpace * 3);
        display.print("Rudder: ");
        display.print(map(packet.yaw, 0, 1024, 100, -100));
        display.print('%');
        last_yaw = packet.yaw;
    }
    display.display();
}

// --- تابع جدید: مدیریت بازر بدون delay ---
void updateBuzzer() {
    // فقط وقتی تلمتری معتبر داریم آستانه‌ها معنی دارن
    if (!haveTelemetry) {
        digitalWrite(BUZZER, LOW);
        buzzerOn = false;
        return;
    }

    int absRssi = abs(rssiFiltered);
    unsigned long interval = 0; // 0 یعنی بازر خاموش (سیگنال خوبه)

    if (absRssi > 100) {
        interval = 1000;   // هر 1 ثانیه
    } else if (absRssi > 90) {
        interval = 2000;   // هر 2 ثانیه
    } else if (absRssi > 80) {
        interval = 3000;   // هر 3 ثانیه
    } else if (absRssi > 70) {
        interval = 5000;   // هر 5 ثانیه
    }

    if (interval == 0) {
        digitalWrite(BUZZER, LOW);
        buzzerOn = false;
        return;
    }

    unsigned long now = millis();

    if (buzzerOn) {
        // بازر روشنه، ببین وقتشه خاموش بشه
        if (now - lastBeepStart >= BUZZER_BEEP_MS) {
            digitalWrite(BUZZER, LOW);
            buzzerOn = false;
        }
    } else {
        // بازر خاموشه، ببین وقتشه دوباره روشن بشه
        if (now - lastBeepStart >= interval) {
            digitalWrite(BUZZER, HIGH);
            buzzerOn = true;
            lastBeepStart = now;
        }
    }
}
};
Control control;
void setup() {
    Serial.begin(115200);
    LoRa.setPins(SS, RST, DIO0);
    Wire.setSDA(PB7);
    Wire.setSCL(PB6);
    Wire.begin();
    if(display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        display.clearDisplay();
        display.display();
    }
    while (!LoRa.begin(433E6))
    {
        delay(500);
    }
    LoRa.setSpreadingFactor(7);       // SF8 -> SF7
    LoRa.setSignalBandwidth(500E3);   // 250kHz -> 500kHz
    LoRa.setTxPower(20, PA_OUTPUT_PA_BOOST_PIN);
    LoRa.setCodingRate4(5);
    LoRa.setOCP(140);
    LoRa.enableCrc();
}

void loop() {
    control.send_data();
    control.updateBuzzer();
    delay(4);   // چون ToA حالا خیلی کمتره، فاصله رو هم کاهش دادم
}
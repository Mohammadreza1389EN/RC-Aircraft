#include <Arduino.h>
#include <Crypto.h>
#include <AES.h>
#include <SPI.h>
#include <LoRa.h>
#include <Servo.h>

#define SS    PA4
#define RST   PB0
#define DIO0  PB1

AES128 aes;
class Receiver {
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

#define THROTTLE_PIN PA3
#define AILERON_RIGHT_PIN PB6
#define AILERON_LEFT_PIN PA0
#define RUDDER_PIN PA2
#define ELEVATOR_PIN PB3
#define NOSE_WHEEL_PIN PA8

#define PACKET_CONTROL   0xA1
#define PACKET_TELEMETRY 0xB2

    Servo throttle;
    Servo left_aileron;
    Servo right_aileron;
    Servo rudder;
    Servo elevator;
    Servo nose_wheel;
    uint32_t counter = 0;

    // اگر برای مدتی هیچ پکتی نرسید (failsafe)
    unsigned long lastValidPacket = 0;
    static const unsigned long FAILSAFE_MS = 500;

bool receive(Input &packet)
{
    Input temp;
    int packetSize = LoRa.parsePacket();
    if (packetSize != 16) return false;

    uint8_t encrypted[16];
    if (LoRa.readBytes(encrypted, 16) != 16)
        return false;

    aes.decryptBlock((uint8_t *)&temp, encrypted);

    if (temp.type != PACKET_CONTROL)
        return false;

    packet = temp;
    lastValidPacket = millis();
    sendTelemetry();
    return true;
}

void sendTelemetry() {
    Telemetry telemetry;
    telemetry.type = PACKET_TELEMETRY;
    telemetry.rssi = LoRa.packetRssi();
    telemetry.snr  = LoRa.packetSnr();
    telemetry.voltage = 0;
    telemetry.counter = counter++;
    memset(telemetry.reverse, 0, sizeof(telemetry.reverse));

    uint8_t encrypted[16];
    aes.encryptBlock(encrypted, (uint8_t*)&telemetry);

    LoRa.beginPacket();
    LoRa.write(encrypted, 16);
    LoRa.endPacket();  

    LoRa.receive();    
}

public:
    void begin(){
        throttle.attach(THROTTLE_PIN, 1000, 2000);
        left_aileron.attach(AILERON_LEFT_PIN);
        right_aileron.attach(AILERON_RIGHT_PIN);
        rudder.attach(RUDDER_PIN);
        elevator.attach(ELEVATOR_PIN);
        nose_wheel.attach(NOSE_WHEEL_PIN);
        throttle.writeMicroseconds(1000);
        delay(3000);
        left_aileron.write(120);
        right_aileron.write(88);
        rudder.write(100);
        elevator.write(105);
        nose_wheel.write(90);
        aes.setKey(key, 16);
        lastValidPacket = millis();
    }
    void run() {
        Input packet;
        if (!receive(packet)) {
            // failsafe: اگر مدت زیادی سیگنالی نیومد، گاز رو ببند
            if (millis() - lastValidPacket > FAILSAFE_MS) {
                throttle.writeMicroseconds(1000);
            }
            return;
        }
        Serial.print("Throttle = ");
        Serial.println(packet.throttle);

        int up = -10;
        int down = -6;
        if(packet.throttle > 525){
            throttle.writeMicroseconds(map(packet.throttle, 525, 1024, 1000, 2000));
        }
        else{
            throttle.writeMicroseconds(1000);
        }
        if(packet.roll > 512){
            left_aileron.write(map(packet.roll, 512, 1024, 120, 140) - down);
            right_aileron.write(map(packet.roll, 512, 1024, 88, 140) - up);
        }
        else if(packet.roll < 512){
            left_aileron.write(map(packet.roll, 512, 0, 120, 70) - down);
            right_aileron.write(map(packet.roll, 512, 0, 88, 54) - up);
        }
        if(packet.yaw > 512){
            rudder.write(map(packet.yaw, 512, 1024, 100, 70));
            nose_wheel.write(map(packet.yaw, 512, 1024, 90, 110));
        }
        else if(packet.yaw < 512){
            rudder.write(map(packet.yaw, 512, 0, 100, 130));
            nose_wheel.write(map(packet.yaw, 512, 0, 90, 70));
        }
        if(packet.pitch > 512){
            elevator.write(map(packet.pitch, 512, 1024, 105, 150));
        }
        else if(packet.pitch < 512){
            elevator.write(map(packet.pitch, 512, 0, 105, 50));
        }
    }
};
Receiver receiver;
void setup() {
    LoRa.setPins(SS, RST, DIO0);
    Serial.begin(115200);
    pinMode(PC13, OUTPUT);
    digitalWrite(PC13, 0);
    while (!LoRa.begin(433E6))
    {
        digitalWrite(PC13, 0);
        delay(1000);
        digitalWrite(PC13, 1);
        delay(500);
    }

    LoRa.setSpreadingFactor(7);       // SF8 -> SF7
    LoRa.setSignalBandwidth(500E3);   // 250kHz -> 500kHz
    LoRa.setTxPower(20, PA_OUTPUT_PA_BOOST_PIN);
    LoRa.setCodingRate4(5);
    LoRa.setOCP(140);
    LoRa.enableCrc();

    receiver.begin();
}
void loop() {
receiver.run();
}
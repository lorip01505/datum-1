// APEX | Protocollo radio comune a radio (TX) e ricevente (RX).
// Pacchetti ESP-NOW unicast, con firma, versione e CRC16. Valori servo in microsecondi.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace apex {

constexpr uint16_t kMagic = 0x5841;         // "AX"
constexpr uint8_t kVersion = 2;
constexpr uint8_t kChannel = 6;             // canale Wi-Fi fisso, uguale sui due lati
constexpr uint32_t kControlPeriodMs = 20;   // 50 Hz
constexpr uint32_t kTelemetryEvery = 5;     // la RX risponde ogni 5 pacchetti: 10 Hz
constexpr uint32_t kBindWindowMs = 10000;   // la RX accetta un nuovo abbinamento solo nei primi 10 s
constexpr uint16_t kNeutralUs = 1500;
constexpr uint16_t kMinUs = 1000;
constexpr uint16_t kMaxUs = 2000;

// Corsa dello sterzo, dai fori del CAD: oltre 18,4 gradi di squadretta (sospensione tutta estesa) il tirante della
// ruota interna si allinea al fusello e lo sterzo si blocca. Servo LD-20MG: 180 gradi tra 500 e 2500 us, 0,09 gradi/us.
constexpr uint16_t kSteerTravelUs = 165;    // il 100 % del menu: 14,9 gradi per lato
constexpr uint16_t kSteerLimitUs = 185;     // fermo: 16,7 gradi per lato, qualunque valore ci sia nel menu
constexpr uint16_t kSteerTrimMaxUs = 100;   // il trim centra la squadretta: 20 passi da 5 us
constexpr uint16_t kSteerMinUs = kNeutralUs - kSteerTrimMaxUs - kSteerLimitUs;
constexpr uint16_t kSteerMaxUs = kNeutralUs + kSteerTrimMaxUs + kSteerLimitUs;

enum class PacketType : uint8_t { Control = 1, Telemetry = 2, Bind = 3, BindAck = 4 };

enum ControlFlags : uint8_t {
    kFlagArmed = 1 << 0,        // gas abilitato
    kFlagFsSteerHold = 1 << 1,  // in failsafe lo sterzo resta fermo (altrimenti al centro)
    kFlagEscCalibration = 1 << 2,
};

enum class RxState : uint8_t { Waiting = 0, Ok = 1, Failsafe = 2 };

#pragma pack(push, 1)
struct Header {
    uint16_t magic;
    uint8_t version;
    uint8_t type;
};

struct ControlPacket {
    Header h;
    uint32_t seq;
    uint32_t txMicros;       // rimandato indietro dalla RX per misurare la latenza
    uint16_t steerUs;
    uint16_t throttleUs;
    uint16_t fsThrottleUs;   // gas in failsafe (neutro o leggero freno)
    uint8_t fsTimeout10ms;   // tempo senza pacchetti prima del failsafe, in decine di ms
    uint8_t flags;
    uint16_t crc;
};

struct TelemetryPacket {
    Header h;
    uint32_t seqEcho;
    uint32_t txMicrosEcho;
    uint16_t packMv;         // tensione LiPo dell'auto
    int8_t rssi;             // dBm misurati dalla RX sui pacchetti della radio
    uint8_t rxPerSecond;     // pacchetti validi ricevuti nell'ultimo secondo (attesi 50)
    uint16_t failsafeCount;
    uint16_t uptimeS;
    uint8_t state;           // RxState
    uint8_t reserved;
    uint16_t crc;
};

struct BindPacket {
    Header h;
    uint8_t mac[6];          // MAC di chi trasmette
    uint32_t nonce;
    uint16_t crc;
};
#pragma pack(pop)

static_assert(sizeof(ControlPacket) == 22, "formato ControlPacket");
static_assert(sizeof(TelemetryPacket) == 24, "formato TelemetryPacket");
static_assert(sizeof(BindPacket) == 16, "formato BindPacket");

uint16_t crc16(const void *data, size_t length);

template <typename T>
inline void seal(T &packet, PacketType type) {
    packet.h.magic = kMagic;
    packet.h.version = kVersion;
    packet.h.type = uint8_t(type);
    packet.crc = crc16(&packet, sizeof(T) - sizeof(uint16_t));
}

template <typename T>
inline bool valid(const T &packet, PacketType type) {
    return packet.h.magic == kMagic && packet.h.version == kVersion && packet.h.type == uint8_t(type) &&
           packet.crc == crc16(&packet, sizeof(T) - sizeof(uint16_t));
}

}  // namespace apex

// APEX | Test sul PC della parte comune (g++). Nessun hardware coinvolto.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apex_mixer.h"
#include "apex_protocol.h"

using namespace apex;

static int failures = 0;
static int checks = 0;

static void check(bool ok, const char *what) {
    ++checks;
    if (!ok) {
        ++failures;
        printf("FALLITO: %s\n", what);
    }
}

static bool near(float a, float b, float tol) {
    return fabsf(a - b) <= tol;
}

int main() {
    // CRC-16/CCITT-FALSE su "123456789" = 0x29B1
    check(crc16("123456789", 9) == 0x29B1, "crc16 vettore di riferimento");

    ControlPacket p{};
    p.seq = 42;
    p.steerUs = 1500;
    p.throttleUs = 1500;
    seal(p, PacketType::Control);
    check(valid(p, PacketType::Control), "pacchetto sigillato valido");
    check(!valid(p, PacketType::Telemetry), "tipo sbagliato rifiutato");
    p.throttleUs = 2000;
    check(!valid(p, PacketType::Control), "pacchetto alterato rifiutato (CRC)");

    Settings s;
    defaults(s);
    check(!sanitize(s), "valori di fabbrica gia' nei limiti");
    check(settingsCrc(s) == s.crc, "crc impostazioni di fabbrica");

    // normalizzazione a tre punti, anche con verso invertito
    check(near(normalize(1900, 300, 1900, 3700, 0), 0.0f, 1e-6f), "centro = 0");
    check(near(normalize(3700, 300, 1900, 3700, 0), 1.0f, 1e-6f), "fine destra = +1");
    check(near(normalize(300, 300, 1900, 3700, 0), -1.0f, 1e-6f), "fine sinistra = -1");
    check(near(normalize(300, 3700, 1900, 300, 0), 1.0f, 1e-6f), "verso invertito = +1");
    check(near(normalize(4095, 300, 1900, 3700, 0), 1.0f, 1e-6f), "oltre corsa limitato");
    check(normalize(1930, 300, 1900, 3700, 0.03f) == 0.0f, "zona morta");

    // expo: estremi invariati, centro piu' dolce con expo positivo
    check(near(expo(1.0f, 30), 1.0f, 1e-6f) && near(expo(-1.0f, 30), -1.0f, 1e-6f), "expo estremi");
    check(fabsf(expo(0.2f, 30)) < 0.2f, "expo positivo addolcisce");
    check(fabsf(expo(0.2f, -30)) > 0.2f, "expo negativo rende pronto");
    float prev = -2.0f;
    bool mono = true;
    for (int i = -100; i <= 100; ++i) {
        const float v = expo(i / 100.0f, -100);
        mono = mono && v >= prev;
        prev = v;
    }
    check(mono, "expo monotono anche a -100");

    // sterzo: esempio della schermata (IN -18 %, expo 30, D/R 85, fine corsa SX 92, trim +2)
    s.stTrim = 2;
    s.stRate = 85;
    s.stEpLeft = 92;
    SteerOut st = steer(s, -0.18f);
    check(near(st.percent, -10.0f, 0.2f), "sterzo -18 % -> uscita -10 %");
    check(st.us == 1494, "sterzo -18 % -> 1494 us");
    s.stReverse = 1;
    check(steer(s, -0.18f).us > 1510, "inversione sterzo");

    // corsa: di fabbrica tutto volantino vale il 100 %, cioe' 165 us attorno al centro
    defaults(s);
    check(steer(s, 1.0f).us == 1665 && steer(s, -1.0f).us == 1335, "di fabbrica 165 us per lato");
    // fermo: nessuna combinazione del menu supera 185 us dal centro corretto col trim (blocco a 18,4 gradi = 204 us)
    int widest = 0;
    bool inside = true;
    for (int trim = -20; trim <= 20; ++trim) {
        for (int rate = 20; rate <= 100; rate += 5) {
            for (int ep = 50; ep <= 120; ep += 2) {
                for (int in = -10; in <= 10; ++in) {
                    s.stTrim = int8_t(trim);
                    s.stRate = uint8_t(rate);
                    s.stEpLeft = s.stEpRight = uint8_t(ep);
                    const int us = steer(s, in / 10.0f).us;
                    const int away = abs(us - (int(kNeutralUs) + trim * 5));
                    widest = away > widest ? away : widest;
                    inside = inside && us >= int(kSteerMinUs) && us <= int(kSteerMaxUs);
                }
            }
        }
    }
    check(widest == int(kSteerLimitUs), "il menu non supera mai il fermo dello sterzo");
    check(widest * 0.09f < 18.4f, "il fermo viene prima del blocco dei tiranti");
    check(inside, "sterzo nei limiti assoluti");
    defaults(s);

    // gas: disarmato = neutro
    ThrottleState ts;
    check(throttle(s, 1.0f, 0.02f, ts, false).us == 1500, "disarmato: neutro");
    // RACE senza rampa: tutto gas = 2000 us
    s.mode = ModeRace;
    ts = ThrottleState{};
    check(throttle(s, 1.0f, 0.02f, ts, true).us == 2000, "RACE tutto gas 2000 us");
    // SPORT limite 75 % con rampa 100 ms: dopo 20 ms non oltre il 20 %
    s.mode = ModeSport;
    ts = ThrottleState{};
    ThrottleOut t = throttle(s, 1.0f, 0.02f, ts, true);
    check(t.gasPercent <= 20.0f + 1e-3f, "rampa limita la salita");
    for (int i = 0; i < 20; ++i) {
        t = throttle(s, 1.0f, 0.02f, ts, true);
    }
    check(near(t.gasPercent, 75.0f, 0.01f), "SPORT si ferma al limite 75 %");
    check(t.us == 1875, "75 % gas -> 1875 us");
    t = throttle(s, 0.0f, 0.02f, ts, true);
    check(t.us == 1500 && t.gasPercent == 0.0f, "rilascio immediato");
    // freno 60 %: tutto freno = 1500 - 300 = 1200 us
    t = throttle(s, -1.0f, 0.02f, ts, true);
    check(t.us == 1200 && near(t.brakePercent, 60.0f, 0.01f), "freno 60 % -> 1200 us");

    // failsafe
    check(failsafeThrottleUs(s) == 1500, "failsafe neutro");
    s.fsBrake = 30;
    check(failsafeThrottleUs(s) == 1350, "failsafe freno 30 %");

    // sanitize
    s.stRate = 0;
    s.fsTimeoutMs = 5000;
    check(sanitize(s) && s.stRate == 20 && s.fsTimeoutMs == 1000, "sanitize riporta nei limiti");

    // batteria
    check(liionPercent(4200) == 100 && liionPercent(3300) == 0, "percentuale batteria estremi");
    check(liionPercent(3930) > 60 && liionPercent(3930) < 75, "3,93 V circa 70 %");

    printf("%d controlli, %d falliti\n", checks, failures);
    return failures == 0 ? 0 : 1;
}

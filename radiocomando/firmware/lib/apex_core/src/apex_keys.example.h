// DATUM-1 radiocomando (nome di lavoro APEX) | Chiavi ESP-NOW.
// MODELLO: copia questo file come "apex_keys.h" nella stessa cartella e scegli due chiavi tue.
// Ogni chiave deve avere esattamente 16 caratteri. Usa le stesse chiavi sulla radio e sulla
// ricevente e ricarica SIA la radio SIA la ricevente. "apex_keys.h" è escluso da git (.gitignore):
// non pubblicare mai le chiavi vere.
#pragma once
#include <stdint.h>

namespace apex {
static const uint8_t kPmk[16] = {'C', 'A', 'M', 'B', 'I', 'A', 'M', 'I', '-', 'P', 'M', 'K', '-', '0', '0', '1'};
static const uint8_t kLmk[16] = {'C', 'A', 'M', 'B', 'I', 'A', 'M', 'I', '-', 'L', 'M', 'K', '-', '0', '0', '1'};
}  // namespace apex

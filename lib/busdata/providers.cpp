#include "providers.h"
#include <cstring>

// New providers with a known protocol: add a row here and ship an update. First row is the default.
static const Provider PROVIDERS[] = {
    {"kvg-kiel", "KVG Kiel", Protocol::HAFAS, "https://nahsh.hafas.cloud/gate"},
    {"cvag-chemnitz", "CVAG Chemnitz", Protocol::EFA, "https://efa.vvo-online.de/VMSSL3/"},
    {"vrr", "VRR (Bochum, Dortmund, Essen …)", Protocol::EFA, "https://efa.vrr.de/vrr/"},
};

int providerCount() { return sizeof PROVIDERS / sizeof PROVIDERS[0]; }
const Provider& providerAt(int i) { return PROVIDERS[i >= 0 && i < providerCount() ? i : 0]; }

const Provider& providerById(const char* id) {
  for (const Provider& p : PROVIDERS)
    if (id && !strcmp(p.id, id)) return p;
  return PROVIDERS[0];
}

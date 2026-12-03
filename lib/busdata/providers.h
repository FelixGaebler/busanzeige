#pragma once

enum class Protocol { HAFAS, EFA };

struct Provider {
  const char* id;
  const char* name;
  Protocol protocol;
  const char* endpoint;  // HAFAS: mgate URL; EFA: base URL ending in '/'
};

int providerCount();
const Provider& providerAt(int i);
const Provider& providerById(const char* id);  // unknown/empty -> providerAt(0)

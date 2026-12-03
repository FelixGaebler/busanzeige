#pragma once

struct Manifest {
  char version[16];
  char url[256];
  char md5[33];
};

bool parseManifest(const char* json, Manifest& out);  // false: missing fields, md5 not 32 hex, url not https://
int compareVersions(const char* a, const char* b);    // <0, 0, >0 on numeric MAJOR.MINOR.PATCH; suffixes ignored

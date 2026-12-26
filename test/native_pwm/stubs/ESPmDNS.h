#pragma once
#include <string>
struct FakeMDNS {
  int beginCalls=0, serviceCalls=0;
  bool beginOK=true;
  std::string hostname, service, protocol;
  int port=0;
  bool begin(const char* name) { ++beginCalls; hostname=name; return beginOK; }
  void addService(const char* name,const char* proto,int p) {
    ++serviceCalls; service=name; protocol=proto; port=p;
  }
};
inline FakeMDNS MDNS;

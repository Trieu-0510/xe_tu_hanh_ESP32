#include <iostream>
#include <stdexcept>
#include "AppConfig.h"
#include "WifiService.h"
#include <WiFi.h>
#include <ESPmDNS.h>

unsigned long fakeTime=0;
int fakeStationCount=0;
FakeWifi WiFi;
int passed=0;
unsigned long millis() { return fakeTime; }
void check(bool valid,const char* name) {
  if (!valid) throw std::runtime_error(name);
  ++passed; std::cout << "PASS: " << name << '\n';
}
int main() {
  try {
    WifiService service;
    service.begin();
    check(WiFi.modeValue==WIFI_AP && !WiFi.sleep,"SoftAP mode with Wi-Fi sleep disabled");
    check(WiFi.configCalls==1 && WiFi.apCalls==1 && WiFi.ssid==AppConfig::AP_SSID,"Configure and start vehicle AP once");
    check(WiFi.ip.toString()=="192.168.4.1" && WiFi.gateway.toString()=="192.168.4.1" && WiFi.subnet.toString()=="255.255.255.0","Fixed AP address and subnet");
    check(WiFi.channel==6 && !WiFi.hidden && WiFi.maxClients==4,"Expected AP settings");
    service.update();
    check(MDNS.beginCalls==0,"No mDNS restart while no stations");
    fakeStationCount=1; service.update();
    check(MDNS.beginCalls==1 && MDNS.serviceCalls==1 && MDNS.hostname=="xetuhanh" && MDNS.service=="http" && MDNS.protocol=="tcp" && MDNS.port==AppConfig::HTTP_PORT,"Publish mDNS on first station");
    service.update();
    fakeStationCount=0; service.update();
    fakeStationCount=1; service.update();
    check(MDNS.beginCalls==1 && MDNS.serviceCalls==1 && WiFi.apCalls==1,"Reconnect does not restart AP or mDNS");
    fakeStationCount=0; WiFi=FakeWifi{}; MDNS=FakeMDNS{};
    WifiService retry; retry.begin();
    MDNS.beginOK=false; fakeStationCount=1; retry.update();
    check(MDNS.beginCalls==1 && MDNS.serviceCalls==0,"Failed mDNS does not advertise a service");
    fakeStationCount=0; retry.update(); MDNS.beginOK=true; fakeStationCount=1; retry.update();
    check(MDNS.beginCalls==2 && MDNS.serviceCalls==1,"Retry mDNS on next station connection");
    std::cout << "PASS: " << passed << " native SoftAP checks\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "FAILED: " << error.what() << '\n'; return 1;
  }
}

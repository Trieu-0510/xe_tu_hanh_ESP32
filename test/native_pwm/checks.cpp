#include <array>
#include <iostream>
#include <stdexcept>
#include "AppConfig.h"
#include "MotorService.h"
#include "SafetyService.h"
#include <WiFi.h>

unsigned long fakeTime=0;
int fakeStationCount=1;
FakeWifi WiFi;
std::array<uint32_t,40> duties{};
std::array<bool,40> attached{};
int failedPin=-1;
int passed=0;
unsigned long millis() { return fakeTime; }
void delay(unsigned long ms) { fakeTime+=ms; }
void delayMicroseconds(unsigned int) {}
unsigned long pulseIn(uint8_t, uint8_t, unsigned long) { return 0; }
void pinMode(uint8_t, uint8_t) {}
void digitalWrite(uint8_t pin, uint8_t value) { duties[pin]=value; }
bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t bits) {
  const bool servo = pin==AppConfig::PIN_SERVO;
  if (pin==failedPin || (servo ? (freq!=AppConfig::SERVO_PWM_FREQ || bits!=AppConfig::SERVO_PWM_RES) : (freq!=AppConfig::MOTOR_PWM_FREQUENCY || bits!=AppConfig::MOTOR_PWM_RESOLUTION))) return false;
  attached[pin]=true; return true;
}
bool ledcDetach(uint8_t pin) { attached[pin]=false; return true; }
bool ledcWrite(uint8_t pin, uint32_t duty) {
  if (!attached[pin]) throw std::runtime_error("PWM write to unattached pin");
  duties[pin]=duty; return true;
}
void check(bool okay, const char* name) {
  if (!okay) throw std::runtime_error(name);
  ++passed; std::cout << "PASS: " << name << '\n';
}
bool output(uint32_t a,uint32_t b,uint32_t c,uint32_t d) {
  return duties[12]==a && duties[14]==b && duties[27]==c && duties[26]==d;
}
int main() {
  try {
    MotorService motor;
    check(motor.begin() && output(0,0,0,0),"PWM initialization leaves all motors stopped");
    check(motor.getSpeedPercent()==85,"Default PWM is 85 percent");
    motor.execute('F');
    check(output(217,0,217,0),"Forward uses correct active pins at 85 percent");
    motor.setSpeed(40);
    check(output(102,0,102,0) && motor.getCurrentCommand()=='F',"Reducing speed preserves direction and lowers duty");
    motor.execute('B'); check(output(0,102,0,102),"Reverse uses correct PWM pins");
    motor.execute('L'); check(output(102,0,0,102) && motor.getCurrentCommand()=='L',"Left turn matches corrected physical motor mapping");
    motor.execute('R'); check(output(0,102,102,0) && motor.getCurrentCommand()=='R',"Right turn matches corrected physical motor mapping");
    motor.setSpeed(100); check(output(0,255,255,0),"100 percent preserves corrected turn direction");
    motor.stop(); check(output(0,0,0,0),"Stop immediately removes PWM from every motor pin");
    motor.setSpeed(60); check(output(0,0,0,0) && motor.getCurrentCommand()=='S',"Changing speed while stopped cannot start motors");
    motor.execute('F'); motor.setSpeed(0);
    check(output(0,0,0,0) && motor.getCurrentCommand()=='S',"Zero percent stops motors");
    motor.setSpeed(85);
    SafetyService safety(motor);
    check(safety.begin() && safety.apply('F'),"Safety controller starts with valid movement");
    check(safety.status().sensorAvailable,"Servo initialization enables sensor service");
    fakeTime+=AppConfig::CMD_TIMEOUT_MS+1;
    safety.setSpeed(40);
    check(output(0,0,0,0) && safety.status().failsafe,"Speed adjustment after timeout cannot restart movement");
    safety.apply('F'); fakeStationCount=0; safety.setSpeed(60);
    check(output(0,0,0,0) && safety.status().failsafe,"Speed adjustment on lost WiFi leaves motors stopped");
    check(!safety.setSpeed(101),"Safety rejects PWM percentages above 100");
    fakeStationCount=1;
    check(safety.status().speedPercent==60,"Telemetry reports configured PWM percent");
    // Simulate a fresh device and failure attaching the third PWM output.
    attached.fill(false); duties.fill(0); failedPin=27;
    MotorService failedMotor;
    check(!failedMotor.begin() && output(0,0,0,0),"PWM initialization failure keeps output pins low");
    check(!attached[12] && !attached[14],"Initialization failure releases attached PWM channels");
    std::cout << "PASS: " << passed << " native PWM and failsafe checks\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "FAILED: " << error.what() << '\n'; return 1;
  }
}

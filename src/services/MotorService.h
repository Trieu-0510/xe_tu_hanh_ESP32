/*===========================
  Giao diện động cơ và trạng thái lệnh, mức PWM hiện tại
=============================*/
#ifndef MOTOR_SERVICE_H
#define MOTOR_SERVICE_H

#include <Arduino.h>

class MotorService {
public:
  bool begin();
  void setSpeed(uint8_t percent);
  uint8_t getSpeedPercent() const;
  void execute(char cmd);
  void moveForward();
  void moveBackward();
  void turnLeft();
  void turnRight();
  void stop();
  char getCurrentCommand() const;

private:
  char currentCmd_ = 'S';
  uint8_t speedPercent_ = 0;
  uint8_t attachedCount_ = 0;
  void detachPwm();
  void writePins(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4);
};

#endif

#ifndef TURNOUTDRIVER_H
#define TURNOUTDRIVER_H

#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>

class TurnoutDriver {
  private:
    Adafruit_PWMServoDriver* pca;
    int chStraight;
    int chDiverge;
    int pulseDuration;
    unsigned long pulseStart;
    int activeChannel;
    bool _straight;

  public:
    TurnoutDriver(Adafruit_PWMServoDriver* pca_ptr, int chS, int chD, int pulse = 300) {
        pca = pca_ptr;
        chStraight = chS;
        chDiverge = chD;
        pulseDuration = pulse;
        pulseStart = 0;
        activeChannel = -1;
        _straight = true;
    }

    void begin() {
        pca->setPWM(chStraight, 0, 0);
        pca->setPWM(chDiverge, 0, 0);
    }

    bool isBusy() { return activeChannel != -1; }
    bool isStraight() { return _straight; }

    void commandStraight() {
        if (activeChannel != -1) return;
        pca->setPWM(chStraight, 0, 4095);
        activeChannel = chStraight;
        pulseStart = millis();
        _straight = true;
    }

    void commandDiverge() {
        if (activeChannel != -1) return;
        pca->setPWM(chDiverge, 0, 4095);
        activeChannel = chDiverge;
        pulseStart = millis();
        _straight = false;
    }

    void update() {
        if (activeChannel != -1 && (millis() - pulseStart >= (unsigned long)pulseDuration)) {
            pca->setPWM(activeChannel, 0, 0);
            activeChannel = -1;
        }
    }
};

#endif

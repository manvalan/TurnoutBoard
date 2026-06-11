#ifndef MUXREADER_H
#define MUXREADER_H

#include <Arduino.h>

class MuxReader {
  private:
    int pinS0, pinS1, pinS2, pinS3;
    int pinSIG, pinEN;

  public:
    // en = -1 se il pin EN e' collegato a GND (mux sempre abilitato)
    MuxReader(int s0, int s1, int s2, int s3, int sig, int en = -1) {
        pinS0 = s0; pinS1 = s1; pinS2 = s2; pinS3 = s3;
        pinSIG = sig; pinEN = en;
    }

    void begin() {
        pinMode(pinS0, OUTPUT);
        pinMode(pinS1, OUTPUT);
        pinMode(pinS2, OUTPUT);
        pinMode(pinS3, OUTPUT);
        pinMode(pinSIG, INPUT_PULLDOWN);
        if (pinEN >= 0) {
            pinMode(pinEN, OUTPUT);
            digitalWrite(pinEN, LOW);
        }
    }

    bool readChannel(int ch) {
        if (ch < 0 || ch > 15) return false;
        digitalWrite(pinS0, ch & 0x01);
        digitalWrite(pinS1, (ch >> 1) & 0x01);
        digitalWrite(pinS2, (ch >> 2) & 0x01);
        digitalWrite(pinS3, (ch >> 3) & 0x01);
        delayMicroseconds(5);
        return digitalRead(pinSIG);
    }
};

#endif

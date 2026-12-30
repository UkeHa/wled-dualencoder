#pragma once

#include "wled.h"

/*
 * Project Halo 2 - Dual KY-040 Rotary Encoder Usermod for WLED v16.0.1+
 *
 * Entwickelt für: ABC! WLED Controller V43 (ESP32-WROOM-32E) + WS2812E + 2x KY-040
 * v1.3.0: Linker Long-Press schaltet den Effektemodus um; rechts kurzer Klick nur Weiß/Farbe.
 *         Standard-Pins Links CLK/DT/SW=21/23/22, Rechts=26/17/25.
 *
 * Bedienung:
 *   Regler 1 (Links - Helligkeit):
 *     - Drehen:       Helligkeit stufenlos regeln
 *     - Kurzer Klick: Lampe Ein / Aus
 *     - Langer Klick: Effektemodus umschalten
 *
 *   Regler 2 (Rechts - Farbtemperatur / Farbe / Effekte / Presets):
 *     - Drehen (Modus 0 - Standard): Farbtemperatur 2000K (Warmweiß) bis 6500K (Kaltweiß)
 *     - Drehen (Modus 1):            Farbkreis (HSV Hue 0..360°)
 *     - Drehen (Modus 2):            WLED-Effekt wechseln
 *     - Kurzer Klick:                Weißmodus / Farbmodus umschalten
 *     - Im Effektemodus:             Drehen wechselt WLED-Effekte
 *     - Langer Klick (>= 700 ms):    Nächstes WLED-Preset (1..maxPresets) laden
 */

namespace Halo2EncISR {
  struct IsrData {
    volatile int8_t  clkPin    = -1;
    volatile int8_t  dtPin     = -1;
    volatile uint8_t prevAB    = 0;
    volatile int32_t rawDelta  = 0;
  };

  static IsrData isr1;
  static IsrData isr2;

  static const int8_t QUAD_TABLE[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
  };

  static void IRAM_ATTR handleEdge(IsrData& d) {
    if (d.clkPin < 0 || d.dtPin < 0) return;
    uint8_t currAB = ((uint8_t)digitalRead(d.clkPin) << 1) | (uint8_t)digitalRead(d.dtPin);
    uint8_t idx = (d.prevAB << 2) | currAB;
    int8_t step = QUAD_TABLE[idx];
    d.prevAB = currAB;
    d.rawDelta += step;
  }

  static void IRAM_ATTR isrEnc1() { handleEdge(isr1); }
  static void IRAM_ATTR isrEnc2() { handleEdge(isr2); }
}

class Halo2DualEncoderUsermod : public Usermod {
  private:
    // --- Konfiguration (über WLED Web-UI änderbar) ---
    bool enabled = true;

    // Regler 1 (Links: Helligkeit & Ein/Aus)
    int8_t enc1ClkPin = 21;
    int8_t enc1DtPin  = 23;
    int8_t enc1SwPin  = 22;
    bool   enc1Invert = false;

    // Regler 2 (Rechts: Farbtemp / Farbe / Effekt / Presets)
    int8_t enc2ClkPin = 26;
    int8_t enc2DtPin  = 17;
    int8_t enc2SwPin  = 25;
    bool   enc2Invert = false;

    // Schrittweiten & Verhalten
    uint8_t  briStep     = 10;    // Helligkeitsschritt pro Rasterung (1..32)
    uint16_t kelvinStep  = 150;   // Kelvin-Schritt pro Rasterung (50..500)
    uint8_t  detentDiv   = 4;     // Flanken pro Rasterung (Standard KY-040: 4, Half-Step: 2)
    uint8_t  maxPresets  = 5;     // Anzahl Presets für langen Klick auf Regler 2

    // --- Interner Zustand ---
    bool initDone = false;

    struct ButtonState {
      bool     pressed   = false;
      bool     longFired = false;
      uint32_t downMs    = 0;
      uint32_t lastDebMs = 0;
      int32_t  remainder = 0;
    };
    ButtonState st1;
    ButtonState st2;

    // Modus für Regler 2: 0 = Farbtemperatur (Kelvin), 1 = Farbton (Hue), 2 = Effekt
    uint8_t  rightMode     = 0;
    uint8_t  previousRightMode = 0;
    uint16_t currentKelvin = 3200; // Startwert Warmweiß
    uint16_t currentHue    = 0;    // 0..359 Grad
    uint8_t  currentPreset = 1;

    static const char _name[];

    static void configureInputPin(int8_t pin) {
      if (pin < 0) return;
      #if defined(ARDUINO_ARCH_ESP32)
        if (pin >= 34 && pin <= 39) {
          pinMode(pin, INPUT);
        } else {
          pinMode(pin, INPUT_PULLUP);
        }
      #else
        pinMode(pin, INPUT_PULLUP);
      #endif
    }

    bool allocateSinglePin(int8_t& pin) {
      if (pin < 0) return false;
      if (!PinManager::allocatePin(pin, false, PinOwner::UM_Unspecified)) {
        pin = -1;
        return false;
      }
      configureInputPin(pin);
      return true;
    }

    void detachAllInterrupts() {
      if (Halo2EncISR::isr1.clkPin >= 0) detachInterrupt(digitalPinToInterrupt(Halo2EncISR::isr1.clkPin));
      if (Halo2EncISR::isr1.dtPin  >= 0) detachInterrupt(digitalPinToInterrupt(Halo2EncISR::isr1.dtPin));
      if (Halo2EncISR::isr2.clkPin >= 0) detachInterrupt(digitalPinToInterrupt(Halo2EncISR::isr2.clkPin));
      if (Halo2EncISR::isr2.dtPin  >= 0) detachInterrupt(digitalPinToInterrupt(Halo2EncISR::isr2.dtPin));
      Halo2EncISR::isr1.clkPin = -1;
      Halo2EncISR::isr1.dtPin  = -1;
      Halo2EncISR::isr2.clkPin = -1;
      Halo2EncISR::isr2.dtPin  = -1;
    }

    void deallocateAllPins() {
      detachAllInterrupts();
      int8_t pins[6] = { enc1ClkPin, enc1DtPin, enc1SwPin, enc2ClkPin, enc2DtPin, enc2SwPin };
      for (uint8_t i = 0; i < 6; i++) {
        if (pins[i] >= 0) {
          PinManager::deallocatePin(pins[i], PinOwner::UM_Unspecified);
        }
      }
    }

    void initPins() {
      allocateSinglePin(enc1ClkPin);
      allocateSinglePin(enc1DtPin);
      allocateSinglePin(enc1SwPin);
      allocateSinglePin(enc2ClkPin);
      allocateSinglePin(enc2DtPin);
      allocateSinglePin(enc2SwPin);

      // Interrupts für Regler 1
      if (enc1ClkPin >= 0 && enc1DtPin >= 0) {
        Halo2EncISR::isr1.clkPin   = enc1ClkPin;
        Halo2EncISR::isr1.dtPin    = enc1DtPin;
        Halo2EncISR::isr1.prevAB   = ((uint8_t)digitalRead(enc1ClkPin) << 1) | (uint8_t)digitalRead(enc1DtPin);
        Halo2EncISR::isr1.rawDelta = 0;
        st1.remainder = 0;
        attachInterrupt(digitalPinToInterrupt(enc1ClkPin), Halo2EncISR::isrEnc1, CHANGE);
        attachInterrupt(digitalPinToInterrupt(enc1DtPin),  Halo2EncISR::isrEnc1, CHANGE);
      }

      // Interrupts für Regler 2
      if (enc2ClkPin >= 0 && enc2DtPin >= 0) {
        Halo2EncISR::isr2.clkPin   = enc2ClkPin;
        Halo2EncISR::isr2.dtPin    = enc2DtPin;
        Halo2EncISR::isr2.prevAB   = ((uint8_t)digitalRead(enc2ClkPin) << 1) | (uint8_t)digitalRead(enc2DtPin);
        Halo2EncISR::isr2.rawDelta = 0;
        st2.remainder = 0;
        attachInterrupt(digitalPinToInterrupt(enc2ClkPin), Halo2EncISR::isrEnc2, CHANGE);
        attachInterrupt(digitalPinToInterrupt(enc2DtPin),  Halo2EncISR::isrEnc2, CHANGE);
      }
    }

    // Liest akkumulierte Rasterungen atomar aus dem ISR-Zähler
    int32_t consumeDetents(Halo2EncISR::IsrData& d, ButtonState& st, bool invert) {
      noInterrupts();
      int32_t delta = d.rawDelta;
      d.rawDelta = 0;
      interrupts();

      if (delta == 0) return 0;

      st.remainder += delta;
      int32_t div = (detentDiv < 1) ? 1 : (int32_t)detentDiv;
      int32_t detents = st.remainder / div;
      st.remainder = st.remainder % div;

      return invert ? -detents : detents;
    }

    // Taster auswerten: 0 = nichts, 1 = kurzer Klick, 2 = langer Klick
    uint8_t readButtonEvent(int8_t swPin, ButtonState& st, bool allowLongPress) {
      if (swPin < 0) return 0;
      uint32_t now = millis();
      bool isDown = (digitalRead(swPin) == LOW);

      if (isDown && !st.pressed && (now - st.lastDebMs > 50)) {
        st.pressed   = true;
        st.longFired = false;
        st.downMs    = now;
        st.lastDebMs = now;
      } else if (isDown && st.pressed && allowLongPress && !st.longFired && (now - st.downMs >= 700)) {
        st.longFired = true;
        return 2; // Langer Klick
      } else if (!isDown && st.pressed && (now - st.lastDebMs > 50)) {
        st.pressed   = false;
        st.lastDebMs = now;
        if (!st.longFired) {
          return 1; // Kurzer Klick
        }
      }
      return 0;
    }

    void notifyWled() {
      stateUpdated(CALL_MODE_BUTTON);
      updateInterfaces(CALL_MODE_BUTTON);
    }

    // --- Aktionen Regler 1 (Helligkeit) ---
    void handleLeftTurn(int32_t steps) {
      int32_t newBri = (int32_t)bri + (steps * (int32_t)briStep);
      if (newBri < 0)   newBri = 0;
      if (newBri > 255) newBri = 255;

      bri = (uint8_t)newBri;
      if (bri > 0) briLast = bri;
      notifyWled();
    }

    void handleLeftClick() {
      toggleOnOff();
      notifyWled();
    }

    void handleLeftLongClick() {
      if (rightMode == 2) {
        rightMode = previousRightMode;
      } else {
        previousRightMode = rightMode;
        rightMode = 2;
      }
    }

    // Hilfsfunktion: Farbe auf alle selektierten Segmente (oder Hauptsegment) anwenden
    void setActiveColor(uint8_t r, uint8_t g, uint8_t b, bool forceStatic) {
      uint32_t c = RGBW32(r, g, b, 0);
      bool anySelected = false;
      for (uint8_t i = 0; i < strip.getSegmentsNum(); i++) {
        Segment& seg = strip.getSegment(i);
        if (seg.isActive() && seg.isSelected()) {
          seg.colors[0] = c;
          if (forceStatic) seg.setMode(FX_MODE_STATIC);
          anySelected = true;
        }
      }
      if (!anySelected) {
        Segment& mainSeg = strip.getMainSegment();
        mainSeg.colors[0] = c;
        if (forceStatic) mainSeg.setMode(FX_MODE_STATIC);
      }
      if (forceStatic) effectCurrent = FX_MODE_STATIC;
      if (bri == 0) bri = (briLast > 0) ? briLast : 128;
      notifyWled();
    }

    // --- Aktionen Regler 2 (Farbtemperatur / Farbe / Effekt / Presets) ---
    void applyKelvin(uint16_t k) {
      byte rgb[4] = { 255, 255, 255, 0 };
      colorKtoRGB(k, rgb);
      setActiveColor(rgb[0], rgb[1], rgb[2], true);
    }

    void applyHue(uint16_t hueDeg) {
      uint16_t h = hueDeg % 360;
      uint8_t region = h / 60;
      uint8_t rem = (uint8_t)(((h % 60) * 255) / 60);
      uint8_t r = 0, g = 0, b = 0;
      switch (region) {
        case 0: r = 255;       g = rem;       b = 0;         break;
        case 1: r = 255 - rem; g = 255;       b = 0;         break;
        case 2: r = 0;         g = 255;       b = rem;       break;
        case 3: r = 0;         g = 255 - rem; b = 255;       break;
        case 4: r = rem;       g = 0;         b = 255;       break;
        default:r = 255;       g = 0;         b = 255 - rem; break;
      }
      setActiveColor(r, g, b, false);
    }

    void handleRightTurn(int32_t steps) {
      if (rightMode == 0) {
        int32_t nextK = (int32_t)currentKelvin + (steps * (int32_t)kelvinStep);
        if (nextK < 2000) nextK = 2000;
        if (nextK > 6500) nextK = 6500;
        currentKelvin = (uint16_t)nextK;
        applyKelvin(currentKelvin);
      } else if (rightMode == 1) {
        int32_t nextH = ((int32_t)currentHue + (steps * 10)) % 360;
        if (nextH < 0) nextH += 360;
        currentHue = (uint16_t)nextH;
        applyHue(currentHue);
      } else {
        uint16_t totalFx = strip.getModeCount();
        if (totalFx > 0) {
          int32_t nextFx = ((int32_t)effectCurrent + steps) % (int32_t)totalFx;
          if (nextFx < 0) nextFx += totalFx;
          effectCurrent = (uint8_t)nextFx;
          bool anySelected = false;
          for (uint8_t i = 0; i < strip.getSegmentsNum(); i++) {
            Segment& seg = strip.getSegment(i);
            if (seg.isActive() && seg.isSelected()) {
              seg.setMode(effectCurrent);
              anySelected = true;
            }
          }
          if (!anySelected) {
            strip.getMainSegment().setMode(effectCurrent);
          }
          if (bri == 0) bri = (briLast > 0) ? briLast : 128;
          notifyWled();
        }
      }
    }

    void handleRightShortClick() {
      if (rightMode == 2) {
        rightMode = (previousRightMode + 1) % 2;
        previousRightMode = rightMode;
      } else {
        rightMode = (rightMode + 1) % 2;
        previousRightMode = rightMode;
      }
      if (rightMode == 0) {
        applyKelvin(currentKelvin);
      } else if (rightMode == 1) {
        applyHue(currentHue);
      }
    }

    void handleRightLongClick() {
      if (maxPresets == 0) return;
      currentPreset++;
      if (currentPreset > maxPresets) currentPreset = 1;
      applyPreset(currentPreset, CALL_MODE_BUTTON);
    }

  public:
    void setup() override {
      initPins();
      initDone = true;
    }

    void loop() override {
      if (!enabled || !initDone) return;

      // Regler 1 (Links: Helligkeit & Ein/Aus)
      int32_t d1 = consumeDetents(Halo2EncISR::isr1, st1, enc1Invert);
      if (d1 != 0) handleLeftTurn(d1);

      uint8_t b1 = readButtonEvent(enc1SwPin, st1, true);
      if (b1 == 1)      handleLeftClick();
      else if (b1 == 2) handleLeftLongClick();

      // Regler 2 (Rechts: Farbtemp / Farbe / Effekt / Presets)
      int32_t d2 = consumeDetents(Halo2EncISR::isr2, st2, enc2Invert);
      if (d2 != 0) handleRightTurn(d2);

      uint8_t b2 = readButtonEvent(enc2SwPin, st2, true);
      if (b2 == 1)      handleRightShortClick();
      else if (b2 == 2) handleRightLongClick();
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top["enabled"]        = enabled;
      top["enc1-clk-pin"]   = enc1ClkPin;
      top["enc1-dt-pin"]    = enc1DtPin;
      top["enc1-sw-pin"]    = enc1SwPin;
      top["enc1-invert"]    = enc1Invert;
      top["enc2-clk-pin"]   = enc2ClkPin;
      top["enc2-dt-pin"]    = enc2DtPin;
      top["enc2-sw-pin"]    = enc2SwPin;
      top["enc2-invert"]    = enc2Invert;
      top["bri-step"]       = briStep;
      top["kelvin-step"]    = kelvinStep;
      top["detent-div"]     = detentDiv;
      top["max-presets"]    = maxPresets;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      if (top.isNull()) return false;

      if (initDone) {
        deallocateAllPins();
      }

      enabled     = top["enabled"]      | enabled;
      enc1ClkPin  = top["enc1-clk-pin"] | enc1ClkPin;
      enc1DtPin   = top["enc1-dt-pin"]  | enc1DtPin;
      enc1SwPin   = top["enc1-sw-pin"]  | enc1SwPin;
      enc1Invert  = top["enc1-invert"]  | enc1Invert;
      enc2ClkPin  = top["enc2-clk-pin"] | enc2ClkPin;
      enc2DtPin   = top["enc2-dt-pin"]  | enc2DtPin;
      enc2SwPin   = top["enc2-sw-pin"]  | enc2SwPin;
      enc2Invert  = top["enc2-invert"]  | enc2Invert;
      briStep     = constrain((int)(top["bri-step"]    | briStep),    1, 32);
      kelvinStep  = constrain((int)(top["kelvin-step"] | kelvinStep), 50, 500);
      detentDiv   = constrain((int)(top["detent-div"]  | detentDiv),  1, 4);
      maxPresets  = constrain((int)(top["max-presets"] | maxPresets), 0, 50);

      // Migrate the swapped defaults used by the first Halo2 firmware builds,
      // and the pin mapping shipped in the immediately preceding build.
      if (enc1ClkPin == 17 && enc1DtPin == 25 && enc1SwPin == 26 &&
          enc2ClkPin == 21 && enc2DtPin == 22 && enc2SwPin == 23) {
        enc1ClkPin = 21;
        enc1DtPin  = 23;
        enc1SwPin  = 22;
        enc2ClkPin = 26;
        enc2DtPin  = 17;
        enc2SwPin  = 25;
      } else if (enc1ClkPin == 21 && enc1DtPin == 22 && enc1SwPin == 23 &&
                 enc2ClkPin == 17 && enc2DtPin == 25 && enc2SwPin == 26) {
        enc1DtPin  = 23;
        enc1SwPin  = 22;
        enc2ClkPin = 26;
        enc2DtPin  = 17;
        enc2SwPin  = 25;
      }

      if (initDone) {
        initPins();
      }
      return true;
    }

    uint16_t getId() override {
      return USERMOD_ID_UNSPECIFIED;
    }
};

const char Halo2DualEncoderUsermod::_name[] PROGMEM = "Halo2DualEncoder";

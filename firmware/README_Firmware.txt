WLED 16.1.0 – ABC! WLED Controller V43 – Dual KY-040

Firmware
  WLED_16.1.0_ABC_Halo2_DualEncoder.bin
  Target: klassischer ESP32, 4 MB Flash, WLAN (ohne Ethernet-Adapter)
  WLED-Basis: offizielles Release 16.0.1

Bedienung
  Links, GPIO 21/22/23:
    Drehen       Helligkeit dimmen/erhöhen
    Kurz drücken Licht an/aus
    Lang drücken Effektemodus an/aus
  Rechts, GPIO 17/25/26:
    Kurz drücken Weißmodus/Farbmodus umschalten
    Drehen       Weißmodus: Farbtemperatur wärmer/kälter (ca. 2000–6500 K)
                 Farbmodus: durch den Farbkreis
                 Effektemodus: durch die WLED-Effekte
    Lang drücken Nächstes gespeichertes Preset

Der Weißmodus erzeugt Weißtöne als RGB-Farbmischung. Für adressierbare RGB-LEDs ist das passend; ein dedizierter CCT-/Warmweißkanal wird nicht separat angesteuert.

Installation per OTA
  1. Vor dem Update nach Möglichkeit unter Config → Security & Updates ein Backup der Konfiguration erstellen.
  2. Config → Security & Updates → Manual OTA Update öffnen.
  3. WLED_16.1.0_ABC_Halo2_DualEncoder.bin auswählen und Update starten.
  4. Nach dem Neustart unter Config → Usermods → Halo2DualEncoder kontrollieren:
       Enc1: CLK 21, DT 23, SW 22
       Enc2: CLK 26, DT 17, SW 25
     Die Firmware migriert die früher vertauschte Standardbelegung automatisch.
  5. Bei anderer Drehrichtung im Usermod enc1-invert bzw. enc2-invert aktivieren.

Beide KY-040 an 3V3 und GND betreiben, nicht an 5V. Die GPIOs des ESP32 sind nicht 5-V-tolerant.

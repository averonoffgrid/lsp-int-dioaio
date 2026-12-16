# LSP-INT firmware

Własny moduł I/O RS485 Modbus RTU (Arduino Leonardo / ATmega32U4 — wskazanie dokumentacji i kodu). Repozytorium przeznaczone do prywatnego rozwoju. Licencja znajduje się w pliku LICENSE dodanym w repozytorium.

## Struktura

- `firmware/LSP_INT/LSP_INT.ino` — aktualna wersja v1.4.0, baza rozwojowa z 1.3V4. Otwórz ten plik w Arduino IDE, wybierz Arduino Leonardo.
- `firmware/LSP_INT/src/` — oryginalne biblioteki lokalne.
- `archive/LSP_INT_1.3V3/` — oryginalna V3.
- `archive/LSP_INT + PID/` — eksperymentalna wersja PID; nie używać do sterowania pompą bez napraw i testów.
- `docs/original/` — oryginalna dokumentacja V4 (ODT); wcześniejsze dokumenty są w archiwach.
- `docs/modbus-map-v4.csv` — mapa adresów z kodu, w tym wpisy nieobsługiwane.
- `docs/review-pl.md` — audyt statyczny i plan integracji.
- `docs/original-sha256.txt` — kontrola integralności wszystkich 41 plików z ZIP (liczba zależna od manifestu).

## Aktualna wersja — v1.4.0

Modbus RTU **19200 8N2, slave 24**. Wersja testowa komunikacji. [Instrukcja kompilacji i testu](docs/release-v1.4.0.md). Mapa rejestrów i funkcje I/O są niezmienione; R124 zwraca 19200. Oryginał zachowany w tagu `original-1.3V4`. Manifest SHA256 opisuje pliki oryginalnego importu, nie zmodyfikowane pliki bieżącej wersji.

## Stan bazowy (oryginalna 1.3V4)

1.3V4: adres 24, 9600 8N1 (Serial1.begin(BAUDRATE)), DE D4, SOFT_DATE 3122. V3: adres 35. Kod źródłowy zachowany bajt w bajt. Zależności: Arduino AVR core, OneWire, DallasTemperature, EEPROM, Wire; PID_v1 tylko w archiwum PID. Nie dostarczono wersji zależności ani plików binarnych. Nie przeprowadzono kompilacji ani testu sprzętowego.

## Bezpieczeństwo

Oryginalny firmware odtwarza stany wyjść z EEPROM, nie ma potwierdzonego watchdogu komunikacyjnego ani bezpiecznego stanu po utracie mastera. Nie podłączać obciążeń wykonawczych pompy przed zmianami i testami. Triaki 230 V / 1 A według opisu właściciela, niezweryfikowane schematem. Niezależne zabezpieczenia ciśnienia, przepływu i temperatury pozostają wymagane. Nie używać triaków do bezpośredniego zasilania obciążeń przekraczających ich dopuszczalne parametry, szczególnie indukcyjnych.

Tagi: `original-pid`, `original-1.3V3`, `original-1.3V4`. `main` zawiera v1.4.0. Kolejny etap: watchdog i fail-safe oraz poprawki pomiarów. Dotychczasowe ryzyka EEPROM i stanów wyjść pozostają do rozwiązania.

## FW 3123 — measurement correction (main)

Install AVERON ESP32 package v0.5.2 before uploading this firmware, because older masters require FW 3122. R123 now reports 3123. Same slave 24, 19200 8N2, pinout, EEPROM layout, AO and AI mapping. DS18B20 registers 64–79 use signed Celsius × 8, missing sentinel 0x8000; based on getTempC(), independent of getTemp() fixed-point representation. Counter words R84–98 are calculated from unsigned 32-bit counter/divider, avoiding AVR int truncation; divider 10000 remains valid at boot. R126 remains signed Celsius × 10. Reset ROM behavior is unchanged: clear then restart physical module for discovery. No change to EEPROM output restoration, watchdog, per-pulse EEPROM wear or PCF handling. Arduino compilation and bench test pending; disconnect all output loads.

# LSP-INT firmware

Własny moduł I/O RS485 Modbus RTU (Arduino Leonardo / ATmega32U4 — wskazanie dokumentacji i kodu). Repozytorium przeznaczone do prywatnego rozwoju. Nie nadano nowej licencji.

## Struktura

- `firmware/LSP_INT/LSP_INT.ino` — oryginalna 1.3V4, baza rozwojowa. Otwórz ten plik w Arduino IDE, wybierz Arduino Leonardo.
- `firmware/LSP_INT/src/` — oryginalne biblioteki lokalne.
- `archive/LSP_INT_1.3V3/` — oryginalna V3.
- `archive/LSP_INT + PID/` — eksperymentalna wersja PID; nie używać do sterowania pompą bez napraw i testów.
- `docs/original/` — oryginalna dokumentacja V4 (ODT); wcześniejsze dokumenty są w archiwach.
- `docs/modbus-map-v4.csv` — mapa adresów z kodu, w tym wpisy nieobsługiwane.
- `docs/review-pl.md` — audyt statyczny i plan integracji.
- `docs/original-sha256.txt` — kontrola integralności wszystkich 41 plików z ZIP (liczba zależna od manifestu).

## Stan bazowy

1.3V4: adres 24, 9600 8N1 (Serial1.begin(BAUDRATE)), DE D4, SOFT_DATE 3122. V3: adres 35. Kod źródłowy zachowany bajt w bajt. Zależności: Arduino AVR core, OneWire, DallasTemperature, EEPROM, Wire; PID_v1 tylko w archiwum PID. Nie dostarczono wersji zależności ani plików binarnych. Nie przeprowadzono kompilacji ani testu sprzętowego.

## Bezpieczeństwo

Oryginalny firmware odtwarza stany wyjść z EEPROM, nie ma potwierdzonego watchdogu komunikacyjnego ani bezpiecznego stanu po utracie mastera. Nie podłączać obciążeń wykonawczych pompy przed zmianami i testami. Triaki 230 V / 1 A według opisu właściciela, niezweryfikowane schematem. Niezależne zabezpieczenia ciśnienia, przepływu i temperatury pozostają wymagane. Nie używać triaków do bezpośredniego zasilania obciążeń przekraczających ich dopuszczalne parametry, szczególnie indukcyjnych.

Tagi: `original-pid`, `original-1.3V3`, `original-1.3V4`. `main` zawiera import i dokumentację, bez zmian firmware. Kolejny etap: 19200 8N2 oraz fail-safe i poprawki pomiarów, w osobnej gałęzi rozwojowej.

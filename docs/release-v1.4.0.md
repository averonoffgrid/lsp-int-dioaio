# LSP-INT v1.4.0 — AVERON RS485

Data: 2026-12-16. Wersja testowa komunikacji, wywodząca się z oryginalnej 1.3V4.

## Zmiany

- Serial1: 19200 baud, 8 bitów danych, bez parzystości, 2 bity stopu (SERIAL_8N2); slave 24 (0x18), DE/RE D4.
- ModbusSlave: czas połowy znaku zaokrąglany w górę dla 11 bitów/znak (287 us przy 19200); nominalne t1.5 = 861 us, t3.5 = 2009 us. Granice ramek i początek odpowiedzi stosują t3.5; zwolnienie DE po zakończeniu nadawania zachowuje dotychczasowe oczekiwanie t1.5. Zegar micros() ma typ uint32_t zgodny z AVR; odejmowanie odporne na przepełnienie.
- Dodatkowa kontrola adresu przed wywołaniem callbacków (ignorowanie obcych adresów, dotychczasowy broadcast zachowany). W AVERON nie używać broadcastu do sterowania.
- Niezmienione: addresses.h, EEPROM, przypisania pinów, obsługa DI/AI/AO, triaków, czujników DS18B20 i PCF8575, callbacki rejestrów, biblioteki peryferiów. SOFT_DATE zachowuje pierwotną wartość 3122 dla zgodności. R124 zwraca teraz 19200 zamiast 9600.
- To nie jest pełna modernizacja parsera RTU: przerwy mierzone są przez odpytywanie bufora Stream, nie przez znacznik czasu każdego odebranego bajtu. Nie deklarujemy formalnej zgodności czasowej ani sprzętowej przed testami.

## Kompilacja w Arduino IDE

Na komputerze z wcześniejszym lokalnym klonem:
```bash
cd /d/Pobrane/lsp-int-dioaio
git pull --ff-only origin main
```
Otwórz firmware/LSP_INT/LSP_INT.ino w Arduino IDE; nie kopiuj samego .ino (wymagany katalog src i LSP_INT.h). Wybierz Arduino AVR Boards > Arduino Leonardo (jeśli rzeczywiście taki bootloader ma moduł), właściwy port USB. Zewnętrzne biblioteki: OneWire (Paul Stoffregen), DallasTemperature (Miles Burton); Wire i EEPROM są częścią Arduino AVR Boards. Zachowaj używane wcześniej wersje bibliotek, jeśli są dostępne. Wersja DallasTemperature może wpływać na skalowanie odczytów getTemp(); nie zmieniono tej logiki. Wybierz Verify, następnie Upload. Brak kompilacji i testu sprzętowego w trakcie przygotowania tej wersji.

## Próba komunikacji — QModMaster

Odłącz rzeczywiste obciążenia triaków i AO przed zasileniem oraz programowaniem. Oryginalny kod odtwarza wyjścia z EEPROM; nie wprowadzono jeszcze watchdogu ani fail-safe. Do testu użyj jednego mastera USB-RS485, LSP-INT bez CAREL i bez Kamami jako drugiego mastera.

- RTU, 19200, 8N2, slave 24, adresy zero-based.
- FC03, adres 123, ilość 3: oczekiwane [3122, 19200, 24] (jeżeli odczyt poprawny).
- FC01, adres 9, ilość 5: stany DI (aktywne niskim stanem). Porównaj zmianę wejścia z odczytem.
- FC03, adres 82, ilość 2: AI raw (dotychczasowe skalowanie).
- FC03, adres 64, ilość 16: temperatury DS18B20 w oryginalnym formacie.
- Najpierw odczyt, potem test zapisu tylko z odłączonymi odbiornikami, po potwierdzeniu stabilnej komunikacji. Nie wywołuj resetu fabrycznego.

Zachowaj logi TX/RX i wyniki. Docelowo KAmod jest jedynym masterem; CAREL ID 1 i LSP-INT ID 24. Wersja Kamami nie została w tym etapie zmieniona.

## Powrót do oryginału

Tag original-1.3V4 zawiera niezmienione źródła. Można pobrać ZIP tego taga lub użyć oddzielnego lokalnego katalogu (git worktree add ../lsp-int-v4 original-1.3V4). Nie nadpisuj lokalnych modyfikacji.

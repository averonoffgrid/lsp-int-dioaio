# Audyt statyczny LSP-INT 1.3V4

Źródła: oryginalne pliki .ino, src/addresses.h, definitions.h, SENSOR_handler.cpp, ModbusSlave.cpp, inputs_handler.cpp oraz dokumentacja 1.03. Nie jest to certyfikacja ani test sprzętowy.

## Integracja z AVERON

KAmod ESP32-C3 DIN: master, CAREL: slave 1, LSP-INT: slave 24 (V4) na wspólnej magistrali 19200 8N2. V4 aktualnie 9600 8N1. Zmienić BAUDRATE na 19200 i Serial1.begin(BAUDRATE, SERIAL_8N2); slave.begin(BAUDRATE) pozostaje, ale lokalna biblioteka liczy pół znaku jako 5e6/baud (10 bitów), wymaga dostosowania do 11 bitów i przeglądu rozróżnienia t1.5/t3.5. Przy 19200 8N2 t1.5=859.4 µs, t3.5=2005.2 µs. Odczyt FC01 i FC03; zapis FC05/06/15/16; FC02/04 brak zarejestrowanych callbacków. Nie używać broadcastu do sterowania. Jedna kolejka mastera, rozdzielone adresy, odpytywanie w krótkich blokach.

## Rejestry i czujniki

- DS18B20: 16 slotów ROM, 8 bajtów każdy (EEPROM od bajtu 200), 64 holding registers 0–63; temperatury 64–79. V4 wykrywa przy starcie, zachowuje indeksy znanych adresów, usuwanie przez coils 29–45. Konwersja inicjowana co ok. 1 s, odczyt na żądanie. Nie ma gwarancji 16 urządzeń dla dowolnej topologii/długości przewodów.
- `getTemp()/16` i test `0xE480` są zależne od wersji biblioteki. W wariancie getTemp w 1/128 °C wynik jest 8 jednostek/°C (krok 0,125 °C); wersji zależności nie podano. W nowej wersji preferować jawne getTempC, sprawdzanie błędów i flagę ważności/znacznik wieku. Nie interpretować 0xFFFF jako poprawnej temperatury.
- AO 80–81, 0..1000, PWM 0..255; AI 82–83 surowy ADC, dokumentacja deklaruje 0..1000, kod nie skaluje ADC 0..1023. Kalibracja sprzętowa wymagana.
- Liczniki 84–98, trójki H/L/dzielnik. `int` na AVR ma 16 bitów — rzutowanie przed >>16 błędne. Liczniki zboczy opadających; debounce zakomentowany, zapis EEPROM na każdym impulsie. Wymaga poprawy przed przepływomierzami impulsowymi.
- PCF8575 99–122, osiem adresów 0x20–0x27. W pętli `pins_direction = pcf8575_read(...) << 16` nie jest prawidłowym odczytem kierunku z 16-bitowego ekspandera. Oddzielić maskę kierunku i stan wyjść, obsłużyć błędy I2C.
- Diagnostyka 123–126: wersja 3122, baud, adres, temperatura MCU.
- Coils 0–3 triaki (aktywne LOW na pinie), 4–8 reset liczników, 9–13 DI, 14–28 zdefiniowane bez callbacku, 29–44 usuwanie DS, 45 usuń wszystkie, 46 reset fabryczny.

## Priorytety przed podłączeniem obciążeń

1. Bezpieczny start: triaki OFF, AO bezpieczna wartość; nie odtwarzać stanu wykonawczego z EEPROM. W aktualnej wersji nawet niezainicjalizowany wpis triaka (FFFF) jest traktowany jako ON. Zapobiec impulsowi przy inicjalizacji pinów, zweryfikować schemat sprzętowy.
2. Watchdog komunikacji i master heartbeat/lease, bezpieczne zachowanie po utracie linku; niezależne zabezpieczenia. Stan bezpieczny dobierany do urządzenia wykonawczego (np. pompa obiegowa może wymagać wybiegu).
3. Jawne limity adresów i wartości, poprawne wyjątki Modbus zamiast STATUS_OK dla nieobsługiwanych rejestrów; ochrona przed broadcastem i nieautoryzowanymi zapisami w architekturze.
4. Stabilne odczyty DS, cache, ważność pomiaru, odrębne testy podłączenia i awarii. Sprawdzić czasy pętli z 16 czujnikami i I2C.
5. Liczniki 32-bit, debounce, trwałość EEPROM, AO/AI kalibracja, PCF naprawa.
6. PID zostawić w KAmod; stary wariant PID ma błędy: `Input = sensors.getAddress(...)` zwraca bool, nie temperaturę; dzielenie całkowite przez 100 przed rzutowaniem niszczy ułamki, triaki sterowane przez `if(gap)` zamiast wyjścia PID; analogowe wyjście nie ma jawnej konwersji skali. Nie uruchamiać tej wersji z obciążeniami.

## Testy następnej wersji

Najpierw odłączone obciążenia, sam LSP: odczyt wszystkich grup, zmiana wyjść pod kontrolą miernika, przerwanie RS485 i restart, awaria/odpięcie DS, pomiar licznika, następnie wspólna magistrala z CAREL i logi CRC. Nie podłączać sprężarki lub urządzeń sieciowych do testów programistycznych. Bez zmian w oryginalnym kodzie na etapie importu.

Zewnętrzne odniesienia: https://www.modbus.org/docs/Modbus_over_serial_line_V1.pdf ; https://github.com/milesburton/Arduino-Temperature-Control-Library (API zależne od wersji).

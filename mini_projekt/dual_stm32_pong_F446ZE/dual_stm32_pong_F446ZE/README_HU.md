# Dual-STM32 Pong – NUCLEO-F446ZE (STM32F446ZET6)

Ez a csomag két külön firmware-projektet tartalmaz: `Pong_Master` és `Pong_Slave`.
Mindkettő célhardvere NUCLEO-F446ZE, MCU: STM32F446ZET6, HAL, STM32CubeIDE.

## Fontos státusz

A csomag az alkalmazás forráskódját, a két szerepkörhöz tartozó CubeMX `.ioc` konfigurációt,
valamint a periféria-inicializálási mintakódot tartalmazza. A ST STM32CubeF4 HAL/CMSIS
csomagját és a CubeIDE által generált startup/linker/build fájlokat a telepített STM32CubeIDE
állítja elő a `.ioc` megnyitása és kódgenerálás során. Ezért a ZIP nem állítja, hogy a két
projektet a felhasználó gépén, az adott CubeIDE/HAL verzióval már lefordította vagy hardveren
ellenőrizte.

## 1. Hardver és kiosztás

| Funkció | MCU pin | Nucleo-144 csatlakozó/jelölés | Beállítás |
|---|---|---|---|
| Potméter csúszka | PA3 | CN9 A0 | ADC1_IN3, 0–3.3 V |
| OLED SCL | PB8 | CN7 D15 | I2C1_SCL |
| OLED SDA | PB9 | CN7 D14 | I2C1_SDA |
| UART TX | PD5 | CN9 D53 | USART2_TX |
| UART RX | PD6 | CN9 D52 | USART2_RX |
| Táp | 3V3 | CN8 3V3 | OLED és potméter |
| Föld | GND | CN8/CN9 GND | közös föld |

A PB8/PB9 a NUCLEO-F446ZE Arduino-kompatibilis I2C1 lábai. Az I2C1 400 kHz-re van állítva;
ha a kijelző vagy a vezetékek nem stabilak, állítsd 100 kHz-re. Az OLED I2C cím alapértéke
0x3C (a HAL számára balra shiftelt 0x78); egyes modulok 0x3D címet használnak.

A USART2 PD5/PD6 kiosztást választottuk. Ez elkerüli, hogy a kommunikáció a PA9/PA10
lábakhoz és az USB funkciókhoz kötődjön. A NUCLEO-F446ZE kézikönyvében PD5/PD6 szerepel
USART2_TX/USART2_RX-ként.

### Potenciométer (mindkét panel)

- egyik szélső láb: 3V3
- másik szélső láb: GND
- középső (csúszka): PA3 / A0

Csak 0–3.3 V tartományú jelet adj az ADC bemenetre. Ne kösd a csúszkát 5 V-ra.

### OLED (mindkét panel)

- VCC: 3V3 (a kijelzőmodul specifikációját ellenőrizd)
- GND: GND
- SCL: PB8 / D15
- SDA: PB9 / D14

Az I2C vonalakhoz a modulon legyen megfelelő felhúzó ellenállás 3.3 V-ra; ha nincs,
megfelelő külső felhúzás szükséges. A modul 5 V-os táp-kompatibilitása nem jelenti automatikusan,
hogy az I2C logikai szintjei 5 V-tűrők.

### Panel–panel UART

| Master | Slave |
|---|---|
| PD5 / USART2_TX | PD6 / USART2_RX |
| PD6 / USART2_RX | PD5 / USART2_TX |
| GND | GND |

A két panel GND-jét össze kell kötni. TX és RX keresztbe kötendő. Mindkét panelt külön USB
kábellel lehet programozni/táplálni; ne kösd össze a két 5 V tápágat.

## 2. CubeIDE létrehozás

1. STM32CubeIDE-ben nyisd meg a `Pong_Master/Pong_Master.ioc` fájlt.
2. Ha a firmware-csomag hiányzik, telepítsd az STM32CubeF4 MCU package-et a CubeIDE beépített
   Firmware Package Manageréből.
3. Ellenőrizd, hogy az MCU STM32F446ZET6 / LQFP144, a pinek PA3, PB8, PB9, PD5, PD6.
4. Generate Code.
5. A generált projektben tartsd meg a ZIP `Core/Src/main.c`, `Core/Src/stm32f4xx_hal_msp.c`,
   `Core/Src/stm32f4xx_it.c` és `Core/Inc` fájljait, vagy illeszd be a mintakódot a CubeMX által
   létrehozott megfelelő USER CODE blokkokba. Ne legyen két `main()` vagy két IRQ handler.
6. Add hozzá a `Core/Src/pong_app`, `Core/Src/pong_drivers`, `Core/Src/pong_platform`
   könyvtárakat a projekt include/source útvonalaihoz, ha a CubeIDE nem veszi fel automatikusan.
7. A `Pong_Master` projektben a `Core/Inc/pong_role.h` már `PONG_ROLE_MASTER` szerepet állít be.
8. Ugyanezt végezd el a `Pong_Slave/Pong_Slave.ioc` fájllal. A Slave szerep `PONG_ROLE_SLAVE`.
9. Buildeld a két projektet külön, majd töltsd fel a megfelelő panelre.

A CubeMX által generált `stm32f4xx_it.c` fájlban pontosan egy `USART2_IRQHandler()` legyen,
amely meghívja a `HAL_UART_IRQHandler(&huart2)` függvényt. A mellékelt IRQ minta ezt tartalmazza.
A HAL UART receive interrupt miatt az USART2 NVIC engedélyezése is szükséges; ezt az MSP kód végzi.

## 3. Játékműködés

- Master: olvassa a saját ADC bemenetét, fogadja a Slave ütőpozícióját, futtatja a fizikát,
  pontozást és az 5 másodperces újraindítást.
- Slave: elküldi a saját ütőpozícióját, fogadja a teljes játékállapotot, rajzolja a jobb nézetet.
- UART: 115200 baud, 8N1; 6 bájtos input és 13 bájtos state csomag, CRC-8/ATM.
- Kijelző: 128x64, SSD1306, I2C1.
- Közös pálya: 256x64; a labda x=127/128 határnál vált kijelzőt.
- 5 pontnál Winner/Loser képernyő; 5000 ms múlva 0–0 új mérkőzés.

## 4. Első bekapcsolási teszt

1. Először csak az egyik panelt teszteld: OLED indul-e, látható-e a kezdőképernyő.
2. Ellenőrizd a potméter teljes útját: az ütőnek a kijelző teljes magasságában mozognia kell.
3. Ellenőrizd a két panel közötti TX/RX keresztkötést és közös GND-t.
4. Mindkét panelt külön-külön programozd a helyes szerepkörrel.
5. Kapcsold be mindkettőt; a Master a hiteles játékállapot-forrás.

Ha nincs kép: ellenőrizd az OLED címét (0x3C/0x3D), a PB8/PB9 bekötést és a felhúzókat.
Ha nincs UART: ellenőrizd PD5↔PD6 keresztkötést, közös GND-t, 115200 8N1 beállítást.

## 5. Host oldali tesztek

Linux/macOS vagy Windows GCC környezetben:

```sh
./tests/run_host_tests.sh
```

A host teszt a hardverfüggetlen protokollt, ADC-szűrőt és játékmotort vizsgálja. Ez nem helyettesíti
a CubeIDE célhardveres buildet és a fizikai paneltesztet.

## 6. Ismert korlátok / következő finomítások

- Az SSD1306 teljes 1024 bájtos framebuffer-frissítése blokkoló I2C átvitelt használ. Ha a játék
  láthatóan akadozik, következő lépés a részleges frissítés vagy I2C DMA.
- Az OLED cím 0x3C alapérték; a konkrét modul címét ellenőrizni kell.
- A játékot először alacsonyabb sebességgel és tesztpályán érdemes kipróbálni; a tényleges
  mechanikai potenciométer-tartományhoz szükség lehet az ADC leképezés finomhangolására.

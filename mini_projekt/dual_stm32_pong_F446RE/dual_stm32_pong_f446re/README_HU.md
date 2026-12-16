# Dual NUCLEO-F446RE Pong – STM32CubeIDE csomag

Ez a csomag két külön firmware-projektet tartalmaz: `Pong_Master` és `Pong_Slave`.
Mindkettő STM32F446RE (NUCLEO-F446RE), STM32 HAL, SSD1306 128x64 I2C OLED,
PA0 potenciométer ADC és USART1 UART kapcsolat konfigurációjára készült.

## 1. Hardver és lábkiosztás

| Funkció | STM32 láb | Nucleo Arduino jelölés | Megjegyzés |
|---|---|---|---|
| Potenciométer 1/2 csúszka | PA0 / ADC1_IN0 | A0 | 0–3,3 V |
| OLED SCL | PB8 / I2C1_SCL | D15 | I2C1, AF4 |
| OLED SDA | PB9 / I2C1_SDA | D14 | I2C1, AF4 |
| UART TX | PA9 / USART1_TX | D8 | AF7 |
| UART RX | PA10 / USART1_RX | D2 | AF7 |
| Táp | 3V3 | 3V3 | OLED és potenciométer |
| Föld | GND | GND | Közös föld |

A két Nucleo panelen ugyanaz a bekötés ismétlődik. A két panel között:

- Master D8 (PA9, TX) → Slave D2 (PA10, RX)
- Slave D8 (PA9, TX) → Master D2 (PA10, RX)
- Master GND ↔ Slave GND

**Ne kösd össze a két panel 3V3 kimenetét.** Mindkét panelt külön USB-ről tápláld,
és csak a GND-t, valamint a keresztbe kötött UART jeleket kösd össze.

A potenciométer két szélső lába 3V3 és GND, a középső (csúszka) PA0/A0.
Ne adj 5 V-ot az ADC bemenetre.
Az OLED VCC-jét 3V3-ra kösd, ha a modul ezt támogatja; az I2C felhúzóellenállások
feszültsége is maradjon 3,3 V.

Az SSD1306 I2C cím alapértelmezésben 0x3C (7 bites cím; a HAL hívásban 0x78).
Ha a modul 0x3D címen működik, módosítsd a `SSD1306_I2C_ADDR` makrót a
`Core/Inc/ssd1306.h` fájlban mindkét projektben.

## 2. CubeIDE projektek létrehozása

A két projekt mappájában található `.ioc` konfiguráció STM32F446RE MCU-t, ADC1,
I2C1 és USART1 perifériákat állít be. A forrásfájlok mellett a CubeMX által generált
STM32 HAL/CMSIS csomagot a telepített STM32CubeF4 firmware-csomag biztosítja.

1. Indítsd el az STM32CubeIDE-t.
2. Nyisd meg/importáld a `Pong_Master/Pong_Master.ioc` fájlt CubeMX konfigurációként.
3. Válaszd az STM32CubeIDE toolchaint, majd generáld le a kódot.
4. A kódgenerálás után másold vissza a projekt `Templates/` mappájából a
   `main.c` fájlt a `Core/Src/` mappába, a `main.h` fájlt a `Core/Inc/` mappába,
   valamint a `stm32f4xx_hal_msp.c` fájlt a `Core/Src/` mappába. Ezek a sablonok
   tartalmazzák a projekt tényleges inicializálását és GPIO alternate-function beállításait.
5. Ellenőrizd, hogy a `Core/Src/pong_app`, `Core/Src/pong_drivers` és
   `Core/Src/pong_platform` mappák is a projektben vannak. Ha az `.ioc` külön új projektet
   hozott létre, másold át ezeket a mappákat is.
6. A C compiler include path beállításaihoz add hozzá:
   - `${workspace_loc:/${ProjName}/Core/Inc}`
   - `${workspace_loc:/${ProjName}/Core/Src/pong_app}`
   - `${workspace_loc:/${ProjName}/Core/Src/pong_drivers}`
   - `${workspace_loc:/${ProjName}/Core/Src/pong_platform}`
7. Ismételd meg a lépéseket a `Pong_Slave/Pong_Slave.ioc` fájllal.
8. A két projektet külön-külön buildeld, majd töltsd fel a megfelelő panelre.

A projektben a szerepkör már be van állítva a `Core/Inc/pong_role.h` fájlban:
- Master: `PONG_ROLE_MASTER`
- Slave: `PONG_ROLE_SLAVE`

A szerepköröket ne cseréld fel és ne definiáld egyszerre.

## 3. Perifériakonfiguráció

- MCU: STM32F446RET6
- Órajel: HSI 16 MHz → PLL 84 MHz
- ADC1: 12 bit, PA0 / ADC_CHANNEL_0, szoftveres indítás
- I2C1: PB8/PB9, 400 kHz
- USART1: PA9/PA10, 115200 baud, 8-N-1
- UART vétel: bájtonkénti interrupt (`HAL_UART_Receive_IT`)
- OLED: SSD1306 128×64, 0x3C I2C cím

A `main.c` tartalmazza a perifériák inicializálását; a `stm32f4xx_hal_msp.c` állítja be a GPIO alternate-function lábakat és engedélyezi a perifériaórákat. CubeMX generálás után ezt a fájlt is másold vissza a csomagból.
A CubeMX által generált startup, linker script, CMSIS és HAL fájlok szükségesek a tényleges
STM32 buildhez; ezeket a telepített STM32CubeF4 csomagból a CubeIDE állítja elő/használja.

## 4. Játékmenet

- Master szimulálja a 256×64 virtuális pályát.
- A Slave 16 ms-onként továbbítja a 2. játékos ütőpozícióját.
- A Master a játékállapotot 16 ms-onként továbbítja.
- A teljes OLED framebuffer I2C frissítése kb. 30 Hz-re van korlátozva, mert 1 KiB
  képadatot kell továbbítani; a játéklogika és UART frissítés ettől független.
- Az első 5 pontot elérő játékos nyer.
- A győztes kijelzőjén Winner + konfetti, a másik kijelzőn Loser jelenik meg.
- 5 másodperc után a pontszámok 0–0-ra állnak vissza.

## 5. Első bekapcsolás / hibakeresés

1. Először csak az egyik panel OLED-jét ellenőrizd. Ha üres, ellenőrizd a 3V3/GND/SCL/SDA
   bekötést és a 0x3C/0x3D címet.
2. Ellenőrizd, hogy a potenciométer PA0/A0 feszültsége 0–3,3 V között változik.
3. Kösd össze a két panel TX/RX vonalát keresztben és a GND-t.
4. Mindkét panelen azonos baud rate legyen: 115200, 8 adatbit, nincs paritás, 1 stopbit.
5. Először a Slave, majd a Master indítható; a vétel megszakításos, így a sorrend nem kritikus.
6. Ha az OLED modul 100 kHz-et igényel, az I2C ClockSpeed értékét 100000-re csökkentsd.

## 6. Megjegyzések

Ez a csomag board-specifikus forráskódot és CubeMX `.ioc` konfigurációkat tartalmaz.
A HAL/CMSIS gyártói könyvtárakat nem másolja a ZIP-be; a CubeIDE STM32CubeF4 telepítése
szükséges. A konkrét fizikai panelrevizió, OLED modul és kábelezés miatt az első élesztést
asztalon, fokozatosan végezd. A teljes hardveres működés csak a saját két panelen végzett
feltöltés és teszt után tekinthető igazoltnak.

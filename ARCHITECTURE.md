# Architecture

This repository holds small ESP-IDF applications for the ESP32 (WROOM 32 module). Each folder is its own project with its own
`CMakeLists.txt`. The main one is `environmental_data_recorder`: it reads a BME688 sensor and writes the values to an SD card.
How to install the tools and run the commands is in [README.md](README.md).

## Apps

| Folder | What the built code does | Interfaces |
|---|---|---|
| [environmental_data_recorder](#environmental_data_recorder) | Log 10 BME688 samples to an SD card | I2C, SPI |
| `microSD_Card_logger` | File and folder test on an SD card | SPI |
| `read_BME688` | Print BME688 values. Two extra sources: gas sample trainer and classifier | I2C, SPIFFS |
| `MLX90614` | Print ambient and object temperature | I2C |
| `lora_communication` | QwiicRF LoRa receiver (transmitter source also present) | I2C |
| `hc_sr04_ultrasonic_distance` | Measure distance | GPIO, MCPWM capture |
| `servo_motor` | Sweep a servo | MCPWM (LEDC variant present) |
| `hc05_bluetooth` | Print the bytes received from an HC-05 module | UART2 |
| `builtin_touch_sensor`, `touch_sensor_interrupt` | Read the internal touch pad | Touch pad, GPIO interrupt |
| `button_LED`, `LED_blink` | LED follows a button, LED blinks | GPIO |
| `wifi_time_sync_app` | Wi-Fi, SNTP time, small web page | Wi-Fi, HTTP, SNTP |
| `RTOS/basic_RTOS_multithreading`, `RTOS/RTOS_multithreading_with_mutex` | Button task and BME688 task | GPIO, I2C |
| `RTOS/other_multithreading_ex` | FreeRTOS examples started from a serial console | UART console |

`RTOS/RTOS_ex_2` contains only empty files and has no project `CMakeLists.txt`.

## Block diagrams

### environmental_data_recorder

```mermaid
flowchart TB
    subgraph ESP32
        APP["app_main<br/>environmental_data_recorder_app.cpp"]
        BL["bme688_lib<br/>class BME688"]
        BOSCH["bme68x<br/>Bosch driver"]
        SL["sdcard_lib<br/>class SDCard"]
        I2C["I2C driver, port 0"]
        FS["FAT file system on VFS<br/>mounted at /sdcard"]
        SPI["SDSPI host<br/>SPI2"]
        UART["UART0 log"]
    end
    SENSOR["BME688 sensor<br/>address 0x77"]
    CARD["SD card"]
    PC["PC serial monitor"]

    APP --> BL
    APP --> SL
    BL --> BOSCH
    BOSCH -->|"read, write, delay callbacks"| BL
    BL --> I2C
    I2C -->|"I2C 100 kHz<br/>SDA GPIO21, SCL GPIO22"| SENSOR
    SL --> FS
    FS --> SPI
    SPI -->|"SPI: MOSI 23, MISO 19<br/>SCLK 18, CS 2"| CARD
    APP --> UART
    UART -->|"115200 baud"| PC
```

### All peripherals used in the repository

One app runs at a time. The pins below are the ones in the source files.

```mermaid
flowchart LR
    ESP["ESP32"]
    ESP -->|"I2C: SDA 21, SCL 22"| BME["BME688 (0x77)"]
    ESP -->|"I2C: SDA 21, SCL 22"| MLX["MLX90614 (0x5A)"]
    ESP -->|"I2C: SDA 21, SCL 22"| RF["QwiicRF LoRa (0x35)"]
    ESP -->|"SPI: 23, 19, 18, CS 2"| SD["SD card"]
    ESP -->|"TRIG 12, ECHO 13"| SR["HC-SR04"]
    ESP -->|"PWM 50 Hz, GPIO13"| SERVO["Servo"]
    ESP -->|"UART2: TX 17, RX 16"| HC["HC-05"]
    ESP -->|"GPIO2"| LED["LED"]
    BTN["BOOT button"] -->|"GPIO0, low = pressed"| ESP
    PAD["Touch pad 3"] -->|"GPIO15"| ESP
    ESP <-->|"Wi-Fi, SNTP, HTTP"| NET["Network"]
```

## Build

Every folder is built on its own with `idf.py`. CMake writes Ninja files and the Xtensa GCC toolchain compiles.

```mermaid
flowchart LR
    SRC["main/ and components/<br/>sources"] --> CM["idf.py build<br/>CMake + Ninja"]
    CFG["sdkconfig"] --> CM
    IDF["ESP-IDF components"] --> CM
    CM --> OBJ["object files and<br/>static libraries"]
    OBJ --> ELF["project.elf"]
    ELF --> BIN["project.bin"]
    CM --> BOOT["bootloader.bin"]
    CM --> PT["partition-table.bin"]
```

- Outputs are in `<app>/build/`. The project name in `CMakeLists.txt` gives the file name.
- The tracked `sdkconfig` files select target `esp32`. `environmental_data_recorder` was locked with ESP-IDF 5.4.2
  (`dependencies.lock`).
- `environmental_data_recorder` and `microSD_Card_logger` also reference the `sd_card` component from the ESP-IDF examples folder
  (`main/idf_component.yml`).
- The root [Makefile](Makefile) wraps `idf.py`. It takes `PROJECT_DIR`, `IDF_PATH`, `IDF_PYTHON` and `PORT`. Linux and WSL
  defaults are in [linux.mk](linux.mk). Plain `make` prints help; `make build` builds.
- CI ([.github/workflows/esp32-build.yml](.github/workflows/esp32-build.yml)) runs on a self-hosted Windows runner for pushes and
  pull requests to `main`: full clean and build, flash, then a 10 second serial monitor. The app is set by `PROJECT_DIR` in the file.

Only the files listed in `main/CMakeLists.txt` are compiled. To run another source, change `SRCS`.

| App | Compiled | Present but not compiled |
|---|---|---|
| `button_LED` | `button_LED.cpp` | `button_LED_cont.cpp` (toggle on each press) |
| `servo_motor` | `mcpwm_servo_controller.cpp` | `ledc_servo_controller.cpp` |
| `hc_sr04_ultrasonic_distance` | `hc_sr04_distance.cpp` | `hc_sr04_distance_rtos.cpp` |
| `lora_communication` | `lora_receiver.cpp` | `lora_transmitter.cpp` |
| `read_BME688` | `read_bme688.cpp` | `train_AI_bme688.cpp`, `gas_density_classifier.cpp` |
| `wifi_time_sync_app` | `wifi_time_sync_app.c` | `scan.c` |

## Flash

| Item | Value |
|---|---|
| Tool | `idf.py -p PORT flash` (esptool), or `make flash` |
| Interface | USB serial adapter to UART |
| Reset | before: `default_reset`, after: `hard_reset` |
| SPI flash mode | DIO, 40 MHz |
| Addresses | bootloader `0x1000`, partition table `0x8000`, application `0x10000` |

There is no over-the-air update path. No app contains OTA code.

## Start

1. Power-on or reset. The ESP32 ROM loader starts. If GPIO0 is held low it waits for a download instead.
2. The ROM loads the second stage bootloader from flash address `0x1000`.
3. The bootloader reads the partition table at `0x8000` and loads the application at `0x10000`.
4. ESP-IDF startup code sets up memory and drivers and starts FreeRTOS.
5. The main task calls `app_main()`. C++ apps declare it `extern "C"`.

Steps 1 to 4 are standard ESP-IDF behaviour; that code is not in this repository. Secure boot is not enabled.

## environmental_data_recorder

### Code parts

| Part | Role |
|---|---|
| `main/environmental_data_recorder_app.cpp` | Order of work, log line format, sample counter |
| `components/bme688_lib` | I2C setup, sensor setup, one forced-mode measurement per call |
| `components/bme68x` | Bosch BME68x driver |
| `components/sdcard_lib` | SPI bus, mount, unmount, file and folder functions |

`main/Kconfig.projbuild` and `sdkconfig.defaults` hold SD pin and format options. The code does not use them: pins are fixed in
`app_main` (23, 19, 18, 2) and `format_if_mount_failed` is `false` in `sdcard_lib.cpp`.

### Tasks

The app creates no task of its own. All work runs in the ESP-IDF main task (stack 3584 bytes, CPU0). There are no interrupt
handlers in the app code. Waiting is done with `vTaskDelay`.

### Sensor settings

| Setting | Value |
|---|---|
| Mode | forced (one shot) |
| Oversampling | temperature 8x, pressure 4x, humidity 2x, filter off |
| Gas heater | 300 degrees C for 100 ms |
| Units after conversion | degrees C, hPa, %, kOhm |

### Data written

The file is `/sdcard/logs/log.txt`, or `/sdcard/log.txt` if the `logs` folder cannot be made. Each line is appended, and the file
is closed after every line. The time is milliseconds since boot; there is no clock or SNTP.

```
Timestamp: <ms> ms, Temp: <t> C, Press: <p> hPa, Hum: <h> %, Gas: <g> KOhms
```

### Activity diagram

```mermaid
flowchart TD
    A(["app_main"]) --> B["Set up SPI2 and mount the SD card"]
    B --> C{"Mounted?"}
    C -->|no| X(["Log error, unmount, return"])
    C -->|yes| D{"Folder logs exists<br/>or can be created?"}
    D -->|yes| E["Path = logs/log.txt"]
    D -->|no| F["Path = log.txt"]
    E --> G["Create BME688: I2C and sensor setup"]
    F --> G
    G --> H{"First measurement OK?"}
    H -->|no| X
    H -->|yes| I["i = 10"]
    I --> J{"i greater than 0?"}
    J -->|no| K["Unmount the card"]
    K --> L(["Return from app_main"])
    J -->|yes| M["Trigger forced measurement<br/>wait for it, read data"]
    M --> N{"Data valid?"}
    N -->|yes| O["Format line, append to file<br/>i = i - 1"]
    N -->|no| P["Delay 1 s"]
    O --> P
    P --> J
```

Behaviour to know:

- The counter only goes down on a good reading. If the sensor stops answering, the loop does not end.
- `writeFile` returns nothing. The counter goes down and "Logged" is printed even if the file could not be written.
- After the tenth sample the app ends. Reset the board to record again; new lines are added to the same file.

## Other apps

### GPIO apps: LED_blink and button_LED

```mermaid
flowchart TD
    A(["app_main"]) --> B{"Which source?"}
    B -->|"led_blink"| C["LED on, wait 500 ms"]
    C --> D["LED off, wait 500 ms"]
    D --> C
    B -->|"button_LED"| E["LED = button pressed"]
    E --> F["Wait 10 ms"]
    F --> E
    B -->|"button_LED_cont"| G{"New press?"}
    G -->|yes| H["Toggle LED"]
    G -->|no| I["Wait 10 ms"]
    H --> I
    I --> G
```

### Touch sensor apps

`builtin_touch_sensor` polls the filtered touch value every 500 ms. A value below 600 is reported as touched on both sides, below
1300 as touched on one side.

`touch_sensor_interrupt` measures only while the BOOT button is held. An any-edge GPIO interrupt puts the pin level into a queue
(length 10). `measure_task` (stack 4096, priority 10) reads it. `app_main` deletes itself after setup. Here a value below 600 is
"strong" and below 1300 is "weak".

```mermaid
flowchart TD
    ISR(["GPIO0 edge interrupt"]) -->|"send level"| Q["Queue"]
    T(["measure_task"]) --> W["Wait for an event"]
    Q --> W
    W --> P{"Level 0, pressed?"}
    P -->|no| W
    P -->|yes| D["Wait 50 ms, empty the queue"]
    D --> R["Read and print touch value"]
    R --> E{"Event within 500 ms?"}
    E -->|no| R
    E -->|"yes, release or press"| W
```

### hc_sr04_ultrasonic_distance

The MCPWM capture unit stores the time of both echo edges. Distance in cm is the pulse width in microseconds divided by 58.
The compiled version waits for a flag in a busy loop. The RTOS version waits for a task notification.

```mermaid
flowchart TD
    A(["app_main"]) --> B["Set up TRIG pin and capture channel<br/>wait 100 ms"]
    B --> C["10 us pulse on TRIG"]
    C --> D{"Echo end captured?<br/>40 ms limit (RTOS: 1 s)"}
    D -->|no| E["Warn: no echo"]
    D -->|yes| F{"Pulse over 35000 us?"}
    F -->|yes| G["Warn: out of range"]
    F -->|no| H["Print distance"]
    E --> I["Wait 200 ms"]
    G --> I
    H --> I
    I --> C
    ISR(["Capture interrupt"]) -->|"rising: save start<br/>falling: width ready"| D
```

### servo_motor

The compiled MCPWM version drives GPIO13 at 50 Hz with 500 to 2500 us pulses. It steps from 0 to 180 degrees and back, 1 degree
every 100 ms, and prints each angle. The LEDC version (not compiled) uses the same pin and jumps between 0, 90 and 180 degrees
once per second.

```mermaid
flowchart TD
    A(["app_main"]) --> B["Set up MCPWM"]
    B --> C["Angle 0 up to 180, 100 ms per step"]
    C --> D["Angle 180 down to 0, 100 ms per step"]
    D --> C
```

### MLX90614 and hc05_bluetooth

- `MLX90614`: sets up I2C once, then every second reads registers `0x06` (ambient) and `0x07` (object). The library converts with
  `raw * 0.02 - 273.15` and then subtracts 1.0 degree as a fixed offset. A failed read returns 0.0. If setup fails the app returns.
- `hc05_bluetooth`: UART2 at 9600 baud, 8N1. It reads with a 100 ms timeout, prints what arrived, waits 10 ms and repeats.

### lora_communication

The module is driven over I2C with command bytes. The receiver sets its RF address to `0x01` and polls. The transmitter sets
address `0x02`, pairs with `0x01` and sends two messages every second.

```mermaid
flowchart TD
    A(["app_main (receiver)"]) --> B{"QwiicRF init OK?"}
    B -->|no| C["Wait forever"]
    B -->|yes| D["Set RF address 0x01"]
    D --> E["Ask for payload size"]
    E --> F{"Size over 0?"}
    F -->|no| K["Wait 1 ms"]
    F -->|yes| G["Read payload"]
    G --> H{"All 0xFF or<br/>bytes 03 FF FF?"}
    H -->|yes| I["Ignore, wait 5 ms"]
    H -->|no| J["Print as hex"]
    I --> E
    J --> K
    K --> E
```

### read_BME688

The compiled app reads the sensor every 2 s and prints it. The two other sources use the file `/spiffs/gas_samples.csv`.
The "classifier" is a nearest value match on gas resistance, with at most 10 samples.
`read_serial_port.py` on the PC copies the serial output to `output.txt`.

```mermaid
flowchart TD
    subgraph T["train_AI_bme688.cpp"]
        T1["Mount SPIFFS, open the CSV for writing"] --> T2["Wait for Enter"]
        T2 --> T3["Read gas resistance, ask for a label"]
        T3 --> T4{"Label is exit?"}
        T4 -->|no| T5["Write sample to the CSV"]
        T5 --> T2
        T4 -->|yes| T6["Close the file"]
    end
    subgraph C["gas_density_classifier.cpp"]
        C1["Mount SPIFFS, load up to 10 samples"] --> C2["Read gas resistance"]
        C2 --> C3["Pick the label with the closest value"]
        C3 --> C4["Print, wait 2 s"]
        C4 --> C2
    end
    T6 -.->|"gas_samples.csv"| C1
```

### microSD_Card_logger

One pass, then the app returns. It uses the same pins as the data recorder (23, 19, 18, CS 2). It creates `test_dir`, writes, reads
and deletes `hello.txt`, deletes the folder, then writes `new_dir/esp32.txt` and unmounts. The `SDCard` class is inside the source
file here, not a component.

### wifi_time_sync_app

The Wi-Fi name and password are `#define` values at the top of the source. The tracked values look like placeholders. The time zone
is set to Central Europe in the SNTP callback. The web server answers `GET /` with the current time over plain HTTP, without login.

```mermaid
flowchart TD
    A(["app_main"]) --> B["NVS init, Wi-Fi station start"]
    B --> C["Wait for an IP address, no time limit"]
    C --> D["Start SNTP"]
    D --> E{"Synced within<br/>the retry limit?"}
    E -->|no| F["Log error"]
    E -->|yes| G["Log the time"]
    F --> H["Start LED task and web server"]
    G --> H
    H --> I["Print the time every 5 s"]
    I --> I
    EV(["Wi-Fi disconnect event"]) --> R["Connect again"]
```

### RTOS: button and sensor tasks

`basic_RTOS_multithreading` and `RTOS_multithreading_with_mutex` have the same task code. No mutex is used in either.

| Task | Stack (bytes) | Priority | Work |
|---|---|---|---|
| `ButtonTask` | 2048 | 5 | LED (GPIO2) = button (GPIO0), every 10 ms |
| `BME688Task` | 4096 | 5 | Read and print the sensor, wait 2 s |

The sensor task calls four read functions. Each one starts its own measurement. A failed read returns -1.

```mermaid
flowchart TD
    A(["app_main"]) --> B["Create both tasks, return"]
    B --> C["ButtonTask: set LED from button"]
    C --> D["Delay 10 ms"]
    D --> C
    B --> E["BME688Task: set up sensor"]
    E --> F["Read temperature, humidity,<br/>pressure, gas"]
    F --> G["Print, delay 2 s"]
    G --> F
```

### RTOS/other_multithreading_ex

`app_main` starts a serial console (REPL). Each command creates its tasks, lets them run for 5 s, sets a stop flag and returns.

```mermaid
flowchart TD
    A(["app_main"]) --> B["Start UART console"]
    B --> C{"Command"}
    C -->|create_task| D["Pinned and unpinned tasks"]
    C -->|queue| E["Sender every 250 ms,<br/>receiver waits on a queue"]
    C -->|lock| F["Mutex, spinlock, atomic"]
    C -->|task_notification| G["Sender notifies receiver every 1 s"]
    C -->|batch_processing| H["rcv_data_task queues data<br/>and counts under a mutex"]
    H --> I{"5 or more items?"}
    I -->|yes| J["Notify proc_data_task<br/>it takes up to 5 items"]
    I -->|no| H
    J --> H
```

## Debug

| Item | Value |
|---|---|
| Serial console | UART0, 115200 baud, `idf.py -p PORT monitor` (exit with Ctrl-]) |
| Log level | Info (default level 3) |
| Debugger | VS Code launch files (`espidf` launch, `gdbtarget` attach) in some apps. No OpenOCD configuration is in this repo |

Common faults noted in the repository's files or visible in the code:

| Symptom | Check |
|---|---|
| SD card does not mount | Card inserted, FAT format, wiring, 10 k pull-ups. The code never formats the card |
| Flashing fails with the SD card wired | GPIO2 is the SD chip select here and also a boot strapping pin (`microSD_Card_logger/README.md`) |
| BME688 not found | I2C wiring and address `0x77` |
| SPIFFS errors in `read_BME688` | The partition table must have a `spiffs` partition |
| No output from the PC logger | COM port and baud rate in `read_serial_port.py` |
| No echo from HC-SR04 | Wiring and sensor power |

## Flash layout

All apps except `read_BME688` use the ESP-IDF "single app" table with a 2 MB flash setting. The table file comes from ESP-IDF
5.4.2, not from this repository.

| Partition | Offset | Size |
|---|---|---|
| bootloader | `0x1000` | up to the table |
| partition table | `0x8000` | - |
| `nvs` | `0x9000` | `0x6000` |
| `phy_init` | `0xF000` | `0x1000` |
| `factory` (application) | `0x10000` | 1 MB |

`read_BME688` uses a 4 MB setting and [read_BME688/main/partitions.csv](read_BME688/main/partitions.csv):

| Partition | Offset | Size |
|---|---|---|
| `nvs` | `0x9000` | `0x5000` |
| `otadata` | `0xE000` | `0x2000` |
| `app0` (ota_0) | `0x10000` | `0x140000` |
| `app1` (ota_1) | `0x150000` | `0x140000` |
| `spiffs` | `0x290000` | `0x170000` |

The two OTA slots are defined, but no code writes to them.

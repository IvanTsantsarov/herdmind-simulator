# HerdMind Simulator

HerdMind Simulator is a Qt/C++ desktop application for developing and testing HerdMind's livestock-monitoring and virtual-fencing system. It combines a visual herd/meadow simulation with device-management and LoRaWAN integration components, including MQTT and ChirpStack REST API support.

> **Project status:** Development / engineering simulator. Hardware and LoRaWAN features depend on the configured devices, credentials, network-server configuration, and firmware. This README documents the repository as provided; it does not imply that every feature is production-ready.

## Main components

- **Herd and animal simulation** — herd, animal, shepherd, meadow and scene classes used to represent animals and their environment.
- **Virtual fencing and movement** — virtual-fence logic and simulation timing.
- **Device management** — device manager and dialogs for registering animals, configuring devices, and inspecting messages.
- **LoRaWAN protocol support** — binary protocol helpers in `hardware/protocol.h` and LoRa device abstractions for simulated and hardware-backed devices.
- **Collar firmware / hardware code** — `hardware/collar/` contains collar components such as GPS, screen, battery, signaling, lights, sound, shock, memory and LoRaWAN handling.
- **Bolus code** — `hardware/bolus/` contains bolus-related sensor and LoRaWAN implementation.
- **Gateway simulation** — `hardware/gateway/`.
- **Backend connectivity** — MQTT client and application-level MQTT handling (`mqtt.*`, `apimqtt.*`) plus ChirpStack REST API support (`apirest.*`).
- **ChirpStack development stack** — `chirpstack-docker/` contains Docker Compose and configuration for ChirpStack, Gateway Bridge, REST API, Mosquitto, PostgreSQL and Redis.

## Requirements

### Desktop application

- Qt with the modules used by the project: **Core, GUI, Widgets, Positioning, Network, MQTT and SerialPort**
```bash
sudo apt update && sudo apt install -y \
  build-essential gdb cmake pkg-config \
  libgl1-mesa-dev libglu1-mesa-dev \
  libxcb-cursor0 libxkbcommon-x11-0 libxcb-xinerama0
```

- C++17-compatible compiler and Qt build tools (`qmake`, `make`)
- OpenSSL crypto library (`-lcrypto`)
- A supported desktop environment for the Qt GUI

- The `.pro` file is `HerdmindSimulator.pro`. The project uses `ONPC` as a qmake define for the desktop build.

- Install libraries for PC linux sound support
```bash
sudo apt install qt6-multimedia-dev libqt6multimedia6 gstreamer1.0-plugins-good gstreamer1.0-plugins-bad gstreamer1.0-libav
```

## Docker installation

- Add Docker's official GPG key:
```bash
sudo apt update
sudo apt install ca-certificates curl
sudo install -m 0755 -d /etc/apt/keyrings
sudo curl -fsSL https://download.docker.com/linux/ubuntu/gpg -o /etc/apt/keyrings/docker.asc
sudo chmod a+r /etc/apt/keyrings/docker.asc
```
- Add the repository to Apt sources:
```bash
sudo tee /etc/apt/sources.list.d/docker.sources <<EOF
Types: deb
URIs: https://download.docker.com/linux/ubuntu
Suites: $(. /etc/os-release && echo "${UBUNTU_CODENAME:-$VERSION_CODENAME}")
Components: stable
Architectures: $(dpkg --print-architecture)
Signed-By: /etc/apt/keyrings/docker.asc
EOF

sudo apt update
```


- Install Docker Engine & Docker Compose v2

```bash
sudo apt install docker-ce docker-ce-cli containerd.io docker-buildx-plugin docker-compose-plugin
```

- Navigate to docker files
```bash
cd Projects/herdmind-simulator/chirpstack-docker
```

- Run it
```bash
sudo docker compose up -d
```

### Configure chirpstack

- Open `localhost:8080` in the browser (user:admin, pass:admin)
- Add tenant from "Network Server/Tenants" (`Herdmind`) from blue button on the right
- Select newly created tenant `Herdimd`
- Select from left menu `Tenant/Applications`
- Add application from blue button on the right. Ot will appear with application id (in the form like: `03ad2fdf-b029-48b7-bdac-034db5e5c2ef`. You will use it in the settings.
- Add device profiles from the menu `Tennant/Device Profiles` (`Collar` and `Bolus`) and later use their ids in the settings
- Create Api keys (Local from `Tenant/Api keys` and global from `Network Server` menu)
- **Warning:** Api keys are visible only right after creation, so create when start the simulator to fill them in the fields!



## Qt MQTT

Clone the official Qt MQTT module matching the installed Qt version:

```bash
cd ~/Projects

git clone --branch 6.11.0 https://github.com/qt/qtmqtt.git

cd qtmqtt
```

Configure:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=$HOME/Qt/6.11.0/gcc_64 -DCMAKE_INSTALL_PREFIX=$HOME/Qt/6.11.0/gcc_64
```

Build:

```bash
cmake --build build -j$(nproc)
```

Install:

```bash
cmake --install build
```

Verify installation:

```bash
find $HOME/Qt/6.11.0/gcc_64 -iname "*mqtt*"
```

## Build and Install Qt MQTT (Windows, Qt MSVC build)

1. Open x64 Native Tools Command Prompt for VS from your Windows Start Menu. (This automatically loads vcvars64.bat and cl.exe for you—no need to run call vcvars64.bat manually!)
2. Run these exact commands to create a clean out-of-source build folder, configure, compile, and install qtmqtt:
text

```bash
set PATH=C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;%PATH%

mkdir C:\dev\qtmqtt-msvc-build
cd C:\dev\qtmqtt-msvc-build

C:\Qt\6.12.1\msvc2022_64\bin\qt-configure-module.bat C:\dev\qtmqtt
cmake --build . --parallel
ninja install
```

## Build and run the desktop application

From the repository root:

```bash
qmake HerdmindSimulator.pro
make -j"$(nproc)"
```

Run the executable produced by the build (usually `./HerdmindSimulator`, depending on the qmake target and build configuration).

The application restores `environment.ini`, `settings.ini` and `settings_external.ini` from its Qt resources when they are missing, and creates its save directory in the current working directory. Run it from a writable working directory so its settings and saved data can be written there.

If qmake cannot find a required Qt module, install the corresponding Qt development package or use a Qt kit that includes that module. Ensure Qt MQTT and Qt SerialPort are installed.

## Start the local ChirpStack stack

```bash
cd chirpstack-docker
docker compose up -d
docker compose ps
```

Stop the stack without deleting persistent data:

```bash
docker compose down
```

To stop it and remove Compose-managed volumes (this **deletes the persistent PostgreSQL and Redis data**):

```bash
docker compose down -v
```

### Services and host ports

Based on `chirpstack-docker/docker-compose.yml`:

| Service | Host port | Purpose |
|---|---:|---|
| ChirpStack | `8080/tcp` | Web UI and HTTP API |
| ChirpStack REST API | `8090/tcp` | REST/gRPC-gateway API endpoint |
| Gateway Bridge (UDP packet forwarder) | `1700/udp` | Semtech UDP packet-forwarder traffic |
| Gateway Bridge Basic Station | `3001/tcp` | Basic Station connection |
| Mosquitto | `1883/tcp` | MQTT broker |
| PostgreSQL | not published | Internal database |
| Redis | not published | Internal state/cache |

The application and host-side MQTT clients normally connect to `localhost:1883`. Containers connect to the broker using the Compose service hostname `mosquitto` on port `1883`. The ChirpStack UI is normally at `http://localhost:8080`; the REST API is bound at `http://localhost:8090`.

The provided configuration enables anonymous MQTT access (`allow_anonymous true`) and uses example/default development credentials and a placeholder ChirpStack API secret. **Do not expose this stack to an untrusted network as configured.** Configure authentication, restrict published ports/firewall access, and replace development secrets before any shared or production deployment.

## Logging and troubleshooting

### Follow logs for all services

Run these commands from `chirpstack-docker/`:

```bash
docker compose logs --follow --tail=200
```

Follow one service:

```bash
docker compose logs --follow --tail=200 chirpstack
docker compose logs --follow --tail=200 chirpstack-gateway-bridge
docker compose logs --follow --tail=200 chirpstack-gateway-bridge-basicstation
docker compose logs --follow --tail=200 chirpstack-rest-api
docker compose logs --follow --tail=200 mosquitto
docker compose logs --follow --tail=200 postgres
docker compose logs --follow --tail=200 redis
```

Use `Ctrl+C` to stop following logs; this does not stop the containers.

### Using the container names shown by `docker ps`

The currently observed Compose container names include `chirpstack-docker-chirpstack-1`, `chirpstack-docker-chirpstack-gateway-bridge-1`, `chirpstack-docker-chirpstack-gateway-bridge-basicstation-1`, `chirpstack-docker-chirpstack-rest-api-1` and `chirpstack-docker-mosquitto-1`. You can also read logs directly:

```bash
sudo docker logs --follow --tail=200 chirpstack-docker-chirpstack-1
sudo docker logs --follow --tail=200 chirpstack-docker-chirpstack-gateway-bridge-1
sudo docker logs --follow --tail=200 chirpstack-docker-chirpstack-gateway-bridge-basicstation-1
sudo docker logs --follow --tail=200 chirpstack-docker-chirpstack-rest-api-1
sudo docker logs --follow --tail=200 chirpstack-docker-mosquitto-1
```

Compose service names are preferable when running commands from the Compose directory because they remain stable if Compose changes the generated container names.

### ChirpStack log level

Edit:

`chirpstack-docker/configuration/chirpstack/chirpstack.toml`

The provided configuration currently sets:

```toml
[logging]
level = "debug"
```

Supported levels in the configuration comments are `trace`, `debug`, `info`, `warn` and `error`. Use `debug` while diagnosing device activation, uplinks, downlinks, integrations and frame-counter issues. Use `info` for quieter normal operation. After changing the setting, recreate/restart the service:

```bash
docker compose restart chirpstack
docker compose logs --follow --tail=200 chirpstack
```

### Gateway Bridge log level

Edit:

`chirpstack-docker/configuration/chirpstack-gateway-bridge/chirpstack-gateway-bridge.toml`

The supplied file sets:

```toml
[general]
log_level = 5
```

For Gateway Bridge versions/configuration that use the documented numeric levels, `5` is the debug level. Check the configuration comments/documentation for the exact version in use if you change this value. Restart and follow logs:

```bash
docker compose restart chirpstack-gateway-bridge
docker compose logs --follow --tail=200 chirpstack-gateway-bridge
```

The Basic Station bridge uses a separate configuration file selected by its Compose command:

`configuration/chirpstack-gateway-bridge/chirpstack-gateway-bridge-basicstation-eu868.toml`

Check that file's `[general]` logging configuration too if you are troubleshooting Basic Station connections. Restart it after changes:

```bash
docker compose restart chirpstack-gateway-bridge-basicstation
docker compose logs --follow --tail=200 chirpstack-gateway-bridge-basicstation
```

### Mosquitto logging

The current Mosquitto configuration is:

`chirpstack-docker/configuration/mosquitto/config/mosquitto.conf`

It currently contains:

```conf
listener 1883
allow_anonymous true
```

To enable detailed broker logs, add or adjust these directives:

```conf
log_dest stdout
log_type all
connection_messages true
```

`log_dest stdout` is important for seeing broker logs with `docker compose logs`. Restart Mosquitto after editing:

```bash
docker compose restart mosquitto
docker compose logs --follow --tail=200 mosquitto
```

`log_type all` can be noisy. Once troubleshooting is complete, reduce logging to the categories needed. Do not enable anonymous access on a broker exposed to untrusted networks.

### Check MQTT traffic

If `mosquitto_sub` is installed on the host, subscribe to all topics while debugging:

```bash
mosquitto_sub -h localhost -p 1883 -t '#' -v
```

This can expose device telemetry and application messages; avoid leaving it running or sharing its output if the data is sensitive. The Compose configuration uses the `eu868` topic prefix for Gateway Bridge events, states and commands, while ChirpStack's application MQTT integration uses its own ChirpStack topic structure.

### Common diagnostics

```bash
# Service state and port mappings
docker compose ps

# Last 300 lines from the relevant services
docker compose logs --tail=300 chirpstack chirpstack-gateway-bridge mosquitto

# Check whether host ports are listening
ss -lntup | grep -E ':(8080|8090|1883|1700|3001)\b'
```

For an uplink that appears at the gateway but not on the device page, inspect the path in order: gateway packet reception, Gateway Bridge logs, MQTT broker connectivity/topics, ChirpStack logs, device DevEUI/DevAddr and activation keys, frame-counter validation, and application/device assignment. A radio transmission result alone does not prove that ChirpStack accepted the frame or that a downlink was scheduled and received.

## MQTT and ChirpStack configuration

- The desktop application has an MQTT client abstraction in `mqtt.*`; `ApiMqtt` in `apimqtt.*` provides application-level device messaging.
- MQTT settings are loaded through `QSettings`; the application uses `settings.ini` and `settings_external.ini`. Inspect the settings dialog and bundled resource versions for the actual keys and values expected by your build.
- ChirpStack's server configuration is in `chirpstack-docker/configuration/chirpstack/chirpstack.toml`.
- Gateway Bridge configuration files are in `chirpstack-docker/configuration/chirpstack-gateway-bridge/`.
- Mosquitto configuration is in `chirpstack-docker/configuration/mosquitto/config/mosquitto.conf`.
- PostgreSQL initialization scripts are in `chirpstack-docker/configuration/postgresql/initdb/`.

Keep API tokens, network session keys, application keys and other credentials out of source control and logs. The offline JWT check in `chirpstack.h` validates a token's structure and expiry claim; it does not cryptographically verify a token signature and must not be treated as authentication.

## Repository map

```text
.
├── HerdmindSimulator.pro
├── main.cpp
├── mainwindow.*                 # Main GUI
├── herd.* / animal.*            # Herd and animal model
├── meadow.* / scene.*           # Environment and visualization
├── virtualfence.*               # Virtual-fencing logic
├── devmanager.*                 # Device management
├── mqtt.* / apimqtt.*           # MQTT client and application messaging
├── apirest.*                    # REST API integration
├── hardware/
│   ├── bolus/                   # Bolus code
│   ├── collar/                  # Collar components and LoRaWAN device
│   ├── gateway/                 # Gateway simulation
│   └── protocol.h               # Binary protocol helpers
└── chirpstack-docker/
    ├── docker-compose.yml
    └── configuration/           # ChirpStack, Gateway Bridge, MQTT, PostgreSQL
```

## Development notes

- The project targets C++17 and uses Qt's signal/slot architecture.
- `hardware/protocol.h` defines protocol helpers, including timestamps relative to 2000-01-01 and binary integer/coordinate encoding.
- The project contains both simulated LoRa devices and hardware-oriented collar/bolus implementations. Keep simulator behavior, wire protocol and embedded firmware behavior aligned when changing packet formats.
- When debugging LoRaWAN, distinguish radio-level transmission success from network-server acceptance and end-device downlink reception.
- Clear Gateway HT-ML7603: 
* ivants@ivants-home:~$ ssh -o KexAlgorithms=+diffie-hellman-group14-sha1 -o HostKeyAlgorithms=+ssh-rsa root@192.168.1.29
* The default root password for Heltec devices is heltec.org
* Then execute: root@HT-M7603:~#> /var/lora_pkt_fwd.log
* with ">"
# Arduino CLI: Heltec WiFi LoRa 32 V4

This guide uses Arduino CLI to compile and upload sketches without opening Arduino IDE.

## Install the Heltec board package

Install Arduino CLI first (on Kubuntu, for example: `sudo apt install arduino-cli`). Then run:

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls \
  https://resource.heltec.cn/download/package_heltec_esp32_index.json
arduino-cli core update-index
arduino-cli core install Heltec-esp32:esp32
```

## Find the board and serial port

```bash
arduino-cli board listall | grep -i 'wifi lora 32'
arduino-cli board list
```

The expected board FQBN is:

```text
Heltec-esp32:esp32:heltec_wifi_lora_32_V4
```

Check the available board options and match the LoRa FEM option to your board's hardware revision:

```bash
arduino-cli board details --fqbn Heltec-esp32:esp32:heltec_wifi_lora_32_V4
```

## Compile and upload

Replace `/path/to/SketchFolder` with the folder containing your sketch, and `/dev/ttyACM0` with the port shown by `arduino-cli board list`:

```bash
arduino-cli compile --fqbn Heltec-esp32:esp32:heltec_wifi_lora_32_V4 /path/to/SketchFolder
arduino-cli upload -p /dev/ttyACM0 \
  --fqbn Heltec-esp32:esp32:heltec_wifi_lora_32_V4 /path/to/SketchFolder
```

Install any libraries required by your sketch. If using Heltec display or LoRa APIs, follow Heltec's library instructions. If Linux reports permission denied for the serial port, add your user to `dialout` and sign out and back in:

```bash
sudo usermod -aG dialout "$USER"
```

References: [Heltec ESP32 quick start](https://docs.heltec.org/en/node/esp32/esp32_general_docs/quick_start.html) · [WiFi LoRa 32 V4 details](https://wiki.heltec.org/docs/devices/open-source-hardware/esp32-series/lora-32/wifi-lora-32-v4/)



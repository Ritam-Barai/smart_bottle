# Smart Bottle - IoT Temperature Control System

An ESP32-based smart bottle project that provides precise temperature control using a Peltier module, with real-time monitoring and control via a captive portal web interface.

## 📋 Table of Contents
- [Features](#features)
- [Hardware Requirements](#hardware-requirements)
- [Pin Configuration](#pin-configuration)
- [System Architecture](#system-architecture)
- [Software Features](#software-features)
- [Getting Started](#getting-started)
- [Usage](#usage)
- [Project Structure](#project-structure)
- [Technical Details](#technical-details)

## ✨ Features

### Core Functionality
- **Dual-Mode Temperature Control**: Heating and cooling using Peltier module
- **PID Temperature Controller**: Automatic temperature regulation with configurable parameters
- **Real-Time Temperature Monitoring**: DS18B20 one-wire temperature sensor
- **Captive Portal**: Automatic web interface on device connection
- **WebSocket Communication**: Bidirectional real-time data exchange
- **SPIFFS File System**: Embedded web interface storage
- **Wi-Fi Access Point**: Creates its own network for easy device pairing

### Control Features
- **Adjustable Target Temperature**: Set desired temperature via web interface
- **Tolerance Setting**: Define acceptable temperature range (±tolerance)
- **PWM Duty Cycle Control**: 10-bit resolution (0-1023) for precise power control
- **Automatic Fan Control**: Cooling fan activates during heating/cooling operations
- **Manual On/Off Switch**: Enable/disable temperature control system

## 🔧 Hardware Requirements

### Components
- **ESP32 Development Board** (any variant with sufficient GPIO)
- **DS18B20 Digital Temperature Sensor** (one-wire interface)
- **IBT-2 H-Bridge Motor Driver** (for Peltier control)
- **TEC/Peltier Module** (thermoelectric cooling/heating)
- **Cooling Fan** (12V DC recommended)
- **DPDT Relay** (for fan control)
- **Power Supply** (sufficient for Peltier + fan, typically 12V 5A+)

### Optional Components
- 4.7kΩ pull-up resistor for DS18B20 data line
- Heat sinks for Peltier module (both sides)
- Thermal paste
- Enclosure/bottle housing

## 📌 Pin Configuration

| GPIO Pin | Function | Description |
|----------|----------|-------------|
| GPIO 2   | DS18B20  | Temperature sensor (one-wire) |
| GPIO 18  | RPWM     | Right PWM - Heating/Forward direction |
| GPIO 19  | LPWM     | Left PWM - Cooling/Reverse direction |
| GPIO 23  | PWM_EN   | Combined enable for IBT-2 driver |
| GPIO 26  | RELAY_FAN| DPDT relay coil for fan control |

## 🏗️ System Architecture

### Hardware Connection Diagram
```
ESP32 → IBT-2 H-Bridge → Peltier Module
  ├── GPIO 18 → RPWM (Heating)
  ├── GPIO 19 → LPWM (Cooling)
  ├── GPIO 23 → R_EN + L_EN (Enable)
  └── GPIO 26 → Relay → Cooling Fan

ESP32 → DS18B20 Temperature Sensor
  └── GPIO 2 (One-wire interface)
```

### Software Architecture
```
┌─────────────────────────────────────────┐
│           ESP32 Main Application        │
├─────────────────────────────────────────┤
│  ┌────────────┐  ┌─────────────────┐   │
│  │ NVS Flash  │  │  Network Init   │   │
│  └────────────┘  └─────────────────┘   │
├─────────────────────────────────────────┤
│         FreeRTOS Task Manager           │
├─────────────────────────────────────────┤
│  ┌──────────────────────────────────┐  │
│  │    Sensor Task (Priority 5)      │  │
│  │  - DS18B20 temperature reading   │  │
│  │  - 500ms update interval         │  │
│  └──────────────────────────────────┘  │
│  ┌──────────────────────────────────┐  │
│  │  Captive Portal (Priority 5)     │  │
│  │  - WiFi AP mode                  │  │
│  │  - DNS server (port 53)          │  │
│  │  - HTTP server with WebSocket    │  │
│  └──────────────────────────────────┘  │
│  ┌──────────────────────────────────┐  │
│  │  Temp Control (Priority 5)       │  │
│  │  - PID controller                │  │
│  │  - PWM control (16 kHz)          │  │
│  │  - Fan management                │  │
│  └──────────────────────────────────┘  │
└─────────────────────────────────────────┘
```

## 💻 Software Features

### 1. Captive Portal
- **SSID**: `CaptivePortal_www.smart.bottle`
- **Authentication**: Open (no password)
- **Max Connections**: 1 simultaneous client
- **Auto-Redirect**: Detects common captive portal URLs from all major platforms:
  - Apple iOS/macOS
  - Android (Google)
  - Windows
  - Linux (Ubuntu, GNOME)
  - Gaming consoles (PlayStation, Nintendo)
  - Samsung, Lenovo devices

### 2. WebSocket API

**Endpoint**: `ws://192.168.4.1/ws`

**Message Format** (JSON):
```json
{
  "currentTemp": 25.5,
  "targetTemp": 30.0,
  "switchState": true
}
```

**Fields**:
- `currentTemp`: Current temperature reading (°C)
- `targetTemp`: Desired temperature setpoint (°C)
- `switchState`: Temperature control enabled (true/false)

### 3. Temperature Control (PID)

**PID Parameters**:
```c
kp = 1.0    // Proportional gain
ki = 0.0005 // Integral gain
kd = 2.0    // Derivative gain
```

**Features**:
- Automatic heating/cooling mode selection
- Dynamic duty cycle adjustment (0-1023)
- Temperature tolerance zone (default ±1.0°C)
- Prevents oscillation within tolerance range

**Control Algorithm**:
```
error = target_temp - current_temp
duty_cycle = |kp × error + kd × d(error)/dt + ki × ∫error dt|
```

### 4. SPIFFS File System
- **Partition Size**: 512 KB
- **Max Files**: 3 concurrent open files
- **Auto-Format**: Formats if mount fails
- **Embedded HTML**: Web interface stored in flash, copied to SPIFFS on boot
- **File Management**: Automatic version checking and updates

### 5. Temperature Sensor
- **Type**: DS18B20 Digital Temperature Sensor
- **Protocol**: 1-Wire (Dallas/Maxim)
- **Resolution**: 12-bit (0.0625°C)
- **Range**: -55°C to +125°C
- **Conversion Time**: 750ms
- **Error Value**: -127.0°C (sensor not detected)

## 🚀 Getting Started

### Prerequisites
- ESP-IDF v4.4 or later
- Python 3.7+
- Git

### Installation

1. **Clone the repository**:
```bash
git clone <repository-url>
cd smart_bottle
```

2. **Set up ESP-IDF environment**:
```bash
. $HOME/esp/esp-idf/export.sh
```

3. **Configure project** (optional):
```bash
idf.py menuconfig
```

4. **Build the project**:
```bash
idf.py build
```

5. **Flash to ESP32**:
```bash
idf.py -p /dev/ttyUSB0 flash
```

6. **Monitor serial output**:
```bash
idf.py -p /dev/ttyUSB0 monitor
```

## 📱 Usage

### Initial Setup
1. Power on the ESP32 device
2. Connect to Wi-Fi network: `CaptivePortal_www.smart.bottle`
3. Browser should automatically open the control interface
4. If not, navigate to `http://192.168.4.1` or `http://www.smart.bottle`

### Operating the Device
1. **View Current Temperature**: Real-time display via WebSocket
2. **Set Target Temperature**: Enter desired temperature and click Set
3. **Enable/Disable**: Toggle the power switch
4. **Monitor Status**: Watch temperature approach target with PID control

### Temperature Control Modes
- **Heating**: When `current_temp < target_temp - tolerance/2`
  - RPWM active with calculated duty cycle
  - Fan enabled
  
- **Cooling**: When `current_temp > target_temp + tolerance/2`
  - LPWM active with calculated duty cycle
  - Fan enabled
  
- **Maintaining**: When within tolerance range
  - PWM disabled
  - Fan continues running
  - System holds temperature

## 📁 Project Structure

```
smart_bottle/
├── main/
│   ├── smart_bottle.c      # Main application entry point
│   ├── sensor.c            # DS18B20 temperature sensor driver
│   ├── captive_portal.c    # WiFi AP and captive portal
│   ├── web_socket.c        # WebSocket server and handlers
│   ├── ibt.c               # IBT-2 motor driver control
│   ├── temp_control.c      # PID temperature controller
│   ├── spiffs_handler.c    # SPIFFS file system management
│   ├── include/            # Header files
│   │   ├── globals.h       # Global variables
│   │   ├── sensor.h
│   │   ├── captive_portal.h
│   │   ├── web_socket.h
│   │   ├── ibt.h
│   │   ├── temp_control.h
│   │   └── spiffs_handler.h
│   └── spiffs/             # Web interface files
│       ├── index.html      # Main control interface
│       └── portal.html     # Landing page
├── CMakeLists.txt          # Build configuration
├── partitions.csv          # Flash memory partitioning
├── sdkconfig               # ESP-IDF configuration
├── dependencies.lock       # Component dependencies
└── README.md               # This file
```

## 🔬 Technical Details

### Memory Partitioning
```
NVS:        24 KB  (0x9000 - 0xF000)
PHY Init:   4 KB   (0xF000 - 0x10000)
Factory:    1 MB   (0x10000 - 0x110000)
SPIFFS:     512 KB (0x110000 - 0x190000)
```

### PWM Configuration
- **Timer**: LEDC Timer 0
- **Mode**: Low Speed Mode
- **Resolution**: 10-bit (0-1023)
- **Frequency**: 16 kHz
- **Channels**: 
  - Channel 0: RPWM (Heating)
  - Channel 1: LPWM (Cooling)

### Task Configuration
| Task Name | Stack Size | Priority | Update Rate |
|-----------|------------|----------|-------------|
| sensor_task | 4096 bytes | 5 | 500ms |
| dns_task | 8192 bytes | 5 | Event-driven |
| toggle_temp_task | 8192 bytes | 5 | 500ms |

### Network Configuration
- **AP IP Address**: 192.168.4.1
- **Subnet Mask**: 255.255.255.0
- **Gateway**: 192.168.4.1
- **DNS Port**: 53 (UDP)
- **HTTP Port**: 80
- **WebSocket**: /ws endpoint

### PID Control Details

**Temperature Scaling**:
- Temperatures converted to 10-bit values (0-1023)
- Dynamic range based on span between current and target
- Tolerance zone prevents hunting

**Update Cycle**:
1. Read current temperature (500ms interval)
2. Calculate error and derivatives
3. Compute PID output (duty cycle)
4. Select heating/cooling mode
5. Update PWM duty cycle
6. Broadcast status via WebSocket

### Safety Features
- Temperature range validation
- Out-of-bounds error handling
- Automatic recalibration on range errors
- Fan timeout protection
- WebSocket connection management

## 🔧 Configuration Options

### Adjustable Parameters (in code)

**Temperature Control** (`temp_control.c`):
```c
float tolerance = 1.0;  // Temperature tolerance (±°C)
float kp = 1.0;         // Proportional gain
float ki = 0.0005;      // Integral gain
float kd = 2.0;         // Derivative gain
```

**WiFi Settings** (`captive_portal.c`):
```c
#define WIFI_SSID "CaptivePortal_www.smart.bottle"
#define WIFI_PASS ""  // Open network
#define MAX_STA_CONN 1
```

**Sensor Configuration** (`sensor.h`):
```c
#define DS18B20_PIN 2  // GPIO pin for sensor
```

## 🐛 Troubleshooting

### Common Issues

**1. Sensor reads -127.0°C**
- Check DS18B20 wiring
- Verify 4.7kΩ pull-up resistor on data line
- Ensure sensor is powered (3.3V or 5V)

**2. Cannot connect to WiFi**
- Verify SSID is `CaptivePortal_www.smart.bottle`
- Check ESP32 is powered and booted
- Look for red LED indicating AP mode

**3. Web interface not loading**
- Clear browser cache
- Try IP address directly: `http://192.168.4.1`
- Check SPIFFS partition is flashed correctly

**4. Temperature not changing**
- Verify Peltier module connections
- Check IBT-2 power supply (12V recommended)
- Monitor serial output for duty cycle values
- Ensure `switchState` is enabled

**5. Erratic temperature control**
- Adjust PID parameters (reduce kp/kd if oscillating)
- Increase tolerance value
- Check for adequate heat sink cooling

## 📊 Performance Characteristics

- **Temperature Accuracy**: ±0.5°C (sensor dependent)
- **Control Response Time**: ~30-120 seconds (depends on thermal mass)
- **WebSocket Latency**: <100ms
- **Update Rate**: 2 Hz (500ms interval)
- **Power Consumption**: 
  - ESP32: ~500mA @ 3.3V
  - Peltier: 2-5A @ 12V (load dependent)
  - Fan: ~200mA @ 12V

## 🤝 Contributing

Contributions are welcome! Areas for improvement:
- Mobile-responsive web interface
- Temperature logging and graphs
- WiFi client mode with MQTT support
- Multiple temperature zones
- Auto-tuning PID parameters
- Sleep mode for battery operation

## 📄 License

[Add your license here]

## 👥 Authors

[Add your name/team here]

## 🙏 Acknowledgments

- ESP-IDF framework by Espressif Systems
- DS18B20 driver implementation
- cJSON library for JSON parsing
- Community contributions and testing

---

**Note**: This project involves high-current electronics (Peltier modules). Always use appropriate fuses, heat sinks, and safety measures. Never operate without proper cooling on both sides of the Peltier module

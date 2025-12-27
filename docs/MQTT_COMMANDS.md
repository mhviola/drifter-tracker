# MQTT IoT Panel Commands

## ⚙️ Logging Mode Configuration

At the top of `src/main.cpp` (around line 47):

```cpp
const bool autoLogGPS = false; // Set to false = only log when commanded
                                // Set to true = auto-log every 5 seconds
```

**Command-Only Mode (false)**: Device only saves GPS data when you send `LOG_NOW` command  
**Auto-Logging Mode (true)**: Device automatically saves GPS data every 5 seconds

---

## Setup Your IoT MQTT Panel App

### Connection Settings
- **Broker**: `broker.hivemq.com`
- **Port**: `1883`
- **Client ID**: Any unique name (e.g., "MyPhone123")

### Topics to Configure

#### Subscribe Topic (Receive from Floater)
- **Topic**: `floater/status`
- This is where you'll see responses from your floater

#### Publish Topic (Send to Floater)
- **Topic**: `floater/commands`
- This is where you send commands to your floater

---

## Available Commands

### 1. GET_LOC
**What it does**: Requests the current GPS location from the floater (doesn't save to SD)

**How to use**:
- Create a button in IoT MQTT Panel
- Set it to publish `GET_LOC` to topic `floater/commands`

**Response** (on `floater/status`):
```
Location: 34.052200, -118.243700 | Alt: 10.5m | Sats: 8 | 2025-12-24 15:30:45
```

---

### 2. LOG_NOW 💾
**What it does**: Saves the current GPS location to SD card immediately

**When to use**: 
- When in command-only mode (`autoLogGPS = false`)
- To manually log a specific location
- To save a waypoint on demand

**How to use**:
- Create a button in IoT MQTT Panel
- Set it to publish `LOG_NOW` to topic `floater/commands`

**Response** (on `floater/status`):
```
Data point logged to SD card
```

---

### 3. LAST_CHANCE ⚠️
**What it does**: Emergency data upload - sends all logged GPS data from the SD card

**When to use**: 
- When the floater is in trouble
- When you need all the data immediately
- As a last resort before potential loss

**How to use**:
- Create a button in IoT MQTT Panel
- Set it to publish `LAST_CHANCE` to topic `floater/commands`
- Make it RED or distinctive so you know it's the emergency button

**Response** (on `floater/status`):
```
LAST_CHANCE activated. Uploading all data...
Status: DateTime: 2025-12-24 15:30:45 | Sats: 8 | Lat: 34.052200, Lon: -118.243700, Alt: 10.5m
LOG: DateTime,Latitude,Longitude,Altitude_m,Satellites,Status
LOG: 2025-12-24 15:25:00,34.052100,-118.243600,10.2,8,OK
LOG: 2025-12-24 15:25:05,34.052150,-118.243650,10.3,8,OK
...
Upload complete: 245 lines sent
```

---

## Example IoT MQTT Panel Setup

### Dashboard Layout

```
┌─────────────────────────────────┐
│  Ocean Floater Control          │
├─────────────────────────────────┤
│                                 │
│  [GET LOCATION]  (Blue button)  │
│                                 │
│  [💾 LOG NOW]    (Green button) │
│                                 │
│  [🚨 LAST CHANCE]  (Red button) │
│                                 │
│  ─────────────────────────────  │
│  Status Display:                │
│  (Shows floater/status messages)│
│                                 │
└─────────────────────────────────┘
```

### Button 1: Get Location
- **Name**: "Get Location"
- **Type**: Button
- **Topic**: `floater/commands`
- **Payload**: `GET_LOC`
- **QoS**: 0 or 1
- **Retained**: No

### Button 2: Log Now
- **Name**: "💾 LOG NOW"
- **Type**: Button
- **Topic**: `floater/commands`
- **Payload**: `LOG_NOW`
- **QoS**: 1
- **Retained**: No
- **Color**: Green

### Button 3: Last Chance
- **Name**: "🚨 LAST CHANCE"
- **Type**: Button
- **Topic**: `floater/commands`
- **Payload**: `LAST_CHANCE`
- **QoS**: 1 (important message)
- **Retained**: No
- **Color**: Red

### Display Panel
- **Name**: "Floater Status"
- **Type**: Text/Log Display
- **Topic**: `floater/status`
- **Shows**: All messages from the floater

---

## Technical Details

### Topic Structure
This floater uses **generic topics** for simplicity:
- Command topic: `floater/commands`
- Status topic: `floater/status`
- Map link topic: `floater/status/link`

**Note**: If you plan to deploy multiple floaters, you'll need to implement device-specific topics to avoid conflicts.

### APN Settings
Currently configured for: `data.eiotclub.com`

If you need to change it, edit this line in the code:
```cpp
const char apn[] = "data.eiotclub.com";
```

### MQTT Broker
Using public HiveMQ broker. For production, consider:
- Password-protected MQTT broker
- SSL/TLS encryption
- Private broker instance

### How It Works
1. ESP32 connects to cellular network via SIM7670G
2. Establishes MQTT connection to HiveMQ
3. Subscribes to `floater/commands`
4. Continuously logs GPS data to SD card
5. When you press a button in your phone app:
   - App publishes command to `floater/commands`
   - Floater receives command via MQTT callback
   - Floater processes command and responds to `floater/status`
   - Your app displays the response

---

## Troubleshooting

### "No GPS fix available"
- Wait longer for satellites (can take 5-15 minutes on first boot)
- Ensure GNSS antenna is connected
- Ensure clear view of sky

### MQTT not connecting
- Check SIM card has data plan
- Verify APN settings are correct
- Check cellular signal strength
- Ensure broker.hivemq.com is accessible

### No response to commands
- Check device is powered on
- Verify MQTT connection status in serial monitor
- Check topic names match exactly (case-sensitive)
- Ensure cellular connection is active

---

## Safety Notes

⚠️ **LAST_CHANCE Command**: This command uploads the entire log file. Depending on how long the floater has been running, this could be:
- Hundreds of lines of data
- Several minutes of transmission
- Significant data usage

Use this command when you truly need all the data!


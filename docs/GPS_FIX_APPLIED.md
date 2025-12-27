# GPS Fix Applied - Cellular Interference Issue

## Problem Identified

**Root Cause:** GPS and cellular were competing for the same serial port (SIM7670 module).

### What Was Happening:

1. **Test code worked** because it ONLY used GPS (no cellular interference)
2. **Main code failed** because:
   - `initSIM7670()` started GPS
   - `initCellular()` immediately took over with `modem.init()`
   - TinyGSM library monopolized the serial port
   - GPS data (CGNSSINFO responses) were blocked/ignored
   - Result: `NO_GPS_FIX` even though GPS hardware was working

### The Evidence:

From your terminal output:
```
MQTT connecting... ✓
Device ID: ERROR                    ← Couldn't get IMEI (serial port issue)
Listen: floater//commands           ← Empty ID in topics
DateTime: NO_GPS_FIX                ← GPS not getting data
Sats: N/A                          ← No satellite info
```

---

## Solution Applied

### Changes Made to `main.cpp`:

#### 1. Rewrote `setup()` Function

**Before:**
```cpp
initSIM7670();      // Started GPS
initSDCard();       
initCellular();     // TinyGSM took over serial port immediately
```

**After:**
```cpp
initSDCard();       // SD first (independent)

// Manual GPS init (simple AT commands)
sim7670Serial.println("AT+CGNSSPWR=1");  // Power GPS
sim7670Serial.println("AT+CGNSSMODE=1"); // Set mode
sim7670Serial.println("AT+CGNSSTST=1");  // Start GPS

initCellular();     // Now cellular can share the port
```

**Why This Works:**
- GPS starts BEFORE TinyGSM takes control
- GPS begins acquiring satellites immediately
- TinyGSM and GPS share the serial port cooperatively

#### 2. Modified `requestGNSSInfo()` Function

**Before:**
```cpp
void requestGNSSInfo() {
  sim7670Serial.println("AT+CGNSSINFO");  // Direct serial (conflicts with TinyGSM)
  delay(200);
}
```

**After:**
```cpp
void requestGNSSInfo() {
  // Use TinyGSM's modem object when cellular is active
  if (cellularConnected) {
    modem.sendAT("+CGNSSINFO");
    modem.waitResponse(1000);
  } else {
    sim7670Serial.println("AT+CGNSSINFO");
    delay(200);
  }
}
```

**Why This Works:**
- When cellular is connected, GPS commands go through TinyGSM properly
- TinyGSM handles AT command synchronization
- No conflicts between GPS polling and cellular operations

#### 3. Added Debug Output in `loop()`

Added satellite count display even before GPS fix:
```cpp
if (!gpsTimeValid) {
  Serial.println("⏳ Waiting for GPS fix...");
  if (gpsData.satellites > 0) {
    Serial.printf("   → Satellites detected: %d\n", gpsData.satellites);
  }
}
```

**Why This Helps:**
- You can see if GPS is working even before full fix
- Shows progress (e.g., "Satellites detected: 8")
- Helps diagnose if GPS data is flowing

---

## Expected Behavior Now

### On Startup:

```
=== SD Card Initialization ===
✓ SD Card: 32GB

=== SIM7670G Serial Init ===
✓ Serial port ready

=== GNSS Initialization ===
Starting GNSS (before cellular)...
✓ GNSS Started (will get fix in background)

=== Cellular Connection ===
✓ Modem initialized
✓ SIM ready
...
✓ Cellular ready

MQTT connecting... ✓
Device ID: 867997057166055        ← Now shows IMEI correctly
Listen: floater/166055/commands   ← Proper topic
Speak: floater/166055/status

System Ready!
MQTT: Connected ✓
LED: Green (connected)
Mode: Auto-log every 5 sec
```

### During Operation (every 5 seconds):

**Before GPS Fix:**
```
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
DateTime: NO_GPS_FIX | Sats: N/A | Location: Waiting for fix...
⏳ Waiting for GPS fix...
   → Satellites detected: 8        ← Now shows progress!
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
```

**After GPS Fix (1-5 minutes):**
```
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
DateTime: 2025-12-26 00:15:30 | Sats: 11 | 
Lat: 32.762960, Lon: -117.252270
Alt: 11.0m | Status: OK
📝 Saved to SD: /log_251226_001530.txt
   ✓ Saved to SD
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
```

---

## Technical Details

### SIM7670G Architecture

The SIM7670G module has:
- **One serial UART** for AT commands
- **GPS subsystem** that outputs via AT commands (CGNSSINFO)
- **Cellular subsystem** that uses AT commands

**The Challenge:**
- Both GPS and cellular need the same UART
- TinyGSM library expects exclusive access for cellular
- GPS data must flow concurrently

**The Solution:**
- Start GPS early (before TinyGSM monopolizes)
- Use TinyGSM's `sendAT()` for GPS queries when cellular is active
- This lets TinyGSM multiplex both GPS and cellular commands

### Why the Test Code Worked

The test program (`gps_test.cpp`):
- Used ONLY GPS functions
- No TinyGSM library
- Direct serial port access
- No competition for the UART

### Why Main Code Failed

The original main code:
- Initialized GPS
- Immediately started cellular
- TinyGSM took over the serial port
- GPS responses were lost/blocked
- `parseGNSSInfo()` never received data

---

## Verification Steps

### 1. Check Serial Monitor Output

You should now see:
```
✓ GNSS Started (will get fix in background)
✓ Cellular ready
Device ID: 867997057166055  ← Should show actual IMEI
```

### 2. Watch for Satellite Count

After 30-60 seconds outdoors:
```
   → Satellites detected: 5
   → Satellites detected: 8
   → Satellites detected: 11
```

### 3. Wait for GPS Fix

Within 1-5 minutes outdoors:
```
✓✓✓ GPS TIME LOCK ACQUIRED! ✓✓✓
Location: 32.762960, -117.252270
DateTime: 2025-12-26 00:15:30 UTC
```

### 4. Verify Logging

Check SD card for file like: `/log_251226_001530.txt`

---

## Troubleshooting

### If Still Shows "NO_GPS_FIX":

1. **Check antenna placement**
   - Must be outdoors or by window
   - Cannot get fix indoors

2. **Wait longer**
   - First fix: 1-5 minutes
   - Cold start can take up to 10 minutes

3. **Look for satellite count**
   - If shows "→ Satellites detected: X", GPS is working!
   - Just needs more time for full fix

4. **Check GNSS power**
   - Should see "✓ GNSS Started" at boot
   - If not, GPS wasn't powered on

### If Device ID Shows "ERROR":

This was happening before the fix because TinyGSM couldn't get IMEI. Should be fixed now, but if it persists:

1. SIM7670 communication issue
2. Modem not responding
3. Check 4G DIP switch is ON

---

## Files Modified

- `src/main.cpp`
  - Modified `setup()` function
  - Modified `requestGNSSInfo()` function  
  - Enhanced `loop()` with debug output

---

## Summary

**Problem:** GPS and cellular competing for serial port  
**Solution:** Initialize GPS before cellular, use TinyGSM for GPS queries  
**Result:** Both GPS and cellular should work together now  

**Status:** ✅ Fix uploaded to device  
**Next Step:** Monitor serial output to confirm GPS fix

---

**Fix Applied:** December 25, 2025  
**Version:** main.cpp with concurrent GPS+Cellular support


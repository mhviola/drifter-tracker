# Quick Reference - Ocean Floater GPS Logger

## Current Status
✅ **GPS Working Perfectly!**  
✅ **Code Uploaded & Running**  
✅ **Auto-logging Enabled**

---

## To View Live Data
```bash
cd /Users/marisaviola/Desktop/drifter/newtmp
pio device monitor
```
Press `Ctrl+C` to exit.

---

## To Upload Code
```bash
cd /Users/marisaviola/Desktop/drifter/newtmp
pio run --target upload
```

---

## Files Location
- **Main Code:** `src/main.cpp`
- **GPS Test:** `examples/gps_test.cpp`
- **Test Results:** `GPS_TEST_RESULTS.md`
- **Full Guide:** `GPS_TROUBLESHOOTING_SUMMARY.md`

---

## Current Settings
```cpp
autoLogGPS = true;         // Logs every 5 seconds
apn = "data.eiotclub.com"; // Cellular APN
```

---

## MQTT Commands (if cellular connected)
Send to topic: `floater/<IMEI>/commands`
- `GET_LOC` - Get current position
- `LOG_NOW` - Force log to SD
- `LAST_CHANCE` - Upload all logs

---

## LED Status
- 🟡 Yellow = Initializing/Connecting
- 🔵 Blue = Searching for GPS
- 🟢 Green = GPS Locked & Connected
- 🔴 Red = Error/No Signal

---

## Test Results Summary
- **Location:** San Diego, CA (32.76°N, 117.25°W)
- **Satellites:** 11 detected
- **Fix Time:** < 10 seconds
- **Accuracy:** 3-5 meters
- **Status:** ✅ Everything Working

---

## Need Help?
See `GPS_TROUBLESHOOTING_SUMMARY.md` for complete guide.


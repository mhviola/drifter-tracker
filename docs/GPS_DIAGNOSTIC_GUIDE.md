# GPS Diagnostic Guide

## Quick Test Instructions

I've created a simplified GPS test program (`src/gps_test.cpp`) that will help determine if your GPS issue is hardware or software related.

### Step 1: Hardware Checklist

**CRITICAL - Check these BEFORE running test:**

- [ ] **GPS Antenna** - Connected to the white GNSS antenna socket (not the 4G antenna!)
- [ ] **4G DIP Switch** - Must be **ON** (powers the SIM7670G module)
- [ ] **USB-C Cable** - Connected for power
- [ ] **Antenna Location** - GPS antenna placed **OUTDOORS** or by a window
  - ⚠️ GPS **WILL NOT WORK** indoors (away from windows)
  - ⚠️ GPS **WILL NOT WORK** in cloudy/rainy weather (weakened signal)
  - ⚠️ First fix can take **1-5 minutes** outdoors

### Step 2: Run the Diagnostic Test

1. **Temporarily rename your main.cpp:**
   ```bash
   cd /Users/marisaviola/Desktop/drifter/newtmp/src
   mv main.cpp main.cpp.backup
   mv gps_test.cpp main.cpp
   ```

2. **Upload and monitor:**
   ```bash
   cd /Users/marisaviola/Desktop/drifter/newtmp
   pio run --target upload && pio device monitor
   ```

3. **Watch the serial output** - It will show:
   - AT command responses (checking if modem communication works)
   - NMEA sentence count (raw GPS data)
   - Status reports every 5 seconds
   - GPS coordinates when lock is acquired

### Step 3: Interpret Results

#### ✅ GOOD SIGNS (GPS hardware is working):
- NMEA sentences count is increasing
- "Satellites visible: X" shows > 0
- Eventually shows "GPS LOCK ACQUIRED!"
- LED turns **GREEN** when locked

#### ⚠️ WARNING SIGNS (GPS hardware might be broken):
- "NO NMEA DATA RECEIVED" after 2+ minutes
- NMEA count stays at 0
- LED turns **RED** after 2 minutes
- No response to AT commands

---

## Common Issues and Solutions

### Issue: "NO NMEA DATA RECEIVED"

**Likely Causes:**
1. **4G DIP switch is OFF** - Most common! Check the back of the board
2. **GPS antenna not connected** - Check white GNSS port
3. **Wrong antenna port** - Make sure using GNSS port, not 4G port
4. **Faulty antenna** - Antenna cable damaged

**Solutions:**
- Power off device
- Double-check 4G DIP switch is in ON position
- Disconnect and reconnect GPS antenna firmly
- Try a different GPS antenna if available

### Issue: "Satellites visible: 0" for many minutes

**Likely Causes:**
1. **Antenna indoors** - GPS needs clear sky view
2. **Antenna facing wrong way** - Some antennas are directional
3. **Obstructed view** - Buildings, trees, or metal blocking signal
4. **Bad weather** - Clouds and rain weaken GPS signals

**Solutions:**
- Move antenna to window sill or outside
- Point antenna upward toward sky
- Wait 5-10 minutes for first fix (cold start)
- Try on a clear day

### Issue: "Satellites visible: 3-5" but no fix

**This is NORMAL!** GPS needs at least **4 satellites** for 2D fix, and **6+ for good accuracy**. Keep waiting - fix is coming!

---

## What the LED Colors Mean

- **YELLOW** = Initializing GPS module
- **BLUE** = Searching for satellites
- **GREEN** = GPS locked! 🎉
- **RED** = No data after 2 minutes (likely hardware issue)

---

## Expected Timeline

- **0-30 seconds**: Initialization, LED yellow then blue
- **30-120 seconds**: Searching for satellites (normal)
- **1-5 minutes**: First GPS fix acquired (LED turns green)
- **After first fix**: Subsequent fixes take < 30 seconds (hot start)

---

## Hardware Troubleshooting

### If NO NMEA data after 2 minutes:

1. **Check power to SIM7670G:**
   ```
   - 4G DIP switch ON? (back of board)
   - USB-C cable providing enough power?
   - Try different USB port/power supply
   ```

2. **Check antenna connection:**
   ```
   - Connected to correct port (white GNSS port)?
   - Pushed in firmly?
   - Cable not damaged?
   ```

3. **Test modem communication:**
   - Watch the serial output for "AT" command responses
   - If no response to "AT" commands → modem not powered
   - If "ERROR" responses → modem powered but GNSS issue

### If you see NMEA data but no satellites:

This means hardware is working! The issue is signal reception:
- Move antenna outdoors
- Wait longer (up to 10 minutes for cold start)
- Try on a clear day
- Make sure antenna has clear view of sky

---

## Restoring Original Code

When done testing:

```bash
cd /Users/marisaviola/Desktop/drifter/newtmp/src
mv main.cpp gps_test.cpp
mv main.cpp.backup main.cpp
```

---

## Next Steps Based on Results

### If GPS works in test but not in your main code:
→ Software issue - something in the full code is interfering
→ Possible: MQTT/cellular initialization blocking GPS
→ Solution: Adjust initialization timing or order

### If GPS doesn't work in test:
→ Hardware issue - antenna, switch, or module problem
→ Check all physical connections
→ May need hardware replacement

---

## Additional AT Commands for Manual Testing

If you want to manually test (via serial monitor), try:

```
AT                          # Test basic communication
AT+CGNSSPWR?                # Check GNSS power status
AT+CGNSSPWR=1               # Power on GNSS
AT+CGNSSINFO                # Request GPS data
AT+CGPSINFO                 # Alternative GPS info command
AT+CGNSSMODE?               # Check GNSS mode
```

---

## Questions to Answer

After running the test for 5-10 minutes, you should be able to answer:

1. ✅ or ❌ Do you see NMEA sentences counting up?
2. ✅ or ❌ Do you see any satellites? How many?
3. ✅ or ❌ Did you get a GPS lock (green LED)?
4. ✅ or ❌ Are AT commands getting responses?

**Share these answers and I can help diagnose further!**


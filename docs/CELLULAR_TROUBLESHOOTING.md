# Cellular Connection Troubleshooting

## 🔴 Your Current Issue: Registration Denied (Status 3)

### What Your Device Shows:
```
IMSI: 206018066383514  → Norwegian SIM (Telenor)
Reg status: 3          → Registration DENIED
Signal: 13-16          → Good signal (antenna works!)
APN: telenor.smart     → Updated for Telenor
```

### What This Means:
The cellular network **sees** your device (good signal) but is **refusing** to let it register. This is a SIM/account issue, not a hardware problem.

---

## ✅ Steps to Fix

### Step 1: Verify SIM Data Works in Your Location
Put the SIM back in your phone **in the exact same location** as the board:
1. Turn off WiFi
2. Enable Mobile Data
3. Check if you're roaming (status bar shows "R")
4. Try to load a webpage
5. **Important**: Test DATA, not just calls/SMS

**If data doesn't work in phone** → Contact Telenor to enable roaming
**If data works in phone** → Continue to Step 2

### Step 2: Check Roaming Settings
This is a **Telenor Norway SIM**, likely used outside Norway.

**Call Telenor or log into account:**
- Ensure international roaming is ACTIVE
- Verify data roaming is enabled (not just voice)
- Ask if IoT devices are blocked
- Ask if M2M (machine-to-machine) devices require special plan

**Telenor Norway Contact:**
- Phone: 05800 (from Norway) or +47 915 05800
- Website: telenor.no

### Step 3: Try Different APN Settings

The code is now set to `telenor.smart`. Try these in order:

**Option 1: telenor.smart** (default)
```cpp
const char apn[] = "telenor.smart";
```

**Option 2: telenor**
```cpp
const char apn[] = "telenor";
```

**Option 3: telenor.mobil**
```cpp
const char apn[] = "telenor.mobil";
```

To change: Edit line ~33 in `src/main.cpp`

### Step 4: Check IMEI Registration
Some carriers require IMEI registration for data devices.

**Your IMEI:** `864643060214048`

Contact Telenor and ask:
- "Does this IMEI need to be registered?"
- "Is this IMEI blocked or restricted?"
- "Can this IMEI use data services?"

---

## 🔍 Understanding Registration Status

Your device shows **Reg Status: 3** constantly. Here's what each means:

| Status | Meaning | What to Do |
|--------|---------|------------|
| **0** | Not registered, not searching | Modem issue, restart device |
| **1** | Registered (home network) ✓ | Success! |
| **2** | Searching | Wait longer, check antenna |
| **3** | **Registration denied** ⚠️ | **YOUR ISSUE** - SIM/account problem |
| **5** | Registered (roaming) ✓ | Success! |

---

## 🌍 Roaming Scenarios

### Scenario A: Using Norwegian SIM in Norway
- Should show Status: **1** (home)
- APN: `telenor.smart` or `telenor`
- Should work immediately

### Scenario B: Using Norwegian SIM Outside Norway (USA, etc.)
- Should show Status: **5** (roaming)
- **Requires:** International roaming enabled by Telenor
- **Requires:** Data roaming active
- May have additional charges

### Scenario C: IoT SIM (eIOT Club, Hologram, etc.)
- Always shows Status: **5** (always roaming)
- APN specific to IoT provider
- No "roaming charges" - built into plan

---

## 🛠️ Alternative Solutions

### Option 1: Use a Different SIM
If Telenor won't enable roaming for IoT devices, consider:

**IoT-Specific SIMs:**
- **Hologram** (hologram.io) - Global IoT SIM
  - APN: `hologram`
  - Works in 200+ countries
  
- **Twilio Super SIM** (twilio.com/iot)
  - APN: `super`
  - Good for prototypes
  
- **eIOT Club** (eiotclub.com)
  - APN: `data.eiotclub.com`
  - Budget-friendly

**Consumer SIMs that work well:**
- T-Mobile US (often works in IoT devices)
- Three UK (good IoT support)
- Check local MVNOs (often less restrictive)

### Option 2: Contact Telenor Business/IoT Division
Consumer SIMs sometimes block IoT devices. Telenor may have:
- Business data plans
- IoT/M2M specific plans
- Device whitelisting service

---

## 📋 What to Tell Telenor Support

**Script to use:**
> "I have a Telenor SIM (IMSI: 206018066383514) that works in my phone but won't register in an IoT device. The device sees good signal but gets registration status 3 (denied). I need:
> 1. International data roaming activated
> 2. IMEI 864643060214048 enabled for data
> 3. Correct APN settings for IoT devices
> Can you help?"

---

## 🧪 Quick Test Commands

If you have access to AT commands, try these directly:

```
AT+COPS?          # Check current operator
AT+CREG?          # Check registration status
AT+CEREG?         # Check LTE registration
AT+CSQ            # Check signal quality
AT+CGDCONT?       # Check APN settings
AT+CPIN?          # Check SIM status
```

---

## ✅ Success Indicators

You'll know it's working when you see:
```
[10s] Reg status: 5 Signal: 15  ← Status 5 = Roaming!
✓ Registered after 12 seconds (roaming)
Network Operator: T-Mobile (or local carrier)
Connecting to APN: telenor.smart... ✓ connected
✓ GPRS connected
IP Address: 10.123.45.67
```

---

## 🆘 Still Not Working?

1. **Try SIM in phone in EXACT same location**
   - If data doesn't work → Carrier issue
   - If data works → Possible IMEI/device block

2. **Check if phone shows LTE/4G**
   - If phone only shows 3G → Area may not have LTE
   - Try changing network mode to 3G in code

3. **Look for pattern:**
   - Status stuck at 2 → Network not found
   - Status stuck at 3 → Account/permission issue
   - Status 0 → Hardware/modem issue

4. **Last resort:**
   - Get a known-working IoT SIM (Hologram trial, etc.)
   - Verify hardware works with different SIM
   - Then address Telenor SIM separately

---

## 📞 Support Contacts

**Telenor Norway:**
- Customer Service: 05800 / +47 915 05800
- Business/IoT: +47 915 09000
- Website: telenor.no

**Hardware (Waveshare):**
- If you suspect hardware issue after trying different SIM
- forum.waveshare.com

**Good Luck! 🍀**


# Network Scanning Feature - Quick Guide

## ✅ Fixed Compilation Error
**Error**: Duplicate `String regStatus` declaration  
**Status**: ✅ Fixed (removed duplicate at line 399-402)

## 🔍 New Network Scanning Feature

### What Was Added:

**1. Manual Operator Selection (Line 43-47)**
```cpp
const char manualOperator[] = "";
```
- Leave empty `""` for automatic network scanning
- Or force specific carrier: `"310410"` (AT&T), `"310260"` (T-Mobile)

**2. Automatic Network Discovery**
The code now:
- Scans for ALL available cellular networks (takes 30-90 seconds)
- Shows you what carriers are visible
- Automatically tries each carrier in priority order:
  1. AT&T (310410) - often best for roaming
  2. T-Mobile (310260)
  3. Verizon (311480)
- Waits 30 seconds for each carrier to respond
- Falls back to automatic if scan times out

---

## 📱 What You'll See

### Successful Scan:
```
IMSI: 206018066383514

Scanning for available networks...
(This takes 30-60 seconds - be patient!)
Available networks:
+COPS: (1,"AT&T","AT&T","310410",7),(1,"T-Mobile","T-Mobile","310260",7),(3,"Verizon","Verizon","311480",7)

→ Found AT&T (310410), trying to connect...
  AT&T selection accepted

Checking selected operator...
  Current: AT&T
  Registration: +CREG: 0,5  ← 5 = Roaming Success!

Waiting for network registration...
[0s] Reg status: 5 Signal: 15
✓ Registered after 3 seconds (roaming)
```

### What the Numbers Mean:
In the network list: `(1,"AT&T","AT&T","310410",7)`
- **1** = Available
- **2** = Currently selected
- **3** = Forbidden (carrier blocking you)
- **310410** = Network code (MCC+MNC)
- **7** = LTE

---

## 🎯 How to Use

### Option 1: Automatic (Recommended First Try)
```cpp
const char manualOperator[] = "";  // Leave empty
```
- Upload and run
- Wait for scan results (60-90 seconds)
- See which carriers are found
- Code will try each automatically

### Option 2: Force Specific Carrier
After seeing scan results, if one looks promising:

**Force AT&T:**
```cpp
const char manualOperator[] = "310410";
```

**Force T-Mobile:**
```cpp
const char manualOperator[] = "310260";
```

**Force Verizon:**
```cpp
const char manualOperator[] = "311480";
```

Then upload and see if that specific carrier works.

---

## 🔬 Interpreting Results

### Scenario A: Scan Shows Carriers, Status Still 3
```
Available networks: (1,"AT&T"...), (1,"T-Mobile"...)
[0s] Reg status: 3 Signal: 15
```
**Meaning**: Networks are visible but ALL are denying your SIM  
**Cause**: SIM roaming not enabled or carrier blocks all IoT devices  
**Fix**: Contact Telenor to enable roaming

### Scenario B: Scan Shows (3,"Carrier"...)
```
Available networks: (3,"AT&T","AT&T","310410",7)
```
**Meaning**: That carrier is explicitly forbidding your device  
**Cause**: Carrier blocks your IMEI or SIM provider  
**Fix**: Try different carrier or different SIM

### Scenario C: Scan Shows Network, Status Changes to 5
```
→ Found AT&T (310410), trying to connect...
[0s] Reg status: 5 Signal: 15
✓ Registered after 5 seconds (roaming)
```
**Meaning**: 🎉 SUCCESS! You're roaming on AT&T  
**Next**: Should connect to GPRS and MQTT

### Scenario D: Scan Times Out
```
⚠️  Network scan timeout (this is common)
Continuing with automatic selection...
```
**Meaning**: Scan took too long, not necessarily a problem  
**Action**: Code continues with automatic mode anyway

---

## 🛠️ Troubleshooting

### All Carriers Show Status (3)
Your SIM is blocked by all US carriers:
1. Verify international roaming enabled with Telenor
2. Check if data (not just voice) roaming is active
3. Try SIM in phone at same location to confirm it works
4. Consider IoT-specific SIM (Hologram, etc.)

### Scan Hangs / Times Out
Normal behavior in some areas:
- Code will timeout after 90 seconds
- Automatically continues with auto-select
- If this keeps happening, set manual carrier

### One Carrier Works, Others Don't
This is good! Your SIM has agreement with one carrier:
- Note which one works
- Set `manualOperator` to that carrier code
- Speeds up connection on next boot

---

## 📊 Common Carrier Codes

### USA
- **310410**: AT&T
- **310260**: T-Mobile  
- **311480**: Verizon
- **310410**: FirstNet (AT&T FirstNet)
- **312530**: Sprint (T-Mobile)

### Testing
If you want to test with different carriers in code:
1. Run automatic scan once
2. Note all available carrier codes from output
3. Try each manually one by one
4. See which accepts your registration

---

## 🎓 What This Tells Us

The scan results will definitively show:
1. **Which US carriers are in range** (physical coverage)
2. **Which carriers allow your device** (status 1 vs 3)
3. **Which one your SIM can use** (registration success)

This is excellent diagnostic information for troubleshooting your Telenor SIM roaming issue!

---

## ✅ Ready to Test

The code is ready to upload. You'll get comprehensive diagnostics about:
- What networks are available
- Which ones accept your SIM
- Exactly where the connection fails (if it does)

Good luck! 🍀📡


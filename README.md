# SECURE BANK - ATM System

A complete ATM (Automated Teller Machine) simulation system built in C with a modern web-based user interface. Perfect for university project exhibitions!

## 📁 Project Structure

```
atm-simulation/
├── src/
│   ├── main.c          # Web server & API handlers (Windows Sockets)
│   └── atm.c           # ATM business logic (withdraw, deposit, transfer, etc.)
├── include/
│   ├── atm.h           # Header file with structures & function declarations
│   └── civetweb.h      # HTTP library header (reference only)
├── ui/
│   ├── index.html      # Login page
│   ├── dashboard.html  # Main dashboard
│   ├── history.html    # Transaction history
│   ├── style.css       # Professional ATM-themed styling
│   └── script.js       # Frontend JavaScript
├── data/
│   ├── accounts.txt    # Bank accounts database
│   └── transactions.txt # Transaction log
├── atm.exe             # Compiled executable
└── README.md           # This file
```

## 🚀 How to Run

### Step 1: Compile (Already Done!)
The project has been pre-compiled. If you need to recompile:

```bash
cd "D:/BS CS - 26/Computer programming/Theory/atm simulation"
gcc -o atm.exe src/main.c src/atm.c -lws2_32
```

### Step 2: Run the Server

Double-click `atm.exe` OR run in command prompt:

```bash
.\atm.exe
```

You should see:

```
========================================
       SECURE BANK - ATM SYSTEM
========================================
  🌐 Web Server Running
  📍 Open: http://localhost:8080
  💻 Login Page: http://localhost:8080/index.html
========================================
  Press CTRL+C to stop the server
========================================
```

### Step 3: Open in Browser

On the **same computer**, open any web browser and go to:

```
http://localhost:8080
```

```
taskkill /F /IM atm.exe && gcc -o atm.exe src/main.c src/atm.c -lws2_32 && atm.exe
```

## 🖥️ For Project Exhibition (Multiple Computers)

### On the Exhibition Computer:

1. Connect to a **WiFi router** or **mobile hotspot**
2. Find the computer's IP address:
   - Open Command Prompt
   - Type: `ipconfig`
   - Look for "IPv4 Address" (e.g., `192.168.1.100`)

3. Start the ATM server: `.\atm.exe`

4. **Firewall**: Allow the program through firewall when prompted

### On Visitor's Phones/Laptops:

1. Connect to the **same WiFi network**
2. Open browser
3. Go to: `http://192.168.1.100:8080`
   *(replace with actual IP address)*

## 👤 Test Accounts

| Account Number | PIN  | Customer Name  | Balance  |
|---------------|------|---------------|----------|
| 1001          | 1234 | Ahmed Hassan   | Rs 50,000 |
| 1002          | 5678 | Fatima Khan    | Rs 75,000 |
| 1003          | 4321 | Omar Ali       | Rs 30,000 |

## ✨ Features

### 🔐 Secure Login
- 4-digit PIN authentication
- Session management via browser sessionStorage

### 💰 Banking Operations
- **Balance Inquiry** - View current account balance
- **Cash Withdrawal** - Withdraw any amount (min Rs 100)
- **Cash Deposit** - Deposit any amount (min Rs 100)
- **Fast Cash** - Quick withdrawal: Rs 500, 1,000, 2,000, 5,000, 10,000, 20,000
- **Fund Transfer** - Transfer money to another account
- **Change PIN** - Update your 4-digit PIN

### 📜 Transaction History
- View all past transactions
- Filter by transaction type (Deposit/Withdraw/Transfer)
- Filter by date
- Summary cards showing totals

### 🎨 Modern UI
- Professional ATM-themed design
- Responsive layout (works on mobile)
- Real-time feedback with toast notifications
- Animated transitions

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────┐
│                    Browser (UI)                      │
│   index.html → dashboard.html → history.html         │
│          (HTML + CSS + JavaScript)                    │
└──────────────────────┬──────────────────────────────┘
                       │ HTTP Requests (JSON)
                       ▼
┌─────────────────────────────────────────────────────┐
│              Web Server (main.c)                     │
│         Windows Sockets - Port 8080                  │
│                                                      │
│   ┌─────────┐  ┌──────────┐  ┌───────────┐          │
│   │  Login  │  │ withdraw │  │ deposit   │          │
│   │ Handler │  │ Handler  │  │ Handler   │          │
│   └────┬────┘  └────┬─────┘  └─────┬─────┘          │
│        │            │             │                 │
│   ┌────┴────────────┴─────────────┴────┐            │
│   │        ATM Logic (atm.c)            │            │
│   │  verifyPin, withdraw, deposit,      │            │
│   │  transfer, viewBalance, etc.        │            │
│   └─────────────────┬──────────────────┘            │
│                      │                               │
└──────────────────────┼───────────────────────────────┘
                       ▼
┌─────────────────────────────────────────────────────┐
│                   Data Files                         │
│   accounts.txt     →  Stores account info            │
│   transactions.txt →  Logs all transactions          │
└─────────────────────────────────────────────────────┘
```

## 🔧 Technologies Used

| Component | Technology |
|-----------|------------|
| Backend | C Programming |
| HTTP Server | Windows Sockets (Winsock2) |
| Frontend | HTML5, CSS3, JavaScript |
| Data Storage | Plain Text Files |
| Architecture | Client-Server (REST API) |

## 📋 Exhibition Checklist

- [ ] Computer/laptop with the project folder
- [ ] WiFi router or mobile hotspot
- [ ] `atm.exe` running and visible
- [ ] Browser tested on localhost
- [ ] Test accounts verified working
- [ ] Power cable / backup battery
- [ ] Extension board for multiple outlets

## 🎯 Demonstration Script

1. **Start**: Run `atm.exe`, show the console window
2. **Login**: Use account 1001, PIN 1234
3. **Show Dashboard**: Point out balance card and quick actions
4. **Withdraw**: Try withdrawing Rs 5,000
5. **Check History**: Show the transaction appeared
6. **Transfer**: Transfer Rs 1,000 to account 1002
7. **Change PIN**: Show PIN change feature
8. **Logout**: Demonstrate session end

## ⚠️ Important Notes

- The server **must stay running** for the browser to work
- Press **CTRL+C** in the console to stop the server
- All data persists in the `data/` folder
- If accounts get messed up, edit `data/accounts.txt`

## 🛠️ Troubleshooting

### "Port 8080 is already in use"
```bash
# Change port in main.c line 10:
# #define PORT "8080"  →  #define PORT "9090"
# Recompile and run
```

### Browser shows "Connection Refused"
- Make sure `atm.exe` is running
- Check firewall settings
- Verify the IP address (use `ipconfig`)

### Page doesn't load correctly
- Make sure all files are in the `ui/` folder
- Check that you're using the correct URL

---

**Good luck with your project exhibition!** 🎓

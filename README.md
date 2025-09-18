# Blockchain-Based Process Auditing in Operating Systems

Full-stack project: C backend (OpenSSL SHA-256), Python Flask API, SQLite, and Web UI.

## Project Structure

```
processchain OS/
├── backend/
│   ├── main.c
│   ├── blockchain.c
│   ├── blockchain.h
│   ├── log_capture.c
│   ├── log_capture.h
│   └── Makefile
├── api/
│   ├── app.py
│   └── requirements.txt
├── web/
│   ├── index.html
│   ├── style.css
│   └── script.js
├── db.sqlite3 (created at runtime)
└── README.md
```

## Features
- Captures real-time processes (Windows using ToolHelp, Linux using /proc)
- Creates an immutable blockchain with SHA-256 via OpenSSL
- Verifies chain integrity
- JSON output and file persistence
- Flask REST API and SQLite storage
- Web UI to start audits, view blocks, verify, and export

## Prerequisites

### Windows
- MinGW-w64 (gcc)
- OpenSSL (Win32/Win64) and development headers
- Python 3.10+

### Linux (Debian/Ubuntu)
- build-essential, libssl-dev
- Python 3.10+

## Build Backend (C)

### Windows (PowerShell)
1. Open PowerShell in `processchain OS/backend`.
2. Adjust OpenSSL include/lib paths in `Makefile` if needed.
3. Build:
```
make
```
Or directly with gcc:
```
gcc main.c blockchain.c log_capture.c -I"C:/OpenSSL/include" -L"C:/OpenSSL/lib" -lssl -lcrypto -lpsapi -ladvapi32 -o blockchain.exe
```

### Linux
```
make install-deps-linux
make
```

## Run Backend
```
# In processchain OS/backend
./blockchain -j -c 5 -i 2   # Linux
blockchain.exe -j -c 5 -i 2 # Windows
```
Flags:
- `-j` JSON output
- `-c N` capture N rounds
- `-i N` interval seconds
- `-v` verify integrity at end

## Run API
```
# In processchain OS/api
python -m venv .venv
. .venv/Scripts/Activate.ps1  # Windows PowerShell
# or: source .venv/bin/activate  # Linux
pip install -r requirements.txt
python app.py
```
API base: `http://localhost:5000/api`
- POST `/audit/run` { capture_count, interval }
- GET `/status`
- GET `/database/blocks`
- POST `/blockchain/verify`

## Run Web UI
Open `processchain OS/web/index.html` in a browser. The UI calls the Flask API.

## Notes
- Ensure the compiled backend resides at `processchain OS/backend/blockchain(.exe)` so the API can find it.
- SQLite file `db.sqlite3` is created by the API upon first run.
- Windows user and start time are simplified; extend with WMI/ETW for richer data if desired.

## Troubleshooting
- OpenSSL link errors on Windows: verify `OPENSSL_INCLUDE` and `OPENSSL_LIB` in Makefile and that `libcrypto`/`libssl` are present.
- Access denied when listing processes: run as Administrator (Windows) or with necessary privileges.
- CORS/network: Flask enables CORS; ensure browser can reach `http://localhost:5000`.

## License
MIT



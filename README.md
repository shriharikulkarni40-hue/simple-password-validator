# Simple Password Validator

> A college hackathon project combining a modern, responsive **Antigravity-built HTML/CSS/JavaScript frontend** with a memory-safe, zero-dependency **C11 HTTP backend API** for real-time password strength validation.

---

## 1. Project Introduction

**Simple Password Validator** is a full-stack security utility web application designed to help users evaluate password strength in real time before submitting credentials to any system. Built with a clean, responsive browser interface and a modular **C11 backend server**, the project demonstrates how modern web frontends can communicate over HTTP/JSON with a high-performance, security-conscious C backend without storing or logging sensitive user passwords.

---

## 2. Real-World Problem Statement

Weak and predictable passwords remain one of the most common causes of unauthorized account access and credential compromise. Many everyday web forms either:
- Provide vague error messages only **after** form submission (e.g., *"Invalid password"*), frustrating users,
- Omit clear visibility into which specific security rule failed, or
- Accidentally log or persist raw input payloads on the backend during validation.

Users and beginner developers need an immediate, transparent, and privacy-respecting password validation workflow that enforces strong baseline rules while explaining each requirement clearly.

---

## 3. Proposed Solution

**Simple Password Validator** solves this by pairing:
1. **An interactive, real-time frontend** (`index.html`, `style.css`, `script.js`) that gives instant visual feedback—highlighting each of the 5 security rules with a green tick (`✓`) or red cross (`✕`), updating a color-coded strength bar (`Weak`, `Medium`, `Strong`), and displaying an `Accepted` or `Rejected` verdict.
2. **A lightweight C11 REST API backend** (`backend/`) that accepts JSON validation requests at `POST /validate`, validates inputs with strict bounds and control-character checks, returns structured JSON rule results, and immediately wipes temporary memory buffers using `secure_zero_memory()` without ever logging or storing passwords.

---

## 4. Project Objectives

- Enforce five industry-standard baseline password rules (length, uppercase, lowercase, numeric digit, and special character).
- Deliver immediate, easy-to-understand visual feedback (`Weak` / `Medium` / `Strong` and `Accepted` / `Rejected`).
- Implement a clean, modular, cross-platform C backend using standard C11 and native OS sockets (Winsock2 on Windows, POSIX sockets on Linux/macOS).
- Ensure strict input safety (`NULL`, empty, oversized `> 128` characters, malformed JSON, and control-character rejection) and zero password retention.
- Keep the codebase well-structured, documented, and easy to demonstrate in a college hackathon setting.

---

## 5. Features and Functionalities

### Frontend Features
- **Password Input Field** (`#password-input`) with `autocomplete="new-password"` and `spellcheck="false"`.
- **Show / Hide Password Button** (`#toggle-visibility-btn`) that toggles between masked (`password`) and plain text (`text`) with accessible `aria-pressed` and eye/eye-off SVG icons.
- **Live 5-Rule Checklist** displaying a green tick (`✓`) when satisfied and a red cross (`✕`) when unmet.
- **Password Strength Indicator** (`Weak`, `Medium`, `Strong`) with a smoothly animated progress bar (`aria-valuenow`: `0`, `33`, `66`, `100`).
- **Accepted / Rejected Status Banner** showing `"Accepted — Strong password!"` when all 5 rules pass, or `"Rejected — Meet all rules above"` (and backend error reasons when applicable).
- **Clear Button** (`#clear-btn`) that empties the input, re-masks visibility if shown, resets all 5 rules and strength state, and refocuses the input.
- **Responsive Design** tuned for desktop and mobile viewports (`@media (max-width: 480px)`).
- **Graceful Offline Fallback**: Automatically evaluates locally in `script.js` if the C backend server on port `8080` is not running.

### Backend Features (C11)
- **HTTP/1.1 REST API** on port `8080` (`POST /validate`, alias `POST /api/validate`, `GET /api/health`, `OPTIONS /validate`).
- **CORS Support** (`Access-Control-Allow-Origin: *`, `GET, POST, OPTIONS`, `Content-Type`, `Cache-Control: no-store`).
- **Zero-Allocation JSON Parser & Serializer** (`json_util.c`) with bounds checking and escape handling.
- **Zero Password Logging or Storage**: Logs only `[HTTP] <METHOD> <PATH> -> <STATUS>` and wipes temporary stack buffers (`password_buf`, `request_buf`) immediately after validation via `secure_zero_memory()`.
- **Built-in C Self-Test Suite** (`--test` flag).

---

## 6. Technologies Used

| Layer | Technology / Details |
| --- | --- |
| **Frontend UI** | HTML5, CSS3 (Flexbox, frosted glass card UI, CSS animations, media queries), Vanilla JavaScript (`fetch`, `AbortController`) |
| **Frontend Dev Server** | Node.js (`node:http`, `node:fs`, `node:path`) serving static assets on port `5500` |
| **Backend Language** | C11 (`-std=c11 -Wall -Wextra -Werror -O2`) |
| **Networking (C)** | Winsock2 (`-lws2_32`) on Windows; POSIX `<sys/socket.h>` on Linux/macOS |
| **Compiler & Build** | MinGW GCC (`gcc`) / Clang / `Makefile` |

---

## 7. System Architecture

```mermaid
flowchart TD
    User["User Browser\n(http://localhost:5500)"]
    FE["Frontend Server\nserver.js (Port 5500)"]
    UI["Frontend App\nindex.html + style.css + script.js"]
    API["C HTTP Server\nbackend/http_server.c (Port 8080)"]
    JSON["JSON Parser & Serializer\nbackend/json_util.c"]
    VAL["Validation Engine\nbackend/validator.c"]
    WIPE["Memory Wipe\nsecure_zero_memory()"]
    FALLBACK["Local Fallback\nscript.js: evaluateLocally()"]

    User -->|"GET / (index.html, style.css, script.js)"| FE
    FE -->|"Serves static assets (blocks /backend with 403)"| UI
    UI -->|"On input: POST /validate {password}"| API
    API -->|"Validates Content-Length & extracts password"| JSON
    JSON -->|"Passes password string"| VAL
    VAL -->|"Evaluates 5 rules + strength"| WIPE
    WIPE -->|"200 OK JSON response"| UI
    UI -.->|"If C backend offline"| FALLBACK
```

### Project Folder Structure

```text
simple-password-validator/
├── .gitignore                  # Ignores compiled binaries, secrets, logs & OS files
├── index.html                  # Semantic UI structure and 5-rule checklist
├── style.css                   # Responsive dark-slate UI, animations, tick/cross states
├── script.js                   # Frontend state, Show/Hide, Clear, and C API integration
├── server.js                   # Node.js static dev server for frontend (port 5500)
├── README.md                   # Hackathon project documentation
└── backend/
    ├── main.c                  # Entry point (--port <N> server mode, --test self-tests)
    ├── validator.h             # Core validation types, limits, and API declarations
    ├── validator.c             # Rule checks, strength scoring, and secure memory wipe
    ├── json_util.h             # Zero-allocation JSON parser & response formatter interface
    ├── json_util.c             # Safe JSON string extraction and response serialization
    ├── http_server.h           # Cross-platform HTTP/1.1 server interface
    ├── http_server.c           # Winsock2 / POSIX socket server with CORS & /validate
    └── Makefile                # Build rules for Windows (MinGW) and Linux/macOS
```

---

## 8. Frontend and Backend Workflow

1. **Page Load**: The browser requests `http://localhost:5500`, served by `server.js` (`index.html`, `style.css`, `script.js`). Requests to `/backend/` or parent directories are blocked with `403 Forbidden`.
2. **User Input**: As the user types into `#password-input`, `script.js` cancels any pending `fetch` request via `AbortController` and sends an asynchronous `POST http://localhost:8080/validate` request with `Content-Type: application/json` and body `{"password":"<value>"}`.
3. **CORS Preflight**: For cross-origin requests from port `5500` to port `8080`, the browser sends `OPTIONS /validate`, and `http_server.c` responds with `204 No Content` and `Access-Control-Allow-Origin: *`.
4. **Backend Validation**:
   - `http_server.c` reads up to `2048` bytes of headers and `1024` bytes of body (`5`-second socket timeout).
   - `json_util.c` extracts the `"password"` string safely into a stack buffer (`MAX_PASSWORD_LENGTH + 2` = `130` bytes).
   - `validator.c` runs `validate_password()`, computing all 5 rule flags, `passedCount`, `strength`, and `accepted`.
   - `secure_zero_memory()` immediately overwrites `password_buf` and `request_buf` with zeros.
5. **UI Update**: `script.js` reads the JSON response and updates each rule row (`✓` green / `✕` red), the strength bar (`Weak` / `Medium` / `Strong`), and the `Accepted` / `Rejected` banner.

---

## 9. Password Validation Rules

| # | Rule | Check Criteria (Backend `validator.c` & Frontend `script.js`) |
| --- | --- | --- |
| 1 | **Minimum Length** | At least `8` characters (maximum `128` characters enforced by C backend) |
| 2 | **Uppercase Letter** | At least one ASCII uppercase letter (`A–Z`) |
| 3 | **Lowercase Letter** | At least one ASCII lowercase letter (`a–z`) |
| 4 | **Numeric Digit** | At least one digit (`0–9`) |
| 5 | **Special Character** | At least one punctuation/symbol character (`ispunct` or non-ASCII byte; spaces do **not** count) |

**Strength & Verdict Mapping:**
- `0–2` rules passed → **Weak** (`Rejected`)
- `3–4` rules passed → **Medium** (`Rejected`)
- `5` rules passed (with valid characters & length `8–128`) → **Strong** (`Accepted`)
- ASCII control characters (`< 0x20`, `0x7F`, or `\u0000`) or `> 128` characters → **Rejected**

---

## 10. Installation and Setup Instructions

### Prerequisites
- **C Compiler**: GCC (MinGW on Windows; GCC or Clang on Linux/macOS)
- **Node.js**: v18+ (for `server.js` on port `5500`)
- **Web Browser**: Google Chrome (or any modern browser)

### Setup
Navigate to the project directory:
```powershell
cd simple-password-validator
```

---

## 11. How to Compile and Run the C Backend

### Windows (MinGW GCC)
```powershell
gcc -std=c11 -Wall -Wextra -Werror -O2 backend/main.c backend/validator.c backend/json_util.c backend/http_server.c -o backend/validator_server.exe -lws2_32
```
*(Or run `mingw32-make` inside `backend/`.)*

### Linux / macOS (GCC / Clang)
```bash
cd backend
make
```

### Run Built-in C Self-Tests
```powershell
.\backend\validator_server.exe --test
```
Expected output:
```text
All C backend self-tests passed!
```

### Start the C Backend Server (Port `8080`)
```powershell
.\backend\validator_server.exe
```
*(To use a custom port: `.\backend\validator_server.exe --port 8080`)*

### Start the Frontend Server (Port `5500`)
In a second terminal inside `simple-password-validator/`:
```powershell
node server.js
```
Open **`http://localhost:5500`** in Google Chrome.

---

## 12. API Documentation

**Base URL:** `http://localhost:8080`

### `POST /validate` *(alias: `POST /api/validate`)*
Validates a password JSON payload against all 5 rules.

**Request:**
```http
POST /validate HTTP/1.1
Content-Type: application/json

{"password":"Abcdefg1!"}
```

**Success Response (`200 OK`):**
```json
{
  "accepted": true,
  "strength": "Strong",
  "passedCount": 5,
  "totalRules": 5,
  "status": "ok",
  "message": "Accepted — Strong password!",
  "rules": {
    "minLength": true,
    "uppercase": true,
    "lowercase": true,
    "number": true,
    "special": true
  }
}
```

**Error Responses:**
| HTTP Code | Trigger Condition | Example JSON Body |
| --- | --- | --- |
| `400 Bad Request` | Missing/invalid `Content-Length`, malformed JSON, missing `password`, non-string `password`, or `>= 130` chars | `{"error":"'password' field must be a JSON string"}` |
| `405 Method Not Allowed` | Non-`POST` request to `/validate` (except `OPTIONS`) | `{"error":"Method not allowed; use POST /validate"}` |
| `413 Payload Too Large` | Request body exceeds `1024` bytes | `{"error":"Request payload too large"}` |
| `404 Not Found` | Unknown route | `{"error":"Endpoint not found"}` |

### `OPTIONS /validate`
Returns `204 No Content` with CORS headers (`Access-Control-Allow-Origin: *`, `Access-Control-Allow-Methods: GET, POST, OPTIONS`, `Access-Control-Allow-Headers: Content-Type`).

### `GET /api/health` *(alias: `GET /health`)*
Returns `200 OK`:
```json
{
  "status": "ok",
  "service": "simple-password-validator-c"
}
```

---

## 13. Test Cases and Expected Results

All test cases below were executed and verified against the compiled C backend (`--test`) and the live HTTP servers (`5500` and `8080`):

| # | Input / Action | Target | Expected & Verified Result |
| --- | --- | --- | --- |
| 1 | `""` (empty) | `POST /validate` | `200 OK`, `accepted: false`, `strength: "Weak"`, `passedCount: 0`, `status: "empty"` |
| 2 | `"abc"` | `POST /validate` | `200 OK`, `accepted: false`, `strength: "Weak"`, `passedCount: 1`, only `lowercase: true` |
| 3 | `"Abcdefg1"` | `POST /validate` | `200 OK`, `accepted: false`, `strength: "Medium"`, `passedCount: 4`, `special: false` |
| 4 | `"Abcdefg1!"` | `POST /validate` | `200 OK`, `accepted: true`, `strength: "Strong"`, `passedCount: 5`, all 5 rules `true` |
| 5 | `"        "` (8 spaces) | `POST /validate` | `200 OK`, `accepted: false`, `strength: "Weak"`, `minLength: true`, `special: false` |
| 6 | `"Abcdefg1!\n"` | `POST /validate` | `200 OK`, `accepted: false`, `status: "invalid_chars"` |
| 7 | `"A"` × 129 | `POST /validate` | `200 OK`, `accepted: false`, `status: "too_long"` |
| 8 | `{"password": 12345}` | `POST /validate` | `400 Bad Request`, JSON error response |
| 9 | `{"extra": , "password": "abc"}` | `POST /validate` | `400 Bad Request`, JSON parse error |
| 10 | `{}` | `POST /validate` | `400 Bad Request`, missing `password` field error |
| 11 | `GET /validate` | `GET /validate` | `405 Method Not Allowed` |
| 12 | `OPTIONS /validate` | `OPTIONS /validate` | `204 No Content` with CORS headers |
| 13 | `GET /backend/validator.c` | `http://localhost:5500` | `403 Forbidden` (backend files protected from static serving) |
| 14 | Show / Hide & Clear buttons | Frontend UI | Toggles `password` ↔ `text` (`Show` ↔ `Hide`); `Clear` resets input, strength, and rules |

---

## 14. Screenshots

To include UI screenshots in your hackathon submission, capture screenshots while running `http://localhost:5500` in Google Chrome (for example: initial state, `Weak`/`Rejected`, `Strong`/`Accepted`, and mobile view) and save them inside a `docs/screenshots/` folder:

- **Initial State**: `docs/screenshots/initial-state.png` *(add your screenshot here)*
- **Weak / Rejected State**: `docs/screenshots/weak-rejected.png` *(add your screenshot here)*
- **Strong / Accepted State**: `docs/screenshots/strong-accepted.png` *(add your screenshot here)*

---

## 15. Future Enhancements

- **Entropy & Common-Password Check**: Integrate a dictionary/common-password bloom filter in C to reject leaked patterns like `Password123!`.
- **Multi-Threaded / Event-Driven C Server**: Upgrade `http_server.c` with `select()`/`poll()` or worker threads for higher concurrent throughput.
- **HTTPS (TLS) Support**: Wrap socket transport with OpenSSL/mbedTLS for encrypted production deployments.
- **Password Generator**: Add a client-side cryptographically random password generator (`crypto.getRandomValues()`) matching all 5 rules.

---

## 16. Conclusion

**Simple Password Validator** demonstrates a clean, modular separation between a responsive web frontend and a systems-level **C11 HTTP backend**. By combining real-time user feedback with strict input validation, zero-allocation JSON parsing, explicit memory wiping, and comprehensive self-tests, the project provides a practical and security-focused foundation for a college hackathon submission.

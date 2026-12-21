# Online Examination Login System

A small exam login portal with an HTTP server written from scratch in C. No frameworks.

**Live demo:** https://onlineexamlogin.onrender.com

## Features

- Candidate login with ID and password
- Exam briefing screen showing name, paper and time allowed
- Show/hide password, clear error messages, mobile-friendly layout
- Health check at `/health`

**Built with:** C (POSIX sockets), HTML, CSS, JavaScript, Docker

## Run it

With Docker:

```bash
docker build -t online-exam-login .
docker run -p 8080:8080 online-exam-login
```

Or with GCC on Linux, macOS or WSL:

```bash
gcc -O2 -Wall -o server server.c
./server
```

Then open http://localhost:8080

> On Windows, use Docker or WSL. The server uses POSIX sockets, so plain MinGW will not compile it.

## Demo logins

| Candidate ID | Password     |
|--------------|--------------|
| `EXM202601`  | `exam123`    |
| `EXM202602`  | `pass456`    |
| `EXM202603`  | `student789` |
| `EXM202604`  | `student321` |

## Files

| File | Purpose |
|------|---------|
| `server.c` | HTTP server and login check |
| `index.html` | Login and briefing pages |
| `style.css` | Styling |
| `script.js` | Form handling and API call |
| `Dockerfile` | Container build |

## Note

This is a learning project. Candidates are hardcoded and passwords are stored in plain text, so do not use it for real exams.


Data Structures and Algorithms, CA 3 Mini Project, Haldia Institute of Technology
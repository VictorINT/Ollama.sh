# how

**AI-powered Linux terminal assistant** — ask questions in plain language, get distro-aware shell commands, run them with confirmation, and continue the conversation live.

https://github.com/VictorINT/Ollama.sh

## Demo

![how demo](docs/demo.gif)

[Watch full video](docs/demo.mp4) · 28s screen recording

## What it does

`how` collects local system context (distro, kernel, shell, package manager, cwd), sends your question to an [Ollama](https://ollama.com/) LLM, and returns a short answer with the right command for **your** machine. You choose whether to run it — with an interactive session for follow-ups.

```bash
how "how do I check disk space?"
# → df -h
# → y to run, a to ask a follow-up, q to quit
```

## Features

- Natural-language questions in any language (responds in the same language)
- System-aware answers — `apt` on Debian/Ubuntu/Pop!_OS, not `yum`
- Interactive sessions with conversation history (`a` for follow-up)
- Safe command execution with confirmation (`y/N/a/q`)
- Remote Ollama over HTTP — model runs on a separate machine
- Fish shell integration via `how --setup-fish`

## Tech stack

| Layer | Technology |
|-------|------------|
| Language | C++17 |
| Build | CMake |
| HTTP | libcurl |
| JSON | nlohmann/json |
| LLM | Ollama API (`/api/chat`) |
| Default model | `qwen2.5:7b` |

## Quick start

**Requirements:** Linux, CMake 3.16+, C++17 compiler, libcurl, a running Ollama server.

```bash
sudo apt install build-essential cmake libcurl4-openssl-dev

git clone https://github.com/VictorINT/Ollama.sh.git
cd Ollama.sh

cmake -B build
cmake --build build

# optional: install system-wide
sudo cmake --install build
how --setup-fish
```

## Usage

```bash
how "how do I check disk space?"
how --no-exec "what is systemd?"
how --context
how --help
```

### Interactive session

| When | Keys | Action |
|------|------|--------|
| Command prompt | `y` | Run the command |
| Command prompt | `N` | Skip (default) |
| Command prompt | `a` | Add a follow-up instead |
| Command prompt | `q` | Quit |
| After commands | `a` | Ask another question |
| After commands | `q` | Quit |

```text
$ how "how do I check disk space?"

Run: df -h
  y = run   N = skip   a = add follow-up   q = quit
  Choice [y/N/a/q]: y
...
  a = add follow-up   q = quit
  Choice [a/q]: a

Follow-up> what about inode usage?
```

### Options

| Flag | Description |
|------|-------------|
| `--no-exec` | Answer only, no command execution |
| `--host URL` | Ollama API host |
| `--model NAME` | Ollama model |
| `--context` | Print detected system info |
| `--setup-fish` | Install fish shell integration |

### Configuration

```bash
export OLLAMA_HOST=http://192.168.1.6:11434
export OLLAMA_MODEL=qwen2.5:7b
```

## Architecture

```text
question
  → collect system context (/etc/os-release, uname, PATH, ...)
  → build system prompt
  → Ollama POST /api/chat (with conversation history)
  → parse ```bash``` blocks from response
  → [y/N/a/q] run, skip, follow-up, or quit
  → loop on follow-up
```

## Project structure

```text
include/          Public headers
src/              Implementation
  context.cpp     System info collector
  ollama_client.cpp  HTTP client for Ollama API
  prompt.cpp      System prompt builder
  parser.cpp      Extract commands from LLM output
  executor.cpp    Confirm and run commands
  setup_fish.cpp  Fish shell integration
docs/demo.gif     Demo preview (README)
docs/demo.mp4     Full demo video
```

## License

MIT — see [LICENSE](LICENSE).

# how

AI-powered Linux terminal assistant. Ask a question in plain language, get a short answer with the right shell command, optionally run it with confirmation, and keep the conversation going with follow-ups.

## Demo

Upload your demo video to [`docs/demo.mp4`](docs/demo.mp4).

Once uploaded, it will be available at:

https://github.com/VictorINT/Ollama.sh/raw/main/docs/demo.mp4

## Features

- One-shot or multi-turn questions: `how "how do I check disk space?"`
- Interactive sessions — add follow-ups without restarting (`a` to continue)
- Uses system context (distro, kernel, shell, package manager, cwd)
- Talks to a remote [Ollama](https://ollama.com/) instance over HTTP
- Extracts commands from the response and offers to run them (`y/N/a/q`)
- Fish shell integration via `how --setup-fish`

## Requirements

- Linux
- CMake 3.16+
- C++17 compiler
- libcurl (`libcurl4-openssl-dev` on Debian/Ubuntu/Pop!_OS)
- A running Ollama server (local or on your network)

## Build

```bash
sudo apt install build-essential cmake libcurl4-openssl-dev

git clone https://github.com/VictorINT/Ollama.sh.git
cd Ollama.sh

cmake -B build
cmake --build build
```

## Install

```bash
sudo cmake --install build
how --setup-fish
```

`how --setup-fish` writes a fish function to `~/.config/fish/conf.d/how.fish` pointing at the installed binary.

Restart fish or run:

```fish
source ~/.config/fish/conf.d/how.fish
```

## Usage

```bash
how "cum vad spatiul pe disk?"
how --no-exec "how to list open ports"
how --context
how --help
```

### Interactive session

Each `how` run starts a live session. Ollama keeps the full conversation history, so follow-ups understand what you asked before.

**While reviewing commands** — `[y/N/a/q]`:

| Key | Action |
|-----|--------|
| `y` | Run the command |
| `N` | Skip (default) |
| `a` | Add a follow-up message instead of running/skipping |
| `q` | Quit the session |

**After commands finish** (or if the answer had no commands) — `[a/q]`:

| Key | Action |
|-----|--------|
| `a` | Ask another question in the same session |
| `q` | Quit |

Example session:

```text
$ how "cum vad spatiul pe disk?"

Pentru spațiul pe disk: df -h

Run: df -h [y/N/a/q] y
Filesystem      Size  Used Avail Use% Mounted on
/dev/nvme0n1p3  460G  337G   99G  78% /
Exit code: 0

[a]dd follow-up  [q]uit: a
> si inode usage?

Pentru inode usage: df -i

Run: df -i [y/N/a/q] n
Skipped.

[a]dd follow-up  [q]uit: q
```

Use `--no-exec` to skip command prompts but still get the `[a/q]` follow-up loop.

### Options

| Flag | Description |
|------|-------------|
| `--no-exec` | Show answer only, skip command execution |
| `--host URL` | Ollama API host |
| `--model NAME` | Ollama model name |
| `--context` | Print detected system info |
| `--setup-fish` | Install fish shell integration |
| `--help` | Show help |

### Configuration

Defaults are set in code. Override with environment variables or flags:

```bash
export OLLAMA_HOST=http://192.168.1.6:11434
export OLLAMA_MODEL=qwen2.5:7b

how "how do I find large files?"
```

Recommended model: `qwen2.5:7b` (good balance of speed and shell command quality).

## How it works

```text
question
  → collect system context
  → Ollama /api/chat (with conversation history)
  → short answer
  → extract bash code blocks
  → [y/N/a/q] run, skip, follow-up, or quit
  → [a/q] continue session or exit
  → loop on follow-up
```

## Project structure

```text
include/   headers
src/       implementation
docs/      demo video and assets
```

## License

MIT — see [LICENSE](LICENSE).

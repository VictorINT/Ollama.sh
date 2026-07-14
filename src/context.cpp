#include "context.hpp"

#include <sys/utsname.h>
#include <unistd.h>

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// Anonymous namespace: functions here are visible ONLY in this file.
// Like file-level "private" — helpers below cannot be called from main.cpp
// or other modules. Avoids name clashes and keeps the public API small
// (context.hpp exports only collect_context and format_context).
namespace {

// Strip leading/trailing whitespace (e.g. " ubuntu " -> "ubuntu").
std::string trim(const std::string& s) {
    const auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// /etc/os-release wraps some values in quotes: PRETTY_NAME="Pop!_OS 24.04 LTS"
std::string unquote(const std::string& s) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

// Check if a file exists and is executable (X_OK permission).
bool is_executable(const std::string& path) {
    return access(path.c_str(), X_OK) == 0;
}

// Look up a program in PATH (e.g. "apt-get" -> /usr/bin/apt-get).
bool command_exists(const char* cmd) {
    const std::vector<std::string> search_dirs = [] {
        std::vector<std::string> dirs;

        // PATH from environment (where the shell looks for commands)
        if (const char* path_env = std::getenv("PATH")) {
            std::stringstream ss(path_env);
            std::string dir;
            while (std::getline(ss, dir, ':')) {
                if (!dir.empty()) {
                    dirs.push_back(dir);
                }
            }
        }

        // Fallback: standard locations if PATH is empty or unusual
        dirs.emplace_back("/usr/bin");
        dirs.emplace_back("/bin");
        dirs.emplace_back("/usr/local/bin");
        dirs.emplace_back("/sbin");
        dirs.emplace_back("/usr/sbin");

        return dirs;
    }();

    for (const auto& dir : search_dirs) {
        if (is_executable(dir + "/" + cmd)) {
            return true;
        }
    }
    return false;
}

// Read /etc/os-release — the standard file every Linux distro uses
// to describe itself (ID, name, version).
void parse_os_release(const std::string& path, SystemContext& ctx) {
    std::ifstream file(path);
    if (!file) {
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }

        const std::string key = trim(line.substr(0, eq));
        const std::string value = unquote(trim(line.substr(eq + 1)));

        if (key == "PRETTY_NAME") {
            ctx.pretty_name = value;
        } else if (key == "ID") {
            ctx.os_id = value;
        } else if (key == "ID_LIKE") {
            ctx.id_like = value;
        } else if (key == "VERSION") {
            ctx.version = value;
        }
    }
}

// Detect the package manager by checking which binaries are actually installed.
// We don't guess from distro name — we look for the real tool (apt-get, dnf, etc.).
std::string detect_package_manager() {
    // { binary on disk, short name for the prompt }
    // Order matters: check more specific tools first.
    const std::vector<std::pair<const char*, const char*>> candidates = {
        {"apt-get", "apt"},         // Debian, Ubuntu, Pop!_OS, Mint...
        {"dnf", "dnf"},             // Fedora, RHEL 8+
        {"yum", "yum"},             // older CentOS/RHEL
        {"pacman", "pacman"},       // Arch, Manjaro
        {"zypper", "zypper"},       // openSUSE
        {"apk", "apk"},             // Alpine
        {"emerge", "emerge"},       // Gentoo
        {"nix-env", "nix"},         // NixOS / systems with Nix
        {"xbps-install", "xbps"},   // Void Linux
        {"eopkg", "eopkg"},         // Solus
    };

    for (const auto& [binary, name] : candidates) {
        if (command_exists(binary)) {
            return name;
        }
    }

    return "unknown";
}

}  // namespace

SystemContext collect_context() {
    SystemContext ctx;

    // Distro and version
    parse_os_release("/etc/os-release", ctx);

    // Kernel and architecture (POSIX syscall, no process fork)
    utsname uname_info{};
    if (uname(&uname_info) == 0) {
        ctx.kernel = uname_info.release;
        ctx.arch = uname_info.machine;
    }

    // User's shell (set by login / terminal)
    if (const char* shell = std::getenv("SHELL")) {
        ctx.shell = shell;
    }

    // Where the command is running right now
    char cwd[4096];
    if (getcwd(cwd, sizeof(cwd))) {
        ctx.cwd = cwd;
    }

    // Which package manager is installed (not hardcoded per distro)
    ctx.package_manager = detect_package_manager();

    // Root can run anything; regular user may need sudo
    ctx.is_root = (getuid() == 0);

    return ctx;
}

std::string format_context(const SystemContext& ctx) {
    std::ostringstream out;

    out << "OS: ";
    if (!ctx.pretty_name.empty()) {
        out << ctx.pretty_name;
    } else if (!ctx.os_id.empty()) {
        out << ctx.os_id;
    } else {
        out << "unknown";
    }

    if (!ctx.os_id.empty() || !ctx.id_like.empty()) {
        out << " (";
        if (!ctx.os_id.empty()) {
            out << ctx.os_id;
        }
        if (!ctx.id_like.empty()) {
            if (!ctx.os_id.empty()) {
                out << ", ";
            }
            out << ctx.id_like;
        }
        out << ')';
    }

    out << "\nKernel: Linux " << (ctx.kernel.empty() ? "unknown" : ctx.kernel)
        << ' ' << (ctx.arch.empty() ? "unknown" : ctx.arch) << '\n';

    out << "Shell: " << (ctx.shell.empty() ? "unknown" : ctx.shell) << '\n';
    out << "Package manager: " << ctx.package_manager << '\n';
    out << "CWD: " << (ctx.cwd.empty() ? "unknown" : ctx.cwd) << '\n';
    out << "User: " << (ctx.is_root ? "root" : "regular (non-root)") << '\n';

    return out.str();
}

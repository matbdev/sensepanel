#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

int main(int argc, char* argv[]) {
    const char* logPath = std::getenv("FAKE_CLI_LOG");
    if (logPath && *logPath) {
        std::ofstream out(logPath, std::ios::app);
        for (int i = 1; i < argc; ++i) {
            if (i > 1) out << '\t';
            out << argv[i];
        }
        out << '\n';
    }

    const char* sleepMsStr = std::getenv("FAKE_CLI_SLEEP_MS");
    if (sleepMsStr && *sleepMsStr) {
        const int ms = std::atoi(sleepMsStr);
        if (ms > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
    }

    const char* floodStr = std::getenv("FAKE_CLI_FLOOD_BYTES");
    if (floodStr && *floodStr) {
        const int bytes = std::atoi(floodStr);
        if (bytes > 0) {
            std::string chunk(4096, 'X');
            int written = 0;
            while (written < bytes) {
                std::cout << chunk << std::flush;
                written += static_cast<int>(chunk.size());
            }
            return 0;
        }
    }

    const std::string mode = std::getenv("FAKE_CLI_MODE") ? std::getenv("FAKE_CLI_MODE") : "default";
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }

    if (args.size() == 1 && (args[0] == "--version" || args[0] == "-v")) {
        if (mode == "unknown-version") {
            std::cout << "9.9.9\n";
            return 0;
        }
        std::cout << "0.7.0\n";
        return 0;
    }

    if (args.size() == 1 && (args[0] == "--help" || args[0] == "-h")) {
        std::cout
            << "Usage: dualsensectl [options] command [ARGS]\n"
            << "  -l  List available devices\n"
            << "  battery\n"
            << "  info\n"
            << "  power-off\n"
            << "  lightbar\n"
            << "  speaker\n"
            << "  attenuation\n"
            << "  trigger\n";
        return 0;
    }

    if (args.size() == 1 && args[0] == "-l") {
        if (mode == "no-device") {
            std::cerr << "No devices found\n";
            return 1;
        }
        if (mode == "duplicate") {
            std::cout << "Devices:\n 00:11:22:33:44:55 (Bluetooth)\n 00:11:22:33:44:55 (USB)\n";
            return 0;
        }
        std::cout << "Devices:\n 00:11:22:33:44:55 (Bluetooth)\n 66:77:88:99:AA:BB (USB)\n";
        return 0;
    }

    if (mode == "echo-args") {
        for (size_t i = 0; i < args.size(); ++i) {
            std::cout << "ARG[" << i << "]=" << args[i] << "\n";
        }
        return 0;
    }

    if (mode == "permission-denied") {
        std::cerr << "Failed to open device: Permission denied\n";
        return 1;
    }

    if (mode == "exit-zero-stderr") {
        std::cerr << "Error: write failed\n";
        return 0;
    }

    if (mode == "nonzero") {
        std::cerr << "Fatal hardware error\n";
        return 2;
    }

    if (args.size() >= 3 && args[0] == "-d") {
        const std::string& cmd = args[2];
        if (mode == "lighting-rgb-error" && cmd == "lightbar" && args.size() >= 6) {
            std::cerr << "Error: RGB write failed\n";
            return 0;
        }
        if (cmd == "battery") {
            std::cout << (mode == "charging" ? "95 charging\n" : "85 discharging\n");
            return 0;
        }
        if (cmd == "info") {
            std::cout
                << "Hardware: 0x054c0ce6\n"
                << "Build date: Jan 01 2026 12:00:00\n"
                << "Firmware: 123456 (type 1)\n"
                << "Fw version: 1 2 3\n"
                << "Sw series: 1\n"
                << "Update version: 0307\n";
            return 0;
        }
        return 0;
    }

    std::cerr << "Invalid command\n";
    return 1;
}

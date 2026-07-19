// split_qemu_trace.cpp
#include <iostream>
#include <fstream>
#include <string>
#include <array>
#include <cctype>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <qemu.log>\n";
        return 1;
    }

    std::ifstream infile(argv[1]);
    if (!infile.is_open()) {
        std::cerr << "Error: Cannot open input file " << argv[1] << "\n";
        return 1;
    }

    std::array<std::ofstream, 4> outfiles;
    for (int i = 0; i < 4; ++i) {
        std::string filename = "qemu_cpu" + std::to_string(i) + ".log";
        outfiles[i].open(filename);
        if (!outfiles[i].is_open()) {
            std::cerr << "Error: Cannot create output file " << filename << "\n";
            return 1;
        }
    }

    std::string line;
    int current_cpu = 0;  // default to CPU 0 if line doesn't match pattern

    while (std::getline(infile, line)) {
        // Detect "Trace X:" or "CPU#X" patterns used by QEMU
        size_t trace_pos = line.find("Trace ");
        if (trace_pos != std::string::npos) {
            size_t num_start = trace_pos + 6;
            if (num_start < line.size() && std::isdigit(line[num_start])) {
                current_cpu = line[num_start] - '0';
            }
        } else {
            size_t cpu_pos = line.find("CPU#");
            if (cpu_pos != std::string::npos) {
                size_t num_start = cpu_pos + 4;
                if (num_start < line.size() && std::isdigit(line[num_start])) {
                    current_cpu = line[num_start] - '0';
                }
            } else {
                size_t cpu_pos = line.find("CPU #");
                if (cpu_pos != std::string::npos) {
                    size_t num_start = cpu_pos + 4;
                    if (num_start < line.size() && std::isdigit(line[num_start])) {
                        current_cpu = line[num_start] - '0';
                    }
                }
            }
        }

        // Clamp to 0-3 in case of unexpected values
        if (current_cpu < 0 || current_cpu > 3) {
            current_cpu = 0;
        }

        outfiles[current_cpu] << line << '\n';
    }

    std::cout << "Split complete. Created trace_cpu0.log to trace_cpu3.log\n";
    return 0;
}
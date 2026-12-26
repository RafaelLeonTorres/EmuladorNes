// Prueba la CPU sola: ejecuta nestest.nes desde $C000 y compara cada instrucción con el registro de referencia.
// Uso: cpu_nestest nestest.nes nestest.log
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include "../src/core/cpu.h"

using namespace nes;

struct FlatBus : CpuBus {
    std::vector<u8> mem = std::vector<u8>(65536);
    u8 read(u16 a) override { return a < 0x2000 ? mem[a & 0x7FF] : mem[a]; }
    void write(u16 a, u8 v) override { if (a < 0x2000) mem[a & 0x7FF] = v; else if (a < 0x8000) mem[a] = v; }
    bool nmiLine() const override { return false; }
    bool irqLine() const override { return false; }
};

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    std::ifstream rom(argv[1], std::ios::binary);
    std::vector<u8> d((std::istreambuf_iterator<char>(rom)), {});
    FlatBus bus;
    for (int i = 0; i < 0x4000; i++) bus.mem[0x8000 + i] = bus.mem[0xC000 + i] = d.at(16 + i);
    for (int i = 0x4000; i < 0x4020; i++) bus.mem[i] = 0xFF;
    Cpu cpu(bus);
    cpu.powerOn();
    cpu.pc = 0xC000;
    std::ifstream log(argv[2]);
    std::string line, prev;
    int n = 0;
    while (std::getline(log, line)) {
        n++;
        char got[64];
        std::snprintf(got, sizeof got, "%04X A:%02X X:%02X Y:%02X P:%02X SP:%02X CYC:%llu", cpu.pc, cpu.a, cpu.x, cpu.y, cpu.p, cpu.s,
                      static_cast<unsigned long long>(cpu.cycles));
        std::string want = line.substr(0, 4) + " " + line.substr(48, 25) + " " + line.substr(line.find("CYC:"));
        while (!want.empty() && (want.back() == '\r' || want.back() == ' ')) want.pop_back();
        if (want != got) {
            std::printf("FALLA en la linea %d\n anterior: %s\n esperado: %s\n obtenido: %s\n", n, prev.c_str(), want.c_str(), got);
            return 1;
        }
        prev = line.substr(0, 47);
        cpu.step();
    }
    std::printf("nestest OK: %d instrucciones, $02=%02X $03=%02X\n", n, bus.mem[2], bus.mem[3]);
    return bus.mem[2] | bus.mem[3];
}

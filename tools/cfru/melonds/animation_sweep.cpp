// Run native Platinum attack animations inside a headless melonDS instance.
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "Args.h"
#include "NDS.h"
#include "NDSCart.h"

using melonDS::NDS;
using melonDS::Savestate;
namespace fs = std::filesystem;

constexpr unsigned ramBase = 0x02000000;
constexpr unsigned ramSize = 0x400000;
constexpr unsigned tackle = 33;
constexpr unsigned maximumFrames = 2400;
using Bytes = std::vector<unsigned char>;

static Bytes readFile(const fs::path &name)
{
    std::ifstream input(name, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open " + name.string());
    }
    return Bytes(std::istreambuf_iterator<char>(input), {});
}

template <class T>
static T read(const void *data)
{
    T value;
    std::memcpy(&value, data, sizeof(value));
    return value;
}

template <class T>
static void write(void *data, T value)
{
    std::memcpy(data, &value, sizeof(value));
}

class Battle {
public:
    explicit Battle(const fs::path &rom)
        : nds(melonDS::NDSArgs {})
    {
        Bytes image = readFile(rom);
        auto cart = melonDS::NDSCart::ParseROM(image.data(), image.size());
        if (!cart) {
            throw std::runtime_error("Could not open cartridge");
        }
        nds.SetNDSCart(std::move(cart));
        nds.Reset();
        nds.SetupDirectBoot("pokeplatinum.nds");
        nds.Start();
    }

    void restore(Bytes &bytes)
    {
        Savestate state(bytes.data(), bytes.size(), false);
        if (!nds.DoSavestate(&state) || state.Error) {
            throw std::runtime_error("Incompatible melonDS state");
        }
    }

    void prepare(const fs::path &stateFile, const fs::path &dir)
    {
        Bytes initial = readFile(stateFile);
        restore(initial);
        locate();
        for (unsigned side : { 0U, 1U }) {
            unsigned char *mon = memory(context + 0x2D40 + side * 0xC0, 0xC0);
            for (unsigned slot = 0; slot < 4; ++slot) {
                write<uint16_t>(mon + 12 + slot * 2, tackle);
                mon[0x2C + slot] = 35;
            }
            // Raise both battlers' HP so the second actor gets a turn.
            write<uint32_t>(mon + 0x4C, 60000);
            write<uint32_t>(mon + 0x50, 60000);
        }
        Bytes before;
        unsigned captured = 0;
        for (unsigned tick = 0; tick < 2400 && captured != 3; ++tick) {
            if (tick % 16 == 0 && !word(anim + 16)) {
                Savestate checkpoint;
                if (!nds.DoSavestate(&checkpoint) || checkpoint.Error) {
                    throw std::runtime_error("Cannot snapshot battle");
                }
                const auto *buf = static_cast<const unsigned char *>(checkpoint.Buffer());
                before.assign(buf, buf + checkpoint.Length());
            }
            advance(tick);
            unsigned actor = activeTackle();
            if (actor > 1 || (captured & (1U << actor))) {
                continue;
            }
            if (before.empty()) {
                throw std::runtime_error("Save the state before selecting Fight");
            }
            std::ofstream file(dir / ("side" + std::to_string(actor) + ".state"), std::ios::binary);
            file.write(reinterpret_cast<const char *>(before.data()), before.size());
            if (!file) {
                throw std::runtime_error("Could not write local attack checkpoint");
            }
            captured |= 1U << actor;
        }
        if (captured != 3) {
            throw std::runtime_error("Both battlers must be able to use Tackle from the saved Fight menu");
        }
    }

    void sweep(const fs::path &dir, unsigned fat, unsigned image)
    {
        std::array<Bytes, 2> scenes { readFile(dir / "side0.state"), readFile(dir / "side1.state") };
        restore(scenes[0]);
        locate();
        auto *cartridge = nds.GetNDSCart();
        // This memory belongs to the private emulator process. The input ROM
        // stays read-only. FS still opens, allocates and reads the real member.
        auto *rom = const_cast<unsigned char *>(cartridge->GetROM());
        unsigned length = cartridge->GetROMLength();
        unsigned move, side;
        while (std::cin >> move >> side) {
            if (side > 1 || move > 1255 || fat + 8 * (move + 1) > length) {
                throw std::runtime_error("Invalid test case");
            }
            restore(scenes[side]);
            unsigned first = read<uint32_t>(rom + fat + 8 * move);
            unsigned end = read<uint32_t>(rom + fat + 8 * move + 4);
            if (end <= first || end > length || image > length - end) {
                throw std::runtime_error("Invalid NARC file bounds");
            }
            unsigned char *slot = rom + fat + 8 * tackle;
            auto baseline = read<std::array<unsigned char, 8>>(slot);
            std::memcpy(slot, rom + fat + 8 * move, 8);

            unsigned frames = 0, peakWait = 0, stalledAt = 0, previous = 0, wait = 0;
            int longestOpcode = -1;
            std::string status = "timeout";
            for (unsigned tick = 1; tick <= maximumFrames; ++tick) {
                advance(tick);
                if (activeTackle() == side) {
                    unsigned script = word(anim + 20);
                    if (!frames && std::memcmp(memory(script, end - first), rom + image + first, end - first) != 0) {
                        status = "wrong-member";
                        break;
                    }
                    ++frames;
                    unsigned pc = (word(anim + 24) - script) / 4;
                    wait = (pc == previous) ? wait + 1 : 1;
                    previous = pc;
                    if (wait > peakWait) {
                        peakWait = wait;
                        stalledAt = pc;
                        longestOpcode = pc < (end - first) / 4 ? static_cast<int>(word(script + 4 * pc)) : -1;
                    }
                } else if (frames) {
                    status = "ok";
                    break;
                } else if (tick > 300) {
                    status = "not-started";
                    break;
                }
            }
            unsigned particles = 0;
            unsigned animctx = word(anim + 0xC0);
            for (unsigned i = 0; i < 16; ++i) {
                particles += word(animctx + 28 + i * 4) != 0;
            }
            unsigned effects = half(anim + 0x8E);
            unsigned sounds = half(anim + 0x90);
            if (status == "ok" && (particles || effects || sounds)) {
                status = "leak";
            }
            std::memcpy(slot, baseline.data(), baseline.size());
            std::cout << move << ' ' << side << ' ' << status << ' ' << frames << ' ' << stalledAt << ' ' << longestOpcode << ' ' << peakWait
                      << ' ' << particles << ' ' << effects << ' ' << sounds << '\n'
                      << std::flush;
        }
    }

private:
    NDS nds;
    unsigned context = 0, anim = 0;

    unsigned char *memory(unsigned address, unsigned length = 4)
    {
        if (length > ramSize || address < ramBase || address - ramBase > ramSize - length) {
            throw std::runtime_error("Invalid DS RAM pointer in battle state");
        }
        return nds.MainRAM + address - ramBase;
    }
    unsigned word(unsigned address)
    {
        return read<uint32_t>(memory(address));
    }
    unsigned half(unsigned address)
    {
        return read<uint16_t>(memory(address, 2));
    }

    void locate()
    {
        // The expanded move table pointer and two-battler system are stable
        // Platinum structures. Find them anew for each compatible cartridge.
        for (unsigned base = ramBase + 0x100; base < ramBase + ramSize - 0x4000; base += 4) {
            if (word(base + 0x3E0) != base + 0x3158) {
                continue;
            }
            for (unsigned sys = ramBase; sys < ramBase + ramSize - 0x90; sys += 4) {
                if (word(sys + 0x30) == base && word(sys + 0x44) == 2 && (word(sys + 0x2C) & 1)) {
                    context = base;
                    anim = word(sys + 0x8C);
                    memory(anim, 0xC4);
                    return;
                }
            }
        }
        throw std::runtime_error("Expected a state from a single trainer battle in this build");
    }

    unsigned activeTackle()
    {
        if (!word(anim + 16)) {
            return 2;
        }
        unsigned animctx = word(anim + 0xC0);
        return half(animctx + 2) == tackle ? half(animctx + 20) : 2;
    }

    void advance(unsigned tick)
    {
        // The first A chooses Fight, then the first move, and advances text.
        nds.SetKeyMask(tick % 40 < 3 ? 0xFFE : 0xFFF);
        nds.RunFrame();
    }
};

int main(int argc, char **argv)
{
    try {
        if (argc < 5) {
            throw std::runtime_error("Expected prepare ROM FIGHT_STATE WORK, or run ROM WORK FAT IMAGE");
        }
        auto battle = std::make_unique<Battle>(argv[2]);
        std::string mode = argv[1];
        if (mode == "prepare" && argc == 5) {
            battle->prepare(argv[3], argv[4]);
        } else if (mode == "run" && argc == 6) {
            battle->sweep(argv[3], std::stoul(argv[4]), std::stoul(argv[5]));
        } else {
            throw std::runtime_error("Invalid worker arguments");
        }
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

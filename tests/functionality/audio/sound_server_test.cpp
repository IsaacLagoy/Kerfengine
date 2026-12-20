#include "Harness.h"
#include <kerf/shared/Files.h>

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

using namespace kerf;
using namespace kerf::test;

namespace {

// one second of silence, 8 bit mono
std::string writeSilence()
{
    constexpr std::uint32_t RATE = 8000;
    const std::string path = (Files::executableDirectory() / "sound_server.wav").string();
    std::ofstream file(path, std::ios::binary);
    const auto put = [&](std::uint32_t value, int bytes) {
        for (int i = 0; i < bytes; ++i)
        {
            file.put(static_cast<char>(value >> (8 * i)));
        }
    };

    file << "RIFF";
    put(36 + RATE, 4);
    file << "WAVEfmt ";
    put(16, 4);
    put(1, 2);
    put(1, 2);
    put(RATE, 4);
    put(RATE, 4);
    put(1, 2);
    put(8, 2);
    file << "data";
    put(RATE, 4);
    file << std::string(RATE, static_cast<char>(128));
    return path;
}

} // namespace

TEST_CASE("a sound name that is taken is replaced and its sounds stop")
{
    TestApp app;
    const std::string path = writeSilence();
    SoundServer::loadSound("replaced", path);
    const Sound sound = SoundServer::play("replaced");
    CHECK(sound.isPlaying());

    SoundServer::loadSound("replaced", path);
    CHECK(!sound.isPlaying());
    CHECK(SoundServer::play("replaced").isPlaying());

    // a replacement that fails keeps the old one
    CHECK_THROWS_AS(SoundServer::loadSound("replaced", "missing.wav"), std::runtime_error);
    CHECK(SoundServer::play("replaced").isPlaying());

    SoundServer::removeSound("replaced");
}

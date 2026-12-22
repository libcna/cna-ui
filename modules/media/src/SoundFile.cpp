// SPDX-License-Identifier: MIT
// Written from the public descriptions of the formats: RIFF/WAVE, Ogg with Vorbis or Opus, FLAC and MPEG audio.
#include "CNAUI/detail/SoundFile.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>

namespace cnaui::detail
{
    namespace
    {
        using Bytes = std::vector<unsigned char>;

        [[nodiscard]] Bytes read(std::ifstream& file, std::uint64_t from, std::size_t count)
        {
            Bytes bytes(count);
            file.clear();
            file.seekg(static_cast<std::streamoff>(from));
            file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(count));
            bytes.resize(static_cast<std::size_t>(std::max<std::streamsize>(0, file.gcount())));
            return bytes;
        }
        [[nodiscard]] std::uint64_t little(const Bytes& bytes, std::size_t at, int count)
        {
            std::uint64_t value = 0;
            for (int i = count - 1; i >= 0; --i)
                value = (value << 8) | (at + static_cast<std::size_t>(i) < bytes.size() ? bytes[at + static_cast<std::size_t>(i)] : 0);
            return value;
        }
        [[nodiscard]] std::uint64_t big(const Bytes& bytes, std::size_t at, int count)
        {
            std::uint64_t value = 0;
            for (int i = 0; i < count; ++i)
                value = (value << 8) | (at + static_cast<std::size_t>(i) < bytes.size() ? bytes[at + static_cast<std::size_t>(i)] : 0);
            return value;
        }
        [[nodiscard]] bool has(const Bytes& bytes, std::size_t at, const char* text)
        {
            const std::size_t length = std::strlen(text);
            return at + length <= bytes.size() && std::memcmp(bytes.data() + at, text, length) == 0;
        }

        [[nodiscard]] double wave(std::ifstream& file, std::uint64_t size)
        {
            double bytesPerSecond = 0;
            for (std::uint64_t at = 12; at + 8 <= size;)
            {
                const Bytes chunk = read(file, at, 24);
                if (chunk.size() < 8)
                    break;
                const std::uint64_t length = little(chunk, 4, 4);
                if (has(chunk, 0, "fmt "))
                    bytesPerSecond = static_cast<double>(little(chunk, 16, 4));
                else if (has(chunk, 0, "data"))
                    return bytesPerSecond > 0 ? static_cast<double>(std::min(length, size - at - 8)) / bytesPerSecond : -1;
                at += 8 + length + (length & 1);
            }
            return -1;
        }
        [[nodiscard]] double ogg(std::ifstream& file, std::uint64_t size, const Bytes& head)
        {
            // The first page holds the first packet of the codec, after 27 bytes and a table of segments.
            const std::size_t packet = 27 + (head.size() > 26 ? head[26] : 0);
            double rate = 0, skip = 0;
            if (has(head, packet, "\x01vorbis"))
                rate = static_cast<double>(little(head, packet + 12, 4));
            else if (has(head, packet, "OpusHead"))
            {
                rate = 48000;
                skip = static_cast<double>(little(head, packet + 10, 2));
            }
            if (rate <= 0)
                return -1;
            // The last page tells how many samples there are up to its end.
            const std::uint64_t tail = std::min<std::uint64_t>(size, 70000);
            const Bytes end = read(file, size - tail, static_cast<std::size_t>(tail));
            for (std::size_t i = end.size(); i-- > 0;)
                if (has(end, i, "OggS") && i + 14 <= end.size())
                {
                    const std::uint64_t samples = little(end, i + 6, 8);
                    return samples == ~std::uint64_t(0) ? -1 : std::max(0.0, (static_cast<double>(samples) - skip) / rate);
                }
            return -1;
        }
        [[nodiscard]] double flac(const Bytes& head)
        {
            // "fLaC", the header of a block, then STREAMINFO: 10 bytes of sizes, 20 bits of rate, 3 + 5 bits, 36 bits of samples.
            if (head.size() < 26)
                return -1;
            const std::uint64_t packed = big(head, 18, 8);
            const double rate = static_cast<double>(packed >> 44);
            const double samples = static_cast<double>(packed & 0xFFFFFFFFFULL);
            return rate > 0 && samples > 0 ? samples / rate : -1;
        }
        struct Frame
        {
            int bitrate = 0, rate = 0, samples = 0, sideInfo = 0;
            [[nodiscard]] bool valid() const { return bitrate > 0 && rate > 0 && samples > 0; }
        };
        [[nodiscard]] Frame frameAt(const Bytes& bytes, std::size_t at)
        {
            Frame frame;
            if (at + 4 > bytes.size() || bytes[at] != 0xFF || (bytes[at + 1] & 0xE0) != 0xE0)
                return frame;
            const int version = (bytes[at + 1] >> 3) & 3, layer = (bytes[at + 1] >> 1) & 3; // 3 = MPEG 1, 2 = MPEG 2, 0 = MPEG 2.5; 1 = layer III
            const int bitrateIndex = bytes[at + 2] >> 4, rateIndex = (bytes[at + 2] >> 2) & 3, channels = bytes[at + 3] >> 6;
            if (version == 1 || layer == 0 || bitrateIndex == 0 || bitrateIndex == 15 || rateIndex == 3)
                return frame;
            static constexpr std::array<int, 3> rates{44100, 48000, 32000};
            // Kilobits per second of MPEG 1 layers I to III and of MPEG 2 layer I and layers II and III.
            static constexpr int bitrates[5][15] = {{0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448},
                                                    {0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384},
                                                    {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320},
                                                    {0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256},
                                                    {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160}};
            const bool first = version == 3;
            const int layerNumber = 4 - layer; // 1 to 3
            frame.bitrate = bitrates[first ? layerNumber - 1 : layerNumber == 1 ? 3 : 4][bitrateIndex] * 1000;
            frame.rate = rates[static_cast<std::size_t>(rateIndex)] / (version == 3 ? 1 : version == 2 ? 2 : 4);
            frame.samples = layerNumber == 1 ? 384 : layerNumber == 2 || first ? 1152 : 576;
            const bool mono = channels == 3;
            frame.sideInfo = first ? (mono ? 17 : 32) : (mono ? 9 : 17);
            return frame;
        }
        [[nodiscard]] double mpeg(std::ifstream& file, std::uint64_t size, const Bytes& head)
        {
            // A tag of ID3 version 2 may stand before the sound; its length is four bytes of seven bits.
            std::uint64_t begin = 0;
            if (has(head, 0, "ID3") && head.size() >= 10)
                begin = 10 + ((static_cast<std::uint64_t>(head[6] & 0x7F) << 21) | (static_cast<std::uint64_t>(head[7] & 0x7F) << 14) | (static_cast<std::uint64_t>(head[8] & 0x7F) << 7) | (head[9] & 0x7F));
            const Bytes bytes = read(file, begin, 8192);
            for (std::size_t i = 0; i + 4 <= bytes.size(); ++i)
            {
                const Frame frame = frameAt(bytes, i);
                if (!frame.valid())
                    continue;
                // An encoder that changes the bit rate says in its first frame how many frames follow.
                const std::size_t tag = i + 4 + static_cast<std::size_t>(frame.sideInfo);
                if ((has(bytes, tag, "Xing") || has(bytes, tag, "Info")) && (big(bytes, tag + 4, 4) & 1) != 0)
                    return static_cast<double>(big(bytes, tag + 8, 4)) * frame.samples / frame.rate;
                return static_cast<double>(size - begin - i) * 8 / frame.bitrate;
            }
            return -2; // no sound of this kind
        }
    }

    SoundFile readSoundFile(const std::string& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
            return {};
        file.seekg(0, std::ios::end);
        const auto size = static_cast<std::uint64_t>(std::max<std::streamoff>(0, file.tellg()));
        const Bytes head = read(file, 0, 4096);
        if (has(head, 0, "RIFF") && has(head, 8, "WAVE"))
            return {SoundFileKind::Wave, wave(file, size)};
        if (has(head, 0, "OggS"))
            return {SoundFileKind::Ogg, ogg(file, size, head)};
        if (has(head, 0, "fLaC"))
            return {SoundFileKind::Flac, flac(head)};
        if (const double seconds = mpeg(file, size, head); seconds > -2)
            return {SoundFileKind::Mp3, seconds};
        return {};
    }
}

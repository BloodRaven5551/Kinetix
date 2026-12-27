#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * @brief Minimal zero-dependency GIF89a animated image writer with LZW encoding.
 *
 * Uses a fast deterministic 256-color palette (6x6x6 RGB cube + 40-step gray/studio
 * accents) and proper Clear-Code LZW compression so exported clips play reliably
 * in browsers, Windows Photos, Discord, WhatsApp, and GitHub READMEs.
 */
class GifWriter
{
private:
    int width = 0;
    int height = 0;
    std::ofstream file;
    std::array<std::uint8_t, 256 * 3> palette{};
    bool opened = false;

    void writeU16(std::uint16_t v)
    {
        file.put(static_cast<char>(v & 0xFFu));
        file.put(static_cast<char>((v >> 8) & 0xFFu));
    }

    void buildPalette()
    {
        // Indices 0..215: uniform 6x6x6 RGB color cube
        int idx = 0;
        for (int r = 0; r < 6; ++r)
        {
            for (int g = 0; g < 6; ++g)
            {
                for (int b = 0; b < 6; ++b)
                {
                    palette[static_cast<std::size_t>(idx * 3 + 0)] = static_cast<std::uint8_t>(r * 51);
                    palette[static_cast<std::size_t>(idx * 3 + 1)] = static_cast<std::uint8_t>(g * 51);
                    palette[static_cast<std::size_t>(idx * 3 + 2)] = static_cast<std::uint8_t>(b * 51);
                    ++idx;
                }
            }
        }
        // Indices 216..255: 40-step fine grayscale ramp for smooth dark/light UI backgrounds
        for (int i = 0; i < 40; ++i)
        {
            const std::uint8_t v = static_cast<std::uint8_t>((i * 255) / 39);
            palette[static_cast<std::size_t>(idx * 3 + 0)] = v;
            palette[static_cast<std::size_t>(idx * 3 + 1)] = v;
            palette[static_cast<std::size_t>(idx * 3 + 2)] = v;
            ++idx;
        }
    }

    std::uint8_t quantizePixel(std::uint8_t r, std::uint8_t g, std::uint8_t b) const
    {
        // Fast check: near-neutral grays map cleanly to the 40-step grayscale ramp (216..255)
        const int maxC = std::max({ static_cast<int>(r), static_cast<int>(g), static_cast<int>(b) });
        const int minC = std::min({ static_cast<int>(r), static_cast<int>(g), static_cast<int>(b) });
        if (maxC - minC <= 14)
        {
            const int lum = (static_cast<int>(r) * 3 + static_cast<int>(g) * 6 + static_cast<int>(b)) / 10;
            const int gi = std::clamp((lum * 39 + 127) / 255, 0, 39);
            return static_cast<std::uint8_t>(216 + gi);
        }
        const int rq = (static_cast<int>(r) * 5 + 127) / 255;
        const int gq = (static_cast<int>(g) * 5 + 127) / 255;
        const int bq = (static_cast<int>(b) * 5 + 127) / 255;
        return static_cast<std::uint8_t>(rq * 36 + gq * 6 + bq);
    }

    void writeLzwSubBlocks(const std::vector<std::uint8_t>& indices)
    {
        constexpr int kMinCodeSize = 8;
        constexpr int kClearCode = 256;
        constexpr int kEndCode = 257;
        file.put(static_cast<char>(kMinCodeSize));

        std::uint32_t bitBuf = 0;
        int bitCount = 0;
        std::vector<std::uint8_t> subBlock;
        subBlock.reserve(256);

        auto flushSubBlock = [&]()
        {
            if (!subBlock.empty())
            {
                file.put(static_cast<char>(subBlock.size()));
                file.write(reinterpret_cast<const char*>(subBlock.data()), static_cast<std::streamsize>(subBlock.size()));
                subBlock.clear();
            }
        };

        auto emitCode = [&](int code, int codeSize)
        {
            bitBuf |= (static_cast<std::uint32_t>(code) << bitCount);
            bitCount += codeSize;
            while (bitCount >= 8)
            {
                subBlock.push_back(static_cast<std::uint8_t>(bitBuf & 0xFFu));
                bitBuf >>= 8;
                bitCount -= 8;
                if (subBlock.size() == 255)
                {
                    flushSubBlock();
                }
            }
        };

        // Fast integer-keyed dictionary (prevCode << 8 | nextByte)
        std::unordered_map<std::uint32_t, int> table;
        table.reserve(4096);

        int codeSize = 9;
        int nextCode = 258;
        emitCode(kClearCode, codeSize);

        if (!indices.empty())
        {
            int cur = indices[0];
            for (std::size_t i = 1; i < indices.size(); ++i)
            {
                const int px = indices[i];
                const std::uint32_t key = (static_cast<std::uint32_t>(cur) << 8) | static_cast<std::uint32_t>(px);
                auto it = table.find(key);
                if (it != table.end())
                {
                    cur = it->second;
                }
                else
                {
                    emitCode(cur, codeSize);
                    if (nextCode < 4096)
                    {
                        // GIF89a LZW: widen codeSize BEFORE assigning entry (1 << codeSize)
                        // so encoder and decoder stay strictly in lockstep.
                        if (nextCode == (1 << codeSize) && codeSize < 12)
                        {
                            ++codeSize;
                        }
                        table[key] = nextCode++;
                    }
                    else
                    {
                        emitCode(kClearCode, codeSize);
                        table.clear();
                        codeSize = 9;
                        nextCode = 258;
                    }
                    cur = px;
                }
            }
            emitCode(cur, codeSize);
        }

        emitCode(kEndCode, codeSize);
        if (bitCount > 0)
        {
            subBlock.push_back(static_cast<std::uint8_t>(bitBuf & 0xFFu));
        }
        flushSubBlock();
        file.put(0); // block terminator
    }

public:
    GifWriter() = default;
    ~GifWriter() { close(); }

    bool open(const std::string& path, int w, int h)
    {
        close();
        if (w <= 0 || h <= 0) return false;
        file.open(path, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) return false;

        width = w;
        height = h;
        buildPalette();

        // Header + Logical Screen Descriptor (Global Color Table, 256 colors)
        file.write("GIF89a", 6);
        writeU16(static_cast<std::uint16_t>(width));
        writeU16(static_cast<std::uint16_t>(height));
        file.put(static_cast<char>(0xF7)); // GCT flag=1, color res=7, sort=0, size=7 (256)
        file.put(0); // background color index
        file.put(0); // pixel aspect ratio

        // Global Color Table
        file.write(reinterpret_cast<const char*>(palette.data()), static_cast<std::streamsize>(palette.size()));

        // NETSCAPE2.0 application extension for infinite looping
        const std::uint8_t loopExt[19] = {
            0x21, 0xFF, 0x0B,
            'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0',
            0x03, 0x01, 0x00, 0x00, 0x00
        };
        file.write(reinterpret_cast<const char*>(loopExt), sizeof(loopExt));
        opened = file.good();
        return opened;
    }

    /**
     * @brief Appends an ARGB8888 pixel frame with delay in centiseconds (e.g. 8 = 80ms / 12.5fps).
     */
    bool writeFrameARGB8888(const std::uint8_t* pixels, int pitchBytes, std::uint16_t delayCs = 8)
    {
        if (!opened || pixels == nullptr) return false;

        // Graphic Control Extension
        file.put(static_cast<char>(0x21));
        file.put(static_cast<char>(0xF9));
        file.put(static_cast<char>(0x04));
        file.put(static_cast<char>(0x04)); // dispose = do not dispose
        writeU16(delayCs);
        file.put(0); // no transparency
        file.put(0);

        // Image Descriptor
        file.put(static_cast<char>(0x2C));
        writeU16(0);
        writeU16(0);
        writeU16(static_cast<std::uint16_t>(width));
        writeU16(static_cast<std::uint16_t>(height));
        file.put(0); // use global color table

        // Quantize ARGB8888 (little-endian BGRA bytes) to palette indices
        std::vector<std::uint8_t> indices(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
        for (int y = 0; y < height; ++y)
        {
            const std::uint8_t* row = pixels + y * pitchBytes;
            const std::size_t base = static_cast<std::size_t>(y) * static_cast<std::size_t>(width);
            for (int x = 0; x < width; ++x)
            {
                const std::uint8_t b = row[x * 4 + 0];
                const std::uint8_t g = row[x * 4 + 1];
                const std::uint8_t r = row[x * 4 + 2];
                indices[base + static_cast<std::size_t>(x)] = quantizePixel(r, g, b);
            }
        }

        writeLzwSubBlocks(indices);
        return file.good();
    }

    void close()
    {
        if (opened)
        {
            file.put(static_cast<char>(0x3B)); // GIF trailer
            file.close();
            opened = false;
        }
    }
};

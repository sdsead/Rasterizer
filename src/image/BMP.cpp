#include "image/BMP.hpp"

bool SaveBMP(const Framebuffer& framebuffer, const std::filesystem::path& filename) {
    const int width = framebuffer.GetWidth();
    const int height = framebuffer.GetHeight();

    // 每个像素 3 bytes：B G R
    const int bytesPerPixel = 3;

    // BMP 要求每一行大小是 4 的倍数
    const int rowSize = width * bytesPerPixel;
    const int padding = (4 - (rowSize % 4)) % 4;

    const int pixelDataSize = (rowSize + padding) * height;

    const int fileHeaderSize = 14;
    const int dibHeaderSize = 40;

    const int pixelDataOffset = fileHeaderSize + dibHeaderSize;
    const int fileSize = pixelDataOffset + pixelDataSize;

    std::ofstream file(filename, std::ios::binary);

    if (!file) {
        return false;
    }

    auto WriteU16 = [&file](uint16_t value) {
        file.put(static_cast<char>(value & 0xFF));
        file.put(static_cast<char>((value >> 8) & 0xFF));
    };

    auto WriteU32 = [&file](uint32_t value) {
        file.put(static_cast<char>(value & 0xFF));
        file.put(static_cast<char>((value >> 8) & 0xFF));
        file.put(static_cast<char>((value >> 16) & 0xFF));
        file.put(static_cast<char>((value >> 24) & 0xFF));
    };

    // BMP File Header

    file.put('B');
    file.put('M');

    WriteU32(fileSize);

    WriteU16(0); // reserved
    WriteU16(0); // reserved

    WriteU32(pixelDataOffset);

    // DIB Header
    // BITMAPINFOHEADER

    WriteU32(40); // DIB header size
    WriteU32(width);
    WriteU32(height);

    WriteU16(1);  // color planes
    WriteU16(24); // bits per pixel

    WriteU32(0); // compression = none
    WriteU32(pixelDataSize);

    WriteU32(0); // horizontal resolution
    WriteU32(0); // vertical resolution

    WriteU32(0); // colors in palette
    WriteU32(0); // important colors

    // Pixel Data
    const unsigned char paddingBytes[3] = {0, 0, 0};

    // BMP 默认 bottom-up，所以从最后一行开始
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            Color color = framebuffer.GetPixel(x, y);

            // BMP 是 BGR
            file.put(static_cast<char>(color.b));
            file.put(static_cast<char>(color.g));
            file.put(static_cast<char>(color.r));
        }

        file.write(reinterpret_cast<const char*>(paddingBytes), padding);
    }

    return static_cast<bool>(file);
}

#pragma once
#include <cstdint>
#include <string>

namespace sfm_core {

enum class ExportKind { Movie, ImageSequence, Poster };
enum class MovieContainer { MP4, MOV, AVI };
enum class MovieCodec { Mpeg4 = 1, H264 = 4, Cinepak = 8, Uncompressed = 9 };
enum class ImageFormat { PNG, JPEG, TGA, EXR };

struct ExportSettings {
    ExportKind kind = ExportKind::Movie;
    MovieContainer container = MovieContainer::MP4;
    MovieCodec codec = MovieCodec::H264;
    ImageFormat imageFormat = ImageFormat::PNG;
    int width = 1280;
    int height = 720;
    int dpi = 300;
    double fps = 24.0;
    int startFrame = 0;
    int endFrame = 0;
    bool stereo = false;
    bool exportAudio = true;
    unsigned exrPasses = 0;
    std::wstring outputPath;
};

bool validateExportSize(const ExportSettings &cfg, std::string &err);
bool writeTgaImage(const std::wstring &path, const uint8_t *bgr, int w, int h);
bool writeExrImage(const std::wstring &path, const float *rgb, const float *depth,
                   const float *passes, unsigned passMask, int w, int h);
bool writeExportImage(const std::wstring &path, ImageFormat fmt,
                      const uint8_t *bgr, const float *rgb, const float *depth,
                      const float *passes, unsigned passMask, int w, int h, int dpi);

class VideoPipeWriter {
public:
    VideoPipeWriter() = default;
    ~VideoPipeWriter();

    bool open(const ExportSettings &cfg, const std::wstring &optionalWavPath, std::string &err);
    bool writeFrameBgr(const uint8_t *bgr, int w, int h);
    bool close(std::string *err = nullptr);
    bool isOpen() const { return m_stdinWrite != nullptr; }

private:
    static std::wstring locateFfmpeg();
    void *m_process = nullptr;
    void *m_thread = nullptr;
    void *m_stdinWrite = nullptr;
    int m_width = 0, m_height = 0;
};

} // namespace sfm_core

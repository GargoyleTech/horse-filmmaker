#include "video_export.h"
#include "base/core_util.h"
#include "base/wic_image.h"
#include "exr_passes.h"
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace sfm_core {

bool validateExportSize(const ExportSettings &cfg, std::string &err) {
    if (cfg.width <= 0 || cfg.height <= 0) {
        err = "Output width and height must be positive.";
        return false;
    }
    if (cfg.kind == ExportKind::Poster) {
        if (cfg.width > 32000 || cfg.height > 18000) {
            err = "Poster dimensions exceed 32000x18000.";
            return false;
        }
        return true;
    }
    if (cfg.kind == ExportKind::Movie) {
        const int maxDim = (cfg.codec == MovieCodec::Mpeg4) ? 8190 : 16384;
        if (cfg.width > maxDim || cfg.height > maxDim) {
            err = "Movie dimensions exceed codec limit.";
            return false;
        }
        if (cfg.codec == MovieCodec::Cinepak && ((cfg.width % 4) || (cfg.height % 4))) {
            err = "Cinepak requires width and height to be multiples of 4.";
            return false;
        }
        if (cfg.codec != MovieCodec::Uncompressed && ((cfg.width % 2) || (cfg.height % 2))) {
            err = "Selected codec requires even width and height.";
            return false;
        }
    }
    return true;
}

bool writeTgaImage(const std::wstring &path, const uint8_t *bgr, int w, int h) {
    if (!bgr || w <= 0 || h <= 0) return false;
    uint8_t header[18]{};
    header[2] = 2; // uncompressed true-color
    header[12] = uint8_t(w & 0xFF);
    header[13] = uint8_t((w >> 8) & 0xFF);
    header[14] = uint8_t(h & 0xFF);
    header[15] = uint8_t((h >> 8) & 0xFF);
    header[16] = 24;
    header[17] = 0x20; // top-down origin
    const size_t body = size_t(w) * size_t(h) * 3;
    std::vector<uint8_t> out;
    out.reserve(18 + body);
    out.insert(out.end(), header, header + 18);
    out.insert(out.end(), bgr, bgr + body);
    return writeAllBytesAtomic(path, out.data(), out.size(), true);
}

bool writeExrImage(const std::wstring &path, const float *rgb, const float *depth,
                   const float *passes, unsigned passMask, int w, int h) {
    (void)passes;
    (void)passMask;
    if (!rgb || w <= 0 || h <= 0) return false;

    // Minimal valid uncompressed scanline OpenEXR 2.0 (FLOAT B, G, R + optional Z).
    std::vector<uint8_t> buf;
    auto push = [&](const void *p, size_t n) {
        const auto *b = static_cast<const uint8_t *>(p);
        buf.insert(buf.end(), b, b + n);
    };
    auto pushU32 = [&](uint32_t v) { push(&v, 4); };
    auto pushI32 = [&](int32_t v) { push(&v, 4); };
    auto pushStr = [&](const char *s) { push(s, std::strlen(s) + 1); };
    auto pushAttr = [&](const char *name, const char *type, const void *val, uint32_t len) {
        pushStr(name); pushStr(type); pushU32(len); push(val, len);
    };

    pushU32(20000630u); // EXR magic
    pushU32(2u);        // version 2, single-part scanline

    struct Chan { const char *name; };
    std::vector<Chan> chans = {{"B"}, {"G"}, {"R"}};
    if (depth) chans.push_back({"Z"});

    std::vector<uint8_t> chlist;
    for (const auto &c : chans) {
        const char *s = c.name;
        chlist.insert(chlist.end(), s, s + std::strlen(s) + 1);
        int32_t ptype = 2; // FLOAT
        uint8_t pLinear = 0, pad[3]{};
        int32_t xSamp = 1, ySamp = 1;
        chlist.insert(chlist.end(), reinterpret_cast<uint8_t *>(&ptype), reinterpret_cast<uint8_t *>(&ptype) + 4);
        chlist.push_back(pLinear);
        chlist.insert(chlist.end(), pad, pad + 3);
        chlist.insert(chlist.end(), reinterpret_cast<uint8_t *>(&xSamp), reinterpret_cast<uint8_t *>(&xSamp) + 4);
        chlist.insert(chlist.end(), reinterpret_cast<uint8_t *>(&ySamp), reinterpret_cast<uint8_t *>(&ySamp) + 4);
    }
    chlist.push_back(0);
    pushAttr("channels", "chlist", chlist.data(), uint32_t(chlist.size()));

    uint8_t comp = 0; // NO_COMPRESSION
    pushAttr("compression", "compression", &comp, 1);

    int32_t box[4] = {0, 0, w - 1, h - 1};
    pushAttr("dataWindow", "box2i", box, 16);
    pushAttr("displayWindow", "box2i", box, 16);

    uint8_t lineOrder = 0; // INCREASING_Y
    pushAttr("lineOrder", "lineOrder", &lineOrder, 1);

    float par = 1.f;
    pushAttr("pixelAspectRatio", "float", &par, 4);

    float swc[2] = {0.f, 0.f};
    pushAttr("screenWindowCenter", "v2f", swc, 8);
    float sww = 1.f;
    pushAttr("screenWindowWidth", "float", &sww, 4);
    buf.push_back(0); // end of header

    const size_t offsetTablePos = buf.size();
    for (int y = 0; y < h; ++y) {
        uint64_t zero = 0;
        push(&zero, 8);
    }

    const size_t rowFloats = size_t(w);
    std::vector<float> plane(rowFloats);
    for (int y = 0; y < h; ++y) {
        const uint64_t rowOff = uint64_t(buf.size());
        std::memcpy(buf.data() + offsetTablePos + size_t(y) * 8, &rowOff, 8);
        pushI32(y);
        const uint32_t rowBytes = uint32_t(chans.size() * rowFloats * sizeof(float));
        pushU32(rowBytes);
        const float *srcRow = rgb + size_t(y) * size_t(w) * 3;
        // B, G, R alphabetical channel order
        for (int c : {2, 1, 0}) {
            for (int x = 0; x < w; ++x) plane[size_t(x)] = srcRow[size_t(x) * 3 + c];
            push(plane.data(), rowFloats * sizeof(float));
        }
        if (depth) {
            push(depth + size_t(y) * size_t(w), rowFloats * sizeof(float));
        }
    }
    return writeAllBytesAtomic(path, buf.data(), buf.size(), true);
}

bool writeExportImage(const std::wstring &path, ImageFormat fmt,
                      const uint8_t *bgr, const float *rgb, const float *depth,
                      const float *passes, unsigned passMask, int w, int h, int dpi) {
    switch (fmt) {
        case ImageFormat::PNG: return encodeWicImageW(path.c_str(), bgr, w, h, dpi, true, 0, true);
        case ImageFormat::JPEG: return encodeWicImageW(path.c_str(), bgr, w, h, dpi, false, 0, true);
        case ImageFormat::TGA: return writeTgaImage(path, bgr, w, h);
        case ImageFormat::EXR: return writeExrImage(path, rgb, depth, passes, passMask, w, h);
    }
    return false;
}

VideoPipeWriter::~VideoPipeWriter() {
    close();
}

std::wstring VideoPipeWriter::locateFfmpeg() {
    wchar_t exe[MAX_PATH * 2]{};
    const DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH * 2);
    if (n > 0 && n < MAX_PATH * 2) {
        std::wstring dir(exe, n);
        const size_t slash = dir.find_last_of(L"\\/");
        if (slash != std::wstring::npos) {
            dir.resize(slash + 1);
            const std::wstring local = dir + L"bin\\ffmpeg.exe";
            if (GetFileAttributesW(local.c_str()) != INVALID_FILE_ATTRIBUTES) return local;
            const std::wstring root = dir + L"ffmpeg.exe";
            if (GetFileAttributesW(root.c_str()) != INVALID_FILE_ATTRIBUTES) return root;
        }
    }
    return L"ffmpeg.exe";
}

bool VideoPipeWriter::open(const ExportSettings &cfg, const std::wstring &optionalWavPath, std::string &err) {
    close();
    if (!validateExportSize(cfg, err)) return false;

    const std::wstring ffmpeg = locateFfmpeg();
    std::wstring cmd = L"\"" + ffmpeg + L"\" -y -f rawvideo -pix_fmt bgr24 -s " +
                       std::to_wstring(cfg.width) + L"x" + std::to_wstring(cfg.height) +
                       L" -r " + std::to_wstring(cfg.fps) + L" -i -";
    if (!optionalWavPath.empty() && GetFileAttributesW(optionalWavPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        cmd += L" -i \"" + optionalWavPath + L"\"";
    }
    if (cfg.codec == MovieCodec::H264) {
        cmd += L" -c:v libx264 -pix_fmt yuv420p -crf 18";
    } else if (cfg.codec == MovieCodec::Mpeg4) {
        cmd += L" -c:v mpeg4 -q:v 2";
    } else if (cfg.codec == MovieCodec::Cinepak) {
        cmd += L" -c:v cinepak";
    } else if (cfg.container == MovieContainer::MP4) {
        cmd += L" -c:v libx264rgb -qp 0";
    } else {
        cmd += L" -c:v rawvideo";
    }
    cmd += L" \"" + cfg.outputPath + L"\"";

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    HANDLE inRead = nullptr, inWrite = nullptr;
    if (!CreatePipe(&inRead, &inWrite, &sa, 0)) {
        err = "Failed to create ffmpeg stdin pipe.";
        return false;
    }
    SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = inRead;
    si.hStdOutput = nullptr;
    si.hStdError = nullptr;

    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE,
                                   CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(inRead);
    if (!ok) {
        CloseHandle(inWrite);
        err = "Failed to launch ffmpeg (is ffmpeg.exe in bin/?).";
        return false;
    }
    m_stdinWrite = inWrite;
    m_process = pi.hProcess;
    m_thread = pi.hThread;
    m_width = cfg.width;
    m_height = cfg.height;
    return true;
}

bool VideoPipeWriter::writeFrameBgr(const uint8_t *bgr, int w, int h) {
    if (!m_stdinWrite || !bgr || w != m_width || h != m_height) return false;
    const size_t total = size_t(w) * size_t(h) * 3;
    size_t pos = 0;
    while (pos < total) {
        const DWORD chunk = DWORD(std::min<size_t>(total - pos, 4u * 1024u * 1024u));
        DWORD written = 0;
        if (!WriteFile(static_cast<HANDLE>(m_stdinWrite), bgr + pos, chunk, &written, nullptr) || written == 0) {
            return false;
        }
        pos += written;
    }
    return true;
}

bool VideoPipeWriter::close(std::string *err) {
    if (!m_stdinWrite && !m_process) return true;
    if (m_stdinWrite) {
        CloseHandle(static_cast<HANDLE>(m_stdinWrite));
        m_stdinWrite = nullptr;
    }
    DWORD exitCode = 0;
    if (m_process) {
        WaitForSingleObject(static_cast<HANDLE>(m_process), INFINITE);
        GetExitCodeProcess(static_cast<HANDLE>(m_process), &exitCode);
        CloseHandle(static_cast<HANDLE>(m_process));
        m_process = nullptr;
    }
    if (m_thread) {
        CloseHandle(static_cast<HANDLE>(m_thread));
        m_thread = nullptr;
    }
    if (exitCode != 0) {
        if (err) *err = "ffmpeg exited with code " + std::to_string(exitCode) + ".";
        return false;
    }
    return true;
}

} // namespace sfm_core

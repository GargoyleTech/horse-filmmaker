#pragma once
#include <cstdint>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace dmx {
struct Attr;
class Document;
}

namespace sfm_core {

// Pure C++17 binary-5 DMX writer matching SessionFile::DmxWriter.
class DmxWriter {
    struct Node {
        int count = 0;
        std::vector<uint8_t> attributes;
    };
    std::map<std::string, int> m_symbols;
    std::vector<uint8_t> m_names;
    std::vector<uint8_t> m_headers;
    int m_originalSymbols = 0;
    std::map<int, std::map<int, int>> m_insertions;
    std::vector<Node> m_nodes;

public:
    std::map<int, int> dags;
    std::map<int, std::string> transformIds;

    static std::vector<uint8_t> word(int value);
    static std::vector<uint8_t> real(float value);
    static std::vector<uint8_t> flag(bool value);
    static std::vector<uint8_t> refs(std::initializer_list<int> items);
    static void appendBytes(std::vector<uint8_t> &dst, const void *src, size_t len);
    static void appendBytes(std::vector<uint8_t> &dst, const std::vector<uint8_t> &src);
    static void appendWord(std::vector<uint8_t> &dst, int value);
    static void appendReal(std::vector<uint8_t> &dst, float value);
    static void appendFlag(std::vector<uint8_t> &dst, bool value);

    std::vector<uint8_t> text(const std::string &str);
    void import(const dmx::Document &src, const uint8_t *data, size_t size);
    void renameProperty(const dmx::Document &src, int id, const dmx::Attr &a, const std::string &name);
    void removeProperty(const dmx::Document &src, int id, const dmx::Attr &a);
    void replaceField(const dmx::Document &src, int id, const char *field, int type, const std::vector<uint8_t> &value);
    void replaceFieldFrom(const dmx::Document &src, int source, int target, const char *field, int type,
                          const std::vector<uint8_t> &value);
    void rename(int id, const std::string &name);
    void assignGuid(int id, const uint8_t guid[16]);
    void appendRefs(const dmx::Document &src, int id, const char *key, const std::vector<int> &items);
    int add(const std::string &kind, const std::string &name, const uint8_t *guid16 = nullptr);
    int duplicateNode(int index);
    void set(int index, const std::string &key, int type, const std::vector<uint8_t> &value);
    void eraseElements(const dmx::Document &src, const std::set<int> &erased);
    std::map<int, int> copyClip(const dmx::Document &src, int clip, int parent, const std::string &name,
                                const std::set<int> &ownedSounds = {});
    void setTick(const dmx::Document &src, int original, int index, const char *key, int tick);
    void insertAfter(const dmx::Document &src, int track, int before, int item);
    std::vector<uint8_t> encode(const std::string &format = "sfm_session 20") const;
};

} // namespace sfm_core

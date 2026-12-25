#include "dmx_writer.h"
#include "base/core_util.h"
#include "dmx.hpp"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace sfm_core {

void DmxWriter::appendBytes(std::vector<uint8_t> &dst, const void *src, size_t len) {
    const auto *p = static_cast<const uint8_t *>(src);
    dst.insert(dst.end(), p, p + len);
}

void DmxWriter::appendBytes(std::vector<uint8_t> &dst, const std::vector<uint8_t> &src) {
    dst.insert(dst.end(), src.begin(), src.end());
}

void DmxWriter::appendWord(std::vector<uint8_t> &dst, int value) {
    appendBytes(dst, &value, 4);
}

void DmxWriter::appendReal(std::vector<uint8_t> &dst, float value) {
    appendBytes(dst, &value, 4);
}

void DmxWriter::appendFlag(std::vector<uint8_t> &dst, bool value) {
    dst.push_back(uint8_t(value));
}

std::vector<uint8_t> DmxWriter::word(int value) {
    std::vector<uint8_t> out(4);
    std::memcpy(out.data(), &value, 4);
    return out;
}

std::vector<uint8_t> DmxWriter::real(float value) {
    std::vector<uint8_t> out(4);
    std::memcpy(out.data(), &value, 4);
    return out;
}

std::vector<uint8_t> DmxWriter::flag(bool value) {
    return {uint8_t(value)};
}

std::vector<uint8_t> DmxWriter::refs(std::initializer_list<int> items) {
    std::vector<uint8_t> out;
    out.reserve(4 + items.size() * 4);
    appendWord(out, int(items.size()));
    for (int i : items) appendWord(out, i);
    return out;
}

static void replaceRange(std::vector<uint8_t> &buf, size_t pos, size_t len, const uint8_t *src, size_t srcLen) {
    if (pos > buf.size()) throw std::runtime_error("DMX buffer offset out of range.");
    const size_t clampedLen = (pos + len > buf.size()) ? (buf.size() - pos) : len;
    buf.erase(buf.begin() + pos, buf.begin() + pos + clampedLen);
    buf.insert(buf.begin() + pos, src, src + srcLen);
}

std::vector<uint8_t> DmxWriter::text(const std::string &str) {
    auto it = m_symbols.find(str);
    if (it != m_symbols.end()) return word(it->second);
    const int index = m_symbolCount++;
    m_symbols.emplace(str, index);
    appendBytes(m_names, str.data(), str.size());
    m_names.push_back(0);
    return word(index);
}

void DmxWriter::import(const dmx::Document &src, const uint8_t *data, size_t size) {
    const size_t start = src.header.size() + 1;
    if (start + 4 > size) throw std::runtime_error("Truncated DMX symbol table.");
    std::memcpy(&m_symbolCount, data + start, 4);
    const size_t namesEnd = size_t(src.tableEnd);
    const size_t hdrStart = namesEnd + 4;
    const size_t hdrLen = src.nodes.size() * 24;
    if (namesEnd < start + 4 || hdrStart + hdrLen > size) throw std::runtime_error("Invalid DMX header table.");
    m_names.assign(data + start + 4, data + namesEnd);
    // Reuse these strings, or every edit appends its own copies to the saved
    // table. A repeated string keeps its first index.
    m_symbols.clear();
    auto at = m_names.cbegin();
    for (int index = 0; at != m_names.cend(); ++index) {
        const auto end = std::find(at, m_names.cend(), uint8_t(0));
        m_symbols.emplace(std::string(at, end), index);
        at = end == m_names.cend() ? end : end + 1;
    }
    m_headers.assign(data + hdrStart, data + hdrStart + hdrLen);
    m_nodes.clear();
    m_nodes.reserve(src.nodes.size());
    for (const auto &e : src.nodes) {
        Node n;
        n.count = int(e.attrs.size());
        n.attributes.assign(data + e.begin + 4, data + e.end);
        m_nodes.push_back(std::move(n));
    }
}

void DmxWriter::renameProperty(const dmx::Document &src, int id, const dmx::Attr &a, const std::string &name) {
    const auto &node = src[id];
    const int start = int(a.data) - 5 - (a.kind > 14 ? 4 : 0) - int(node.begin) - 4;
    if (start < 0 || size_t(start + 4) > m_nodes[id].attributes.size() ||
        m_nodes[id].attributes.size() != size_t(node.end - node.begin) - 4) {
        throw std::runtime_error("Invalid attribute name offset.");
    }
    const auto sym = text(name);
    replaceRange(m_nodes[id].attributes, size_t(start), 4, sym.data(), 4);
}

void DmxWriter::removeProperty(const dmx::Document &src, int id, const dmx::Attr &a) {
    const auto &node = src[id];
    const dmx::Attr *next = &a + 1;
    const int start = int(a.data) - 5 - (a.kind > 14 ? 4 : 0);
    const int end = (next == node.attrs.data() + node.attrs.size())
                        ? int(node.end)
                        : int(next->data) - 5 - (next->kind > 14 ? 4 : 0);
    if (start < int(node.begin) + 4 || end <= start || end > int(node.end) ||
        m_nodes[id].attributes.size() != size_t(node.end - node.begin) - 4) {
        throw std::runtime_error("Invalid attribute bounds.");
    }
    const size_t pos = size_t(start - int(node.begin) - 4);
    m_nodes[id].attributes.erase(m_nodes[id].attributes.begin() + pos,
                                 m_nodes[id].attributes.begin() + pos + size_t(end - start));
    --m_nodes[id].count;
}

void DmxWriter::replaceField(const dmx::Document &src, int id, const char *field, int type,
                             const std::vector<uint8_t> &value) {
    replaceFieldFrom(src, id, id, field, type, value);
}

void DmxWriter::replaceFieldFrom(const dmx::Document &src, int source, int target, const char *field, int type,
                                 const std::vector<uint8_t> &value) {
    const auto &e = src[source];
    const auto *a = e.find(field);
    if (!a) {
        set(target, field, type, value);
        return;
    }
    if (a->kind != type || (type == 15 && !a->strings.empty())) {
        throw std::runtime_error("Unsupported bookmark attribute.");
    }
    int start = int(a->data - e.begin) - 4;
    int len = int(e.end - a->data);
    if (a + 1 != e.attrs.data() + e.attrs.size()) {
        const auto *next = a + 1;
        len = int(next->data - a->data) - 5 - (next->kind > 14 ? 4 : 0);
    }
    if (type > 14) {
        start -= 4;
        len += 4;
    }
    if (len < 0) throw std::runtime_error("Invalid attribute size.");
    auto &offsets = m_insertions[target];
    int delta = 0;
    for (auto it = offsets.begin(); it != offsets.end() && it->first <= start; ++it) {
        delta += it->second;
    }
    offsets[start + len] += int(value.size()) - len;
    replaceRange(m_nodes[target].attributes, size_t(start + delta), size_t(len), value.data(), value.size());
}

void DmxWriter::rename(int id, const std::string &name) {
    const auto sym = text(name);
    replaceRange(m_headers, size_t(id) * 24 + 4, 4, sym.data(), 4);
}

void DmxWriter::assignGuid(int id, const uint8_t guid[16]) {
    if (id < 0 || size_t(id) >= m_nodes.size()) throw std::runtime_error("Invalid element ID.");
    replaceRange(m_headers, size_t(id) * 24 + 8, 16, guid, 16);
}

void DmxWriter::appendRefs(const dmx::Document &src, int id, const char *key, const std::vector<int> &items) {
    const auto &e = src[id];
    const auto *a = e.find(key);
    std::vector<uint8_t> data;
    data.reserve(items.size() * 4);
    for (int item : items) appendWord(data, item);
    if (!a) {
        std::vector<uint8_t> payload;
        payload.reserve(4 + data.size());
        appendWord(payload, int(items.size()));
        appendBytes(payload, data);
        set(id, key, 15, payload);
        return;
    }
    if (a->kind != 15 || !a->strings.empty()) {
        throw std::runtime_error("Unsupported external scene references");
    }
    int start = int(a->data - e.begin) - 4;
    auto &offsets = m_insertions[id];
    int delta = 0;
    for (auto it = offsets.begin(); it != offsets.end() && it->first <= start; ++it) {
        delta += it->second;
    }
    offsets[start + int(a->count) * 4] += int(data.size());
    start += delta;
    auto &attr = m_nodes[id].attributes;
    const auto newCount = word(int(a->count) + int(items.size()));
    replaceRange(attr, size_t(start - 4), 4, newCount.data(), 4);
    attr.insert(attr.begin() + size_t(start + int(a->count) * 4), data.begin(), data.end());
}

int DmxWriter::add(const std::string &kind, const std::string &name, const uint8_t *guid16) {
    uint8_t generated[16]{};
    if (!guid16) {
        generateUuid16(generated);
        guid16 = generated;
    }
    appendBytes(m_headers, text(kind));
    appendBytes(m_headers, text(name));
    appendBytes(m_headers, guid16, 16);
    m_nodes.emplace_back();
    return int(m_nodes.size()) - 1;
}

int DmxWriter::duplicateNode(int index) {
    if (index < 0 || size_t(index) >= m_nodes.size()) {
        throw std::runtime_error("Invalid element to duplicate.");
    }
    Node copy = m_nodes[index];
    const size_t hOff = size_t(index) * 24;
    if (hOff + 8 > m_headers.size()) throw std::runtime_error("Invalid element header.");
    uint8_t guid[16]{};
    generateUuid16(guid);
    const std::vector<uint8_t> head(m_headers.begin() + hOff, m_headers.begin() + hOff + 8);
    appendBytes(m_headers, head);
    appendBytes(m_headers, guid, 16);
    m_nodes.push_back(std::move(copy));
    return int(m_nodes.size()) - 1;
}

void DmxWriter::set(int index, const std::string &key, int type, const std::vector<uint8_t> &value) {
    if (key == "transform" && type == 1 && value.size() == 4) {
        int t = 0;
        std::memcpy(&t, value.data(), 4);
        dags[t] = index;
    }
    Node &node = m_nodes[index];
    appendBytes(node.attributes, text(key));
    node.attributes.push_back(uint8_t(type));
    appendBytes(node.attributes, value);
    ++node.count;
}

void DmxWriter::eraseElements(const dmx::Document &src, const std::set<int> &erased) {
    if (erased.empty()) return;
    std::vector<int> map(m_nodes.size(), -1);
    int count = 0;
    for (int i = 0; i < int(m_nodes.size()); ++i) {
        if (!erased.count(i)) map[i] = count++;
    }
    if (map[0] != 0 || count + int(erased.size()) != int(m_nodes.size())) {
        throw std::runtime_error("Invalid rig graph.");
    }
    std::vector<uint8_t> kept;
    kept.reserve(size_t(24) * size_t(count));
    for (int i = 0; i < int(m_nodes.size()); ++i) {
        if (map[i] >= 0) {
            const auto &e = src[i];
            auto &raw = m_nodes[i].attributes;
            for (auto it = e.attrs.rbegin(); it != e.attrs.rend(); ++it) {
                if (it->refs.empty()) continue;
                int pos = int(it->data - e.begin) - 4;
                int cursor = pos;
                size_t ext = 0;
                int n = 0;
                std::vector<uint8_t> data;
                for (int r : it->refs) {
                    if (r == -2) {
                        const int len = 5 + int(it->strings.at(ext++).size());
                        appendBytes(data, raw.data() + cursor, size_t(len));
                        cursor += len;
                        ++n;
                        continue;
                    }
                    cursor += 4;
                    if (r >= 0 && map.at(r) < 0) {
                        if (it->kind != 15) {
                            throw std::runtime_error("Another object still uses a rig element.");
                        }
                        continue;
                    }
                    appendWord(data, r < 0 ? r : map.at(r));
                    ++n;
                }
                if (it->kind == 15) {
                    pos -= 4;
                    const auto countWord = word(n);
                    data.insert(data.begin(), countWord.begin(), countWord.end());
                }
                replaceRange(raw, size_t(pos), size_t(cursor - pos), data.data(), data.size());
            }
            appendBytes(kept, m_headers.data() + size_t(i) * 24, 24);
            if (i != map[i]) m_nodes[map[i]] = std::move(m_nodes[i]);
        }
    }
    m_headers.swap(kept);
    m_nodes.resize(size_t(count));
}

std::map<int, int> DmxWriter::copyClip(const dmx::Document &src, int clip, int parent, const std::string &name,
                                       const std::set<int> &ownedSounds) {
    std::map<int, int> remap;
    std::vector<int> pending;
    pending.push_back(clip);
    while (!pending.empty()) {
        const int i = pending.back();
        pending.pop_back();
        if (i < 0 || remap.count(i)) continue;
        const auto &e = src[i];
        if (i == 0 || i == parent ||
            (i != clip && (e.type == "DmeFilmClip" || (e.type == "DmeSoundClip" && !ownedSounds.count(i))))) {
            throw std::runtime_error("This clip has links to other clips or the session. Cannot split safely.");
        }
        const int index = int(m_nodes.size());
        Node duplicate = m_nodes[i];
        m_nodes.push_back(std::move(duplicate));
        remap.emplace(i, index);
        std::vector<uint8_t> header(m_headers.begin() + size_t(24) * i, m_headers.begin() + size_t(24) * i + 8);
        if (i == clip) {
            const auto sym = text(name);
            replaceRange(header, 4, 4, sym.data(), 4);
        }
        uint8_t guid[16]{};
        generateUuid16(guid);
        appendBytes(m_headers, header);
        appendBytes(m_headers, guid, 16);
        for (const auto &a : e.attrs) {
            for (int r : a.refs) {
                if (r >= 0) pending.push_back(r);
            }
        }
    }
    for (const auto &kv : remap) {
        const auto &e = src[kv.first];
        auto &attr = m_nodes[kv.second].attributes;
        for (const auto &a : e.attrs) {
            if (a.refs.empty()) continue;
            int p = int(a.data - e.begin) - 4;
            size_t n = 0;
            for (int r : a.refs) {
                if (r >= 0) {
                    const auto it = remap.find(r);
                    const auto mapped = word(it != remap.end() ? it->second : -1);
                    replaceRange(attr, size_t(p), 4, mapped.data(), 4);
                }
                if (r == -2) p += int(a.strings.at(n++).size()) + 1;
                p += 4;
            }
        }
    }
    return remap;
}

void DmxWriter::setTick(const dmx::Document &src, int original, int index, const char *key, int tick) {
    const auto &e = src[original];
    const auto *a = e.find(key);
    if (!a || a->kind != 7) throw std::runtime_error("Unsupported clip timing.");
    const auto w = word(tick);
    replaceRange(m_nodes[index].attributes, size_t(int(a->data - e.begin) - 4), 4, w.data(), 4);
}

void DmxWriter::insertAfter(const dmx::Document &src, int track, int before, int item) {
    const auto &e = src[track];
    const auto *a = e.find("children");
    if (!a || a->kind != 15 || !a->strings.empty()) throw std::runtime_error("Unsupported track references.");
    std::vector<int> clips;
    clips.reserve(a->refs.size() + 1);
    for (int r : a->refs) {
        clips.push_back(r);
        if (r == before) clips.push_back(item);
    }
    if (clips.size() != a->count + 1) throw std::runtime_error("Clip must occur exactly once on its track.");
    std::vector<uint8_t> data;
    data.reserve(4 + clips.size() * 4);
    appendWord(data, int(clips.size()));
    for (int i : clips) appendWord(data, i);
    replaceRange(m_nodes[track].attributes, size_t(int(a->data - e.begin) - 8), 4 + 4 * a->count,
                 data.data(), data.size());
}

std::vector<uint8_t> DmxWriter::encode(const std::string &format) const {
    const std::string header = "<!-- dmx encoding binary 5 format " + format + " -->\n";
    std::vector<uint8_t> out;
    appendBytes(out, header.data(), header.size());
    out.push_back(0);
    appendWord(out, m_symbolCount);
    appendBytes(out, m_names);
    appendWord(out, int(m_nodes.size()));
    appendBytes(out, m_headers);
    for (const auto &node : m_nodes) {
        appendWord(out, node.count);
        appendBytes(out, node.attributes);
    }
    return out;
}

} // namespace sfm_core

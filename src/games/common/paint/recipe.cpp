#include "recipe.h"
#include "recipe.pb.h"

#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/wire_format_lite.h>
#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <utility>

namespace SfmTf::Paint
{
namespace
{
    namespace wire = sfm_tf_paint_wire;
    using Input = google::protobuf::io::CodedInputStream;
    using Message = google::protobuf::MessageLite;
    using Format = google::protobuf::internal::WireFormatLite;
    template<class T> using Definitions = std::unordered_map<uint32_t, T>;

    constexpr uint32_t OperationType = 7, ItemType = 8, KitType = 9;
    constexpr size_t MaxFileBytes = 32 * 1024 * 1024;
    constexpr uint32_t MaxRecordBytes = 512 * 1024;

    bool readMessage(Input &input, Message &message)
    {
        return message.MergePartialFromCodedStream(&input) && input.ConsumedEntireMessage();
    }

    // CMsgPaintKit_Definition has a repeated Item at 5 and separate fields of
    // that same type at 6..50. Collect both without linking protobuf reflection.
    bool readMessage(Input &input, wire::Kit &kit)
    {
        while (input.BytesUntilLimit() > 0)
        {
            const uint32_t tag = input.ReadTag();
            const int field = Format::GetTagFieldNumber(tag);
            if (!field) return false;
            if (field != 1 && field != 3 && (field < 5 || field > 50))
            {
                if (!Format::SkipField(&input, tag)) return false;
                continue;
            }
            uint32_t bytes;
            if (Format::GetTagWireType(tag) != Format::WIRETYPE_LENGTH_DELIMITED ||
                !input.ReadVarint32(&bytes) || bytes > static_cast<uint32_t>(input.BytesUntilLimit()))
                return false;

            Message *part;
            if (field == 1) part = kit.mutable_header();
            else if (field == 3) part = kit.mutable_operation();
            else
            {
                if (kit.items_size() >= 512) return false;
                part = kit.add_items();
            }
            const auto limit = input.PushLimit(static_cast<int>(bytes));
            if (!readMessage(input, *part) || input.BytesUntilLimit() != 0) return false;
            input.PopLimit(limit);
        }
        return true;
    }

    template<class T>
    bool readDefinition(Input &input, Definitions<T> &definitions)
    {
        T message;
        // A single stage can nest Node, Stage and Combine messages. Retail
        // recipes reach 22 stages even before expanding operation references.
        input.SetRecursionLimit(128);
        if (!readMessage(input, message) || input.BytesUntilLimit() != 0 || !message.IsInitialized() ||
            message.header().variables_size() > 1024) return false;
        auto entry = definitions.try_emplace(message.header().defindex());
        if (!entry.second) return false;
        entry.first->second.Swap(&message);
        return true;
    }

    template<class T>
    const T *lookup(const Definitions<T> &definitions, const wire::Reference &ref, uint32_t type)
    {
        if (!ref.has_defindex() || (ref.has_type() && ref.type() != type)) return nullptr;
        auto it = definitions.find(ref.defindex());
        return it == definitions.end() ? nullptr : &it->second;
    }

    // VariableDict_t uses case-insensitive keys. Keep all values verbatim,
    // including ranges, until the compositor samples a particular instance.
    std::string key(std::string name)
    {
        for (char &c : name)
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        return name;
    }

    struct Resolver
    {
        struct Binding
        {
            const std::string *value;
            bool inherit;
        };
        const Definitions<wire::Operation> &operations;
        std::unordered_map<std::string, Binding> variables;
        // Bound expansion separately from wire parsing. Templates can reference
        // one another and a single value can be used by many output fields.
        size_t nodesLeft = 1024;
        size_t bytesLeft = 1024 * 1024;

        explicit Resolver(const Definitions<wire::Operation> &ops) : operations(ops) {}

        void overrideValue(const std::string &name, const std::string &text)
        {
            auto it = variables.find(key(name));
            if (it != variables.end() && it->second.inherit) it->second.value = &text;
        }

        void bind(const wire::Header &base, const wire::ItemData &item,
                  const wire::Header &itemHeader, const wire::Wear &wear)
        {
            // GetItemPaintKitDefinitionKV: only the base header declares keys
            // and locks. Subsequent layers update existing inheritable keys.
            for (const auto &v : base.variables())
                variables[key(v.name())] = {&v.value(), v.inherit()};
            for (const auto &v : item.variables()) overrideValue(v.variable(), v.text());
            for (const auto &v : itemHeader.variables()) overrideValue(v.name(), v.value());
            for (const auto &v : wear.variables()) overrideValue(v.variable(), v.text());
        }

        bool value(const wire::Field &field, std::string &out)
        {
            const std::string *text = &field.text();
            // A compiled field can contain both a variable and editor text.
            // OperationToKV always uses the variable when present.
            if (field.has_variable())
            {
                auto it = variables.find(key(field.variable()));
                if (it == variables.end()) return false;
                text = it->second.value;
            }
            if (text->size() > bytesLeft) return false;
            bytesLeft -= text->size();
            out = *text;
            return true;
        }

        template<class T>
        bool adjustments(const T &source, Stage &out)
        {
            return value(source.black(), out.black) && value(source.offset(), out.offset) &&
                   value(source.gamma(), out.gamma);
        }

        template<class T>
        bool transform(const T &source, Stage &out)
        {
            return adjustments(source, out) && value(source.rotation(), out.rotation) &&
                   value(source.translate_u(), out.translateU) && value(source.translate_v(), out.translateV) &&
                   value(source.scale_uv(), out.scaleUV) && value(source.flip_u(), out.flipU) &&
                   value(source.flip_v(), out.flipV);
        }

        bool combine(Operation op, const wire::Combine &source, Stage &out, unsigned depth)
        {
            out.op = op;
            return transform(source, out) && append(source.nodes(), out.children, depth);
        }

        bool stage(const wire::Stage &source, Stage &out, unsigned depth)
        {
            switch (source.stage_case())
            {
            case wire::Stage::kTexture:
            {
                const auto &texture = source.texture();
                out.op = Operation::Texture;
                return value(texture.texture(), out.texture) && value(texture.texture_red(), out.textureRed) &&
                       value(texture.texture_blue(), out.textureBlue) && transform(texture, out);
            }
            case wire::Stage::kAdd:
                return combine(Operation::Add, source.add(), out, depth);
            case wire::Stage::kLerp:
                return combine(Operation::Lerp, source.lerp(), out, depth);
            case wire::Stage::kMultiply:
                return combine(Operation::Multiply, source.multiply(), out, depth);
            case wire::Stage::kSelect:
            {
                const auto &select = source.select();
                out.op = Operation::Select;
                if (select.select_size() > 16 || !value(select.groups(), out.groups)) return false;
                for (const auto &v : select.select())
                    if (!value(v, out.select.emplace_back())) return false;
                return true;
            }
            case wire::Stage::kSticker:
            {
                const auto &sticker = source.sticker();
                out.op = Operation::Sticker;
                if (sticker.stickers_size() > 256) return false;
                for (const auto &v : sticker.stickers())
                {
                    Sticker &entry = out.stickers.emplace_back();
                    if (!value(v.base(), entry.base) || !value(v.spec(), entry.spec) ||
                        !value(v.weight(), entry.weight)) return false;
                }
                return value(sticker.dest_tl(), out.destTL) && value(sticker.dest_tr(), out.destTR) &&
                       value(sticker.dest_bl(), out.destBL) && adjustments(sticker, out) &&
                       append(sticker.nodes(), out.children, depth);
            }
            default: return false;
            }
        }

        bool append(const google::protobuf::RepeatedPtrField<wire::Node> &nodes,
                    std::vector<Stage> &out, unsigned depth)
        {
            if (depth > 64) return false;
            for (const auto &node : nodes)
            {
                if (!nodesLeft) return false;
                --nodesLeft;
                if (node.has_operation())
                {
                    // An operation such as "ao" contributes three sibling
                    // textures in place, all using the caller's variables.
                    const auto *op = lookup(operations, node.operation(), OperationType);
                    if (!op || !op->nodes_size() || !append(op->nodes(), out, depth + 1)) return false;
                }
                else if (!node.has_stage() || !stage(node.stage(), out.emplace_back(), depth + 1))
                    return false;
            }
            return true;
        }
    };
}

struct Recipes::Data
{
    Definitions<wire::Operation> operations;
    Definitions<wire::ItemTemplate> items;
    Definitions<wire::Kit> kits;

    bool read(const uint8_t *bytes, int size)
    {
        // VPD framing uses little-endian int32 type/count and int32 lengths.
        // Only payloads of the three rendering categories are protobuf-decoded.
        Input file(bytes, size);
        uint32_t recordsLeft = 65536;
        while (file.BytesUntilLimit() > 0)
        {
            uint32_t type, count;
            if (!file.ReadLittleEndian32(&type) || !file.ReadLittleEndian32(&count) ||
                count > recordsLeft) return false;
            recordsLeft -= count;
            for (uint32_t i = 0; i < count; ++i)
            {
                uint32_t length;
                if (!file.ReadLittleEndian32(&length) ||
                    length > static_cast<uint32_t>(file.BytesUntilLimit())) return false;
                if (type == OperationType || type == ItemType || type == KitType)
                {
                    if (!length || length > MaxRecordBytes) return false;
                    Input record(bytes + file.CurrentPosition(), static_cast<int>(length));
                    if (type == OperationType && !readDefinition(record, operations)) return false;
                    if (type == ItemType && !readDefinition(record, items)) return false;
                    if (type == KitType && !readDefinition(record, kits)) return false;
                }
                if (!file.Skip(static_cast<int>(length))) return false;
            }
        }
        return !operations.empty() && !items.empty() && !kits.empty();
    }
};

Recipes::Recipes() = default;
Recipes::~Recipes() = default;

bool Recipes::load(const void *bytes, size_t size)
{
    if (!bytes || !size || size > MaxFileBytes) return false;
    auto next = std::make_unique<Data>();
    if (!next->read(static_cast<const uint8_t *>(bytes), static_cast<int>(size))) return false;
    data = std::move(next);
    return true;
}

bool Recipes::resolve(int kit, int item, int wearCategory, Stage &root) const
{
    if (!data || kit < 0 || item < 0) return false;
    auto found = data->kits.find(static_cast<uint32_t>(kit));
    if (found == data->kits.end()) return false;
    const auto &definition = found->second;
    for (const auto &entry : definition.items())
    {
        const auto *model = lookup(data->items, entry.item_template(), ItemType);
        if (!model || model->item_definition_index() != static_cast<uint32_t>(item)) continue;
        if (!model->wear_size() || model->wear_size() > 5) return false;
        const auto &wear = model->wear(std::clamp(wearCategory, 1, model->wear_size()) - 1);
        // Legacy kits put both the operation and its base variables on the
        // wear-specific path. Modern kits use the kit header and shared graph.
        const auto *wearOp = lookup(data->operations, wear.operation(), OperationType);
        const auto *op = wearOp ? wearOp : lookup(data->operations, definition.operation(), OperationType);
        if (!op) return false;
        Resolver resolver(data->operations);
        resolver.bind(wearOp ? wearOp->header() : definition.header(), entry.data(), model->header(), wear);
        std::vector<Stage> stages;
        if (!resolver.append(op->nodes(), stages, 0) || stages.size() != 1) return false;
        root = std::move(stages.front());
        // Return the raw slot path even for the preview tool. Applicability
        // is a separate SDK check from recipe resolution.
        root.materialOverride = entry.data().material_override();
        return true;
    }
    return false;
}
}

#include "catalog.h"
#include "diagnostics.h"
#include "inventory.pb.h"
#include <cmath>
#include <cstring>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincrypt.h>
#include "tier1/keyvaluesjson.h"

namespace SfmTf
{
namespace
{
    int LocalSlot(uint32_t source)
    {
        if (source == 9) return Utility; // LOADOUT_POSITION_ACTION
        if (source <= Cosmetic2) return static_cast<int>(source);
        return source == 10 ? Cosmetic3 : -1;
    }

    bool attributeBits(const sfm_tf_wire::Attribute &attribute, uint32_t &bits)
    {
        // Both wire formats carry the same four bytes. Zero is a valid value.
        if (attribute.has_value_bytes())
        {
            if (attribute.value_bytes().size() != sizeof(bits)) return false;
            std::memcpy(&bits, attribute.value_bytes().data(), sizeof(bits));
            return true;
        }
        if (!attribute.has_value()) return false;
        bits = attribute.value();
        return true;
    }

    float attributeFloat(uint32_t bits)
    {
        float value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }

    uint32_t paintColor(uint32_t bits)
    {
        const float color = attributeFloat(bits);
        if (!(color >= 1 && color <= 0xffffff)) return 0;
        return static_cast<uint32_t>(color);
    }

    void readPaint(const sfm_tf_wire::Item &source, Item &item)
    {
        if (source.has_original_id() && source.original_id() != UINT64_MAX)
            item.paintSeed = source.original_id();
        std::optional<uint32_t> low, high;
        for (int index = 0; index < source.attributes_size(); ++index)
        {
            const auto &attribute = source.attributes(index);
            uint32_t bits;
            if (!attributeBits(attribute, bits)) continue;
            switch (attribute.definition())
            {
            case 142: item.redPaint = paintColor(bits); break;
            case 261: item.bluePaint = paintColor(bits); break;
            case 725: // set_item_texture_wear
            case 749: // texture_wear_default
            {
                const float wear = attributeFloat(bits);
                if (std::isfinite(wear))
                    (attribute.definition() == 725 ? item.paintWear : item.defaultWear) = wear;
                break;
            }
            case 834: // paintkit_proto_def_index
                if (bits <= INT32_MAX) item.paintKit = static_cast<int>(bits);
                break;
            case 866: low = bits; break;  // custom_paintkit_seed_lo
            case 867: high = bits; break; // custom_paintkit_seed_hi
            }
        }
        if (low && high) item.paintSeed = (uint64_t(*high) << 32) | *low;
        if (item.redPaint == 1)
        {
            // Legacy team paint, as in CEconItemView::GetModifiedRGBValue.
            item.redPaint = 12073019;
            item.bluePaint = 5801378;
        }
        else if (!item.bluePaint || !item.redPaint) item.bluePaint = item.redPaint;
    }
}

Status ParseResponse(const char *data, int size, uint64_t expectedOwner, Snapshot &snapshot)
{
    if (!expectedOwner || !data || size <= 0 || size > 16 * 1024 * 1024) return Status::Failed;
    KeyValuesJSONParser parser(data, size);
    KeyValues *response = parser.ParseFile();
    if (!response) return Status::Failed;
    KeyValues::AutoDelete cleanup(response);
    const int result = response->GetInt("result");
    TraceInventory("ISDK result", result);
    if (result == 15 || result == 21) return Status::Denied;
    if (result != 1) return Status::Failed;
    if (response->GetUint64("steamID") != expectedOwner) return Status::Denied;

    const char *encoded = response->GetString("msg");
    if (!*encoded) return Status::Failed;
    DWORD bytes = 0;
    constexpr DWORD format = CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT;
    if (!CryptStringToBinaryA(encoded, 0, format, nullptr, &bytes, nullptr, nullptr) || !bytes)
        return Status::Failed;
    std::vector<BYTE> payload(bytes);
    if (!CryptStringToBinaryA(encoded, 0, format, payload.data(), &bytes, nullptr, nullptr))
        return Status::Failed;

    sfm_tf_wire::Cache cache;
    if (!cache.ParseFromArray(payload.data(), static_cast<int>(bytes))) return Status::Failed;
    if ((cache.has_owner() && cache.owner() != expectedOwner) ||
        (cache.has_owner_soid() && cache.owner_soid().id() != expectedOwner))
        return Status::Denied;
    if (cache.has_version() && cache.version() != response->GetUint64("version")) return Status::Failed;

    Snapshot received;
    for (int groupIndex = 0; groupIndex < cache.objects_size(); ++groupIndex)
    {
        const auto &group = cache.objects(groupIndex);
        if (group.type_id() != 1) continue;
        for (int index = 0; index < group.data_size(); ++index)
        {
            sfm_tf_wire::Item source;
            if (!source.ParseFromString(group.data(index)) || !source.has_definition() || !source.id())
                return Status::Failed;
            if (source.account() != static_cast<uint32_t>(expectedOwner)) return Status::Denied;
            Item item;
            item.id = source.id();
            item.definition = source.definition();
            item.position = source.position() & 0xffff;
            item.quality = source.quality();
            item.quantity = source.quantity();
            item.level = source.level();
            item.style = source.style();
            readPaint(source, item);
            item.customName = source.custom_name();
            received.items.push_back(std::move(item));
            for (int entry = 0; entry < source.equipped_size(); ++entry)
            {
                const auto &choice = source.equipped(entry);
                const int slot = LocalSlot(choice.slot());
                if (choice.has_slot() && ValidSlot(choice.player_class(), slot))
                    received.defaults[choice.player_class()][slot] = source.id();
            }
        }
    }
    snapshot = std::move(received);
    return Status::Ready;
}
}

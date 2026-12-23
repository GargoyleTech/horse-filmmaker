#pragma once
#include <cstdint>
#include <cstring>
#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"
// Restricted untyped donor adapter. No stock-layout pointer casts are used.
namespace ifm_symbol_map_keytime {
inline bool ReadVectorLayer(const CDmElement* layer, int index, std::int32_t& out) {
 if (!layer || !layer->GetTypeString() || std::strcmp(layer->GetTypeString(), "DmeVector3LogLayer") != 0 || index < 0) return false;
 const CDmAttribute* attr=layer->GetAttribute("times");
 if (!attr || attr->GetType()!=AT_TIME_ARRAY) return false;
 CDmrArrayConst<DmeTime_t> times(attr);
 if (!times.IsValid() || index >= times.Count()) return false;
 out=times[index].GetTenthsOfMS(); return true;
}
}

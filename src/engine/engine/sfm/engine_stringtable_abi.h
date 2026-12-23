#pragma once

// Stock SFM engine.dll, 32-bit MSVC ABI. This is a declaration for an
// engine-owned interface, not an implementation or a factory registration.
// Do not delete these objects: RemoveAllTables invalidates all table pointers.
namespace sfm_engine_stringtable {

inline constexpr char kClientInterface[] = "VEngineClientStringTable001";
inline constexpr char kServerInterface[] = "VEngineServerStringTable001";
inline constexpr int kInvalidStringIndex = 0xffff;
inline constexpr int kMaxTables = 32;

class Table;
using StringChanged = void (*)(void* object, Table* table, int index,
                               const char* value, const void* user_data);

// Slots 0-13, in order. The stock concrete vtable has two additional slots;
// those are implementation methods and are intentionally not exposed here.
class Table {
public:
    virtual ~Table() = default;
    virtual const char* GetTableName() const = 0;
    virtual int GetTableId() const = 0;
    virtual int GetNumStrings() const = 0;
    virtual int GetMaxStrings() const = 0;
    virtual int GetEntryBits() const = 0;
    virtual void SetTick(int tick) = 0;
    virtual bool ChangedSinceTick(int tick) const = 0;
    virtual int AddString(bool is_server, const char* value, int length = -1,
                          const void* user_data = nullptr) = 0;
    virtual const char* GetString(int index) const = 0;
    virtual void SetStringUserData(int index, int length, const void* user_data) = 0;
    virtual const void* GetStringUserData(int index, int* length) const = 0;
    virtual int FindStringIndex(const char* value) = 0;
    virtual void SetStringChangedCallback(void* object, StringChanged callback) = 0;
};

// Slots 0-7. Table pointers are borrowed from this container.
class Container {
public:
    virtual ~Container() = default;
    virtual Table* CreateStringTable(const char* name, int max_entries,
                                     int user_data_fixed_size = 0,
                                     int user_data_network_bits = 0,
                                     int flags = 0) = 0;
    virtual void RemoveAllTables() = 0;
    virtual Table* FindTable(const char* name) const = 0;
    virtual Table* GetTable(int id) const = 0;
    virtual int GetNumTables() const = 0;
    virtual void SetAllowClientSideAddString(Table* table, bool allow) = 0;
    virtual void CreateDictionary(const char* map_name) = 0;
};

} // namespace sfm_engine_stringtable

#pragma once

#include <vector>
#include "movieobjects/dmeeditortypedictionary.h"

namespace sfm {

// Owns the invalid-file-ID metadata created by IFM's editor initializer.
// The donor DataModel and its typed factories must outlive this owner.
class EditorDictionary {
public:
    EditorDictionary() = default;
    ~EditorDictionary() { Clear(); }
    EditorDictionary(const EditorDictionary&) = delete;
    EditorDictionary& operator=(const EditorDictionary&) = delete;

    bool Initialize();
    void Clear();
    CDmeEditorTypeDictionary* Get() const { return dictionary_; }

private:
    template <class T> T* Create(const char* name);
    CDmeEditorType* AddType(const char* name);
    bool AddPickers(CDmeEditorType* type);
    bool AddChoice(CDmeEditorType* type, const char* attribute, const char* name,
                   const char* choiceType, const char* textType);
    bool AddCurveMetadata();

    std::vector<DmElementHandle_t> handles_;
    CDmeEditorTypeDictionary* dictionary_ = nullptr;
};

}

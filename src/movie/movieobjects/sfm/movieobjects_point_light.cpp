enum DmAttributeType_t { AT_FLOAT = 3 };

class CDmAttribute
{
public:
    template <typename T> void SetValue(const T &value);
};

class CDmElement
{
    CDmAttribute *AddExternalAttribute(const char *name, DmAttributeType_t type, void *storage);
    friend class CDmePointLight;
};

class CDmePointLight : public CDmElement
{
    char lightBaseFields[0xb0];

    struct FloatAttribute
    {
        float value;
        CDmAttribute *attribute;
    };

    FloatAttribute m_flAttenuation0, m_flAttenuation1, m_flAttenuation2, m_flMaxDistance;

    __forceinline void Set(FloatAttribute &field, const char *name, float initial)
    {
        field.attribute = AddExternalAttribute(name, AT_FLOAT, &field.value);
        field.attribute->SetValue(initial);
    }

protected:
    void OnConstruction();
};

void CDmePointLight::OnConstruction()
{
    Set(m_flAttenuation0, "constantAttenuation", 0.0f);
    Set(m_flAttenuation1, "linearAttenuation", 0.0f);
    Set(m_flAttenuation2, "quadraticAttenuation", 1500.0f);
    Set(m_flMaxDistance, "maxDistance", 600.0f);
}

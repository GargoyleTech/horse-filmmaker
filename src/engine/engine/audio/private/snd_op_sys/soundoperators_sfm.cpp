// Recovered from engine.dll's CSoundOperator RTTI and its five-slot vtables.
#include "audio_pch.h"
#include "snd_dma.h"
#include "snd_device.h"
#include "sound_private.h"
#include "snd_sfx.h"
#include "cl_splitscreen.h"
#include "snd_mixgroups.h"
#include "sos_op.h"
#include "tier1/KeyValues.h"
#include "tier2/interval.h"

extern ConVar snd_sos_show_operator_updates;

class CSoundOperator
{
public:
    CSoundOperator();
    int GetOutputOffset( const char *name ) const;
    virtual void SetDefaults( void *memory ) const = 0;
    virtual size_t GetSize() const = 0;
    virtual void Execute( void *memory, channel_t *channel, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const = 0;
    virtual void Print( void *memory, CSosOperatorStack *stack, int index, int level ) const = 0;
    virtual void ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const = 0;

protected:
    bool BaseParseKV( CSosOperatorStack *stack, void *memory, const char *name, const char *value ) const;
    __declspec(noinline) int ParseValueRef( CSosOperatorStack *stack, const char *name, const char *value ) const;
    __declspec(noinline) int BaseParseHasArrayIndice( const char *name ) const;
    void PrintIO( void *memory, int level ) const;

    void PrintBaseParams( void *memory, CSosOperatorStack *stack, int index, int level ) const;
    CUtlDict<int, int> outputNames;
    CUtlVector<int> outputOffsets;
    CUtlVector<int> outputCounts;
    CUtlDict<int, int> inputNames;
    CUtlVector<int> inputOffsets;
    CUtlVector<int> connectionOffsets;
    CUtlVector<int> inputCounts;

    void PrintUpdate( void *memory, CSosOperatorStack *stack, int index ) const
    {
        if ( snd_sos_show_operator_updates.GetBool() )
            Print( memory, stack, index, 0 );
    }
};

CSoundOperator::CSoundOperator()
{
}

int CSoundOperator::GetOutputOffset( const char *name ) const
{
    int index = outputNames.Find( name );
    if ( !outputOffsets.IsValidIndex( index ) )
    {
        Log_Warning( LOG_SND_OPERATORS, "Error: Unable to find referenced sound operator output: %s", name );
        return -1;
    }
    return outputOffsets[index];
}

int CSoundOperator::BaseParseHasArrayIndice( const char *name ) const
{
    int index = -1;
    char token[64];
    Q_strncpy( token, name, sizeof(token) );
    char *indexToken = strtok( NULL, "]" );
    if ( indexToken && *indexToken )
        index = Q_atoi( indexToken );
    return index;
}

int CSoundOperator::ParseValueRef( CSosOperatorStack *stack, const char *name, const char *value ) const
{
    if ( value[0] == '@' )
    {
        ++value;
        char token[64];
        Q_strncpy( token, value, sizeof(token) );
        char *operatorName = strtok( token, "." );
        char *outputName = strtok( NULL, "" );
        int offset = stack->GetOperatorOutputOffset( operatorName, outputName );
        if ( offset < 0 )
            return -1;
        int index = BaseParseHasArrayIndice( outputName );
        if ( index > -1 )
            offset += index;
        return offset;
    }
    return -1;
}

bool CSoundOperator::BaseParseKV( CSosOperatorStack *stack, void *memory, const char *name, const char *value ) const
{
    if ( !name || !*name || !value || !*value )
        return false;
    if ( !V_strcasecmp( name, "operator" ) )
        return true;

    int index = -1;
    char token[64];
    Q_strncpy( token, name, sizeof(token) );
    char *inputName = strtok( token, "[" );
    char *indexToken = strtok( NULL, "]" );
    bool fillInputArray = false;
    if ( indexToken && *indexToken )
    {
        if ( indexToken[0] == '*' )
            fillInputArray = true;
        else
            index = Q_atoi( indexToken );
    }
    int inputIndex = inputNames.Find( inputName );
    if ( !inputOffsets.IsValidIndex( inputIndex ) )
        return false;

    int count = inputCounts[inputIndex];
    int offset = ParseValueRef( stack, name, value );
    if ( offset > -1 )
    {
        int *connection = (int*)((char*)memory + connectionOffsets[inputIndex]);
        if ( index > -1 )
        {
            if ( index < count )
                connection[index] = offset;
            else
                Log_Warning( LOG_SND_OPERATORS, "Error: Illegal array access: %s", name );
        }
        else
        {
            for ( int i = 0; i < count; ++i )
            {
                if ( fillInputArray )
                    connection[i] = offset;
                else
                    connection[i] = offset + sizeof(float) * i;
            }
        }
    }
    else
    {
        float *input = (float*)((char*)memory + inputOffsets[inputIndex]);
        float number = RandomInterval( ReadInterval( value ) );
        if ( index > -1 )
        {
            if ( index < count )
                input[index] = number;
        }
        else
        {
            for ( int i = 0; i < count; ++i )
                input[i] = number;
        }
    }
    return true;
}

template<int N>
struct OperatorInput
{
    float value[N];
    int offset[N];

    void Init( float initial )
    {
        for ( int i = 0; i < N; ++i )
        {
            value[i] = initial;
            offset[i] = -1;
        }
    }
};

enum SoundMathOperation
{
    MATH_NONE, MATH_SET, MATH_ADD, MATH_SUBTRACT, MATH_MULTIPLY, MATH_MAX, MATH_MIN, MATH_INVERT
};

template<int N>
struct OperatorMath
{
    OperatorInput<N> input1, input2;
    float output[N];
    int operation, count;

    void Init()
    {
        for ( int i = 0; i < N; ++i )
            output[i] = 0.0f;
        input1.Init( 0.0f );
        input2.Init( 0.0f );
        operation = MATH_MULTIPLY;
        count = N;
    }
};

struct OperatorOutput
{
    OperatorInput<1> scalar;
    OperatorInput<3> vector;
    OperatorInput<6> speakers;
    int type;
};

struct OperatorElapsedTime { float total; };

struct OperatorPosition
{
    OperatorInput<3> position;
    float output;
};

struct OperatorLevel
{
    OperatorInput<1> distance, level;
    float output;
};

struct OperatorDashboard
{
    bool music;
    float output;
};

struct OperatorSourceInfo
{
    float position[3], angles[3], radius, volume, level, pitch;
    int source;
};

struct OperatorRemap
{
    OperatorInput<1> inputMin, inputMax, outputMin, outputMax, input;
    float output;
};

struct OperatorSpatialize
{
    OperatorInput<3> position;
    OperatorInput<1> distance, radius;
    float speakers[6];
};

struct OperatorConvar
{
    char name[64];
    float output;
};

struct OperatorMixGroup
{
    int group;
    float volume, level, dsp;
};

#define DECLARE_OPERATOR( name, state ) \
    class CSoundOperator##name : public CSoundOperator \
    { \
    public: \
        CSoundOperator##name(); \
        virtual void SetDefaults( void *memory ) const; \
        virtual size_t GetSize() const; \
        virtual void ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const; \
        virtual void Print( void *memory, CSosOperatorStack *stack, int index, int level ) const; \
        virtual void Execute( void *memory, channel_t *channel, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const; \
    }; \
    size_t CSoundOperator##name::GetSize() const { return sizeof( state ); }

struct OperatorStopEntry
{
    OperatorInput<1> maxVoices;
    char entry[64];
    bool matchEntry;
    char sound[64];
    bool matchSound, matchEntity, matchChannel;
};

struct OperatorSplitFloat
{
    char startOperator[64];
    float clientValues[4];
    OperatorInput<1> input;
    float output;
    // GetSize returns 0x70. These trailing bytes are outside all registered ports.
    unsigned char trailing[20];
};

struct OperatorSplitSpeakers
{
    char startOperator[64];
    float speakerVolumes[4][6];
};

DECLARE_OPERATOR( StopEntry, OperatorStopEntry )
DECLARE_OPERATOR( MergeSSSpeakers, OperatorSplitSpeakers )
DECLARE_OPERATOR( AccumulateSSFloat, OperatorSplitFloat )
DECLARE_OPERATOR( Float, OperatorMath<1> )
DECLARE_OPERATOR( Vec3, OperatorMath<3> )
DECLARE_OPERATOR( Speakers, OperatorMath<6> )
DECLARE_OPERATOR( Output, OperatorOutput )
DECLARE_OPERATOR( ElapsedTime, OperatorElapsedTime )
DECLARE_OPERATOR( SourceInfo, OperatorSourceInfo )
DECLARE_OPERATOR( SourceDistance, OperatorPosition )
DECLARE_OPERATOR( Facing, OperatorPosition )
DECLARE_OPERATOR( Falloff, OperatorLevel )
DECLARE_OPERATOR( Occlusion, OperatorPosition )
DECLARE_OPERATOR( Convar, OperatorConvar )
DECLARE_OPERATOR( Dashboard, OperatorDashboard )
DECLARE_OPERATOR( RemapValue, OperatorRemap )
DECLARE_OPERATOR( MixGroup, OperatorMixGroup )
DECLARE_OPERATOR( DistantDSP, OperatorLevel )
DECLARE_OPERATOR( SpatializeSpeakers, OperatorSpatialize )

void CSoundOperatorFloat::SetDefaults( void *memory ) const
{
    static_cast<OperatorMath<1>*>( memory )->Init();
}

void CSoundOperatorVec3::SetDefaults( void *memory ) const
{
    static_cast<OperatorMath<3>*>( memory )->Init();
}

void CSoundOperatorSpeakers::SetDefaults( void *memory ) const
{
    static_cast<OperatorMath<6>*>( memory )->Init();
}

void CSoundOperatorOutput::SetDefaults( void *memory ) const
{
    OperatorOutput *state = static_cast<OperatorOutput*>( memory );
    state->scalar.Init( 0.0f );
    state->vector.Init( 0.0f );
    state->speakers.Init( 0.0f );
    state->type = 0;
}

void CSoundOperatorElapsedTime::SetDefaults( void *memory ) const
{
    *static_cast<float*>( memory ) = 0.0f;
}

void CSoundOperatorSourceInfo::SetDefaults( void *memory ) const
{
    OperatorSourceInfo *state = static_cast<OperatorSourceInfo*>( memory );
    for ( int i = 0; i < 3; ++i )
        state->position[i] = 0.0f;
    for ( int i = 0; i < 3; ++i )
        state->angles[i] = 0.0f;
    state->radius = 0.0f;
    state->volume = 0.0f;
    state->level = 0.0f;
    state->pitch = 0.0f;
    state->source = 1;
}

void CSoundOperatorSourceDistance::SetDefaults( void *memory ) const
{
    OperatorPosition *state = static_cast<OperatorPosition*>( memory );
    state->output = 1.0f;
    state->position.Init( 0.0f );
}

void CSoundOperatorFacing::SetDefaults( void *memory ) const
{
    OperatorPosition *state = static_cast<OperatorPosition*>( memory );
    state->position.Init( 0.0f );
    state->output = 0.0f;
}

void CSoundOperatorFalloff::SetDefaults( void *memory ) const
{
    OperatorLevel *state = static_cast<OperatorLevel*>( memory );
    state->output = 1.0f;
    state->distance.Init( 1.0f );
    state->level.Init( 1.0f );
}

void CSoundOperatorDistantDSP::SetDefaults( void *memory ) const
{
    OperatorLevel *state = static_cast<OperatorLevel*>( memory );
    state->output = 1.0f;
    state->distance.Init( 1.0f );
    state->level.Init( 65.0f );
}

void CSoundOperatorOcclusion::SetDefaults( void *memory ) const
{
    OperatorPosition *state = static_cast<OperatorPosition*>( memory );
    state->position.Init( 0.0f );
    state->output = 1.0f;
}

void CSoundOperatorDashboard::SetDefaults( void *memory ) const
{
    OperatorDashboard *state = static_cast<OperatorDashboard*>( memory );
    state->output = 1.0f;
    state->music = true;
}

void CSoundOperatorConvar::SetDefaults( void *memory ) const
{
    static_cast<OperatorConvar*>( memory )->output = 1.0f;
}

void CSoundOperatorRemapValue::SetDefaults( void *memory ) const
{
    OperatorRemap *state = static_cast<OperatorRemap*>( memory );
    state->inputMin.Init( 0.0f );
    state->inputMax.Init( 0.1f );
    state->outputMin.Init( 0.0f );
    state->outputMax.Init( 1.0f );
    state->input.Init( 0.0f );
    state->output = 0.0f;
}

void CSoundOperatorMixGroup::SetDefaults( void *memory ) const
{
    OperatorMixGroup *state = static_cast<OperatorMixGroup*>( memory );
    state->volume = 1.0f;
    state->level = 1.0f;
    state->dsp = 1.0f;
}

void CSoundOperatorSpatializeSpeakers::SetDefaults( void *memory ) const
{
    OperatorSpatialize *state = static_cast<OperatorSpatialize*>( memory );
    state->radius.Init( 0.0f );
    state->distance.Init( 0.0f );
    state->position.Init( 0.0f );
    for ( int i = 0; i < 6; ++i )
        state->speakers[i] = 0.0f;
}

void CSoundOperatorElapsedTime::Execute( void *memory, channel_t *, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    PrintUpdate( memory, stack, index );
}

void CSoundOperatorDistantDSP::Execute( void *memory, channel_t *channel, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorLevel *state = static_cast<OperatorLevel*>( memory );
    state->output = SND_GetDspMix( channel, state->distance.value[0], state->level.value[0] );
    PrintUpdate( memory, stack, index );
}

void CSoundOperatorFalloff::Execute( void *memory, channel_t *, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorLevel *state = static_cast<OperatorLevel*>( memory );
    float mult = SNDLVL_TO_DIST_MULT( state->level.value[0] );
    state->output = SND_GetGainFromMult( 1.0f, mult, state->distance.value[0] );
    PrintUpdate( memory, stack, index );
}

void CSoundOperatorDashboard::Execute( void *memory, channel_t *, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorDashboard *state = static_cast<OperatorDashboard*>( memory );
    float value = 1.0f;
    if ( state->music )
        value = S_GetDashboarMusicMixValue();
    state->output = value;
    PrintUpdate( memory, stack, index );
}

// Older operators share their arithmetic helper. The scalar form uses a temporary
// result, while vector and speaker forms write the output array directly.
void ApplySoundOperatorMath( float *result, const float *first, const float *second, int count, int operation );
int GetSoundOperatorMathType( const char *name );
void PrintSoundOperatorMathType( int operation, int level );

void CSoundOperatorFloat::Execute( void *memory, channel_t *, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorMath<1> *state = static_cast<OperatorMath<1>*>( memory );
    float result;
    ApplySoundOperatorMath( &result, state->input1.value, state->input2.value, state->count, state->operation );
    state->output[0] = result;
    PrintUpdate( memory, stack, index );
}

void CSoundOperatorVec3::Execute( void *memory, channel_t *, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorMath<3> *state = static_cast<OperatorMath<3>*>( memory );
    ApplySoundOperatorMath( state->output, state->input1.value, state->input2.value, state->count, state->operation );
    PrintUpdate( memory, stack, index );
}

void CSoundOperatorSpeakers::Execute( void *memory, channel_t *, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorMath<6> *state = static_cast<OperatorMath<6>*>( memory );
    ApplySoundOperatorMath( state->output, state->input1.value, state->input2.value, state->count, state->operation );
    PrintUpdate( memory, stack, index );
}


extern Color OpColor;

void CSoundOperator::PrintBaseParams( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    const char *name = stack->GetOperatorName( index );
    Log_Msg( LOG_SND_OPERATORS, OpColor, "\n%*sName: %s\n", level, "    ", name );
    PrintIO( memory, level );
}



void CSoundOperatorFloat::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        if ( !V_strcasecmp( name, "apply" ) )
            static_cast<OperatorMath<1>*>( memory )->operation = GetSoundOperatorMathType( value );
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorFloat::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    PrintSoundOperatorMathType( static_cast<OperatorMath<1>*>( memory )->operation, level );
}

void CSoundOperatorVec3::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        if ( !V_strcasecmp( name, "apply" ) )
            static_cast<OperatorMath<3>*>( memory )->operation = GetSoundOperatorMathType( value );
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorVec3::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    PrintSoundOperatorMathType( static_cast<OperatorMath<3>*>( memory )->operation, level );
}

void CSoundOperatorSpeakers::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        if ( !V_strcasecmp( name, "apply" ) )
            static_cast<OperatorMath<6>*>( memory )->operation = GetSoundOperatorMathType( value );
        else if ( !V_strcasecmp( name, "left_front" ) )
            static_cast<OperatorMath<6>*>( memory )->input1.value[0] = RandomInterval( ReadInterval( value ) );
        else if ( !V_strcasecmp( name, "right_front" ) )
            static_cast<OperatorMath<6>*>( memory )->input1.value[1] = RandomInterval( ReadInterval( value ) );
        else if ( !V_strcasecmp( name, "left_rear" ) )
            static_cast<OperatorMath<6>*>( memory )->input1.value[2] = RandomInterval( ReadInterval( value ) );
        else if ( !V_strcasecmp( name, "right_rear" ) )
            static_cast<OperatorMath<6>*>( memory )->input1.value[3] = RandomInterval( ReadInterval( value ) );
        else if ( !V_strcasecmp( name, "center" ) )
            static_cast<OperatorMath<6>*>( memory )->input1.value[4] = RandomInterval( ReadInterval( value ) );
        else if ( !V_strcasecmp( name, "lfe" ) )
            static_cast<OperatorMath<6>*>( memory )->input1.value[5] = RandomInterval( ReadInterval( value ) );
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorSpeakers::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    PrintSoundOperatorMathType( static_cast<OperatorMath<6>*>( memory )->operation, level );
}

void CSoundOperatorElapsedTime::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorElapsedTime::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
}

void CSoundOperatorMixGroup::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        if ( !V_strcasecmp( name, "mixgroup" ) )
            static_cast<OperatorMixGroup*>( memory )->group = MXR_GetMixgroupFromName( value );
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorMixGroup::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sMixGrp: %s\n", level, "    ", MXR_GetGroupnameFromId( static_cast<OperatorMixGroup*>( memory )->group ) );
}

void CSoundOperatorSourceInfo::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        if ( !V_strcasecmp( name, "source" ) )
        {
            OperatorSourceInfo *state = static_cast<OperatorSourceInfo*>( memory );
            if ( !V_strcasecmp( value, "none" ) )
                state->source = 0;
            else if ( !V_strcasecmp( value, "emitter" ) )
                state->source = 1;
            else if ( !V_strcasecmp( value, "entity" ) )
                state->source = 2;
        }
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorOutput::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        if ( !V_strcasecmp( name, "output" ) )
        {
            OperatorOutput *state = static_cast<OperatorOutput*>( memory );
            if ( !V_strcasecmp( value, "volume" ) )
                state->type = 1;
            else if ( !V_strcasecmp( value, "dsp" ) )
                state->type = 2;
            else if ( !V_strcasecmp( value, "position" ) )
                state->type = 3;
            else if ( !V_strcasecmp( value, "speakers" ) )
                state->type = 4;
            else if ( !V_strcasecmp( value, "facing" ) )
                state->type = 5;
            else if ( !V_strcasecmp( value, "distvar" ) )
                state->type = 6;
            else if ( !V_strcasecmp( value, "pitch" ) )
                state->type = 7;
        }
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorDashboard::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        if ( !V_strcasecmp( name, "ds_type" ) )
        {
            OperatorDashboard *state = static_cast<OperatorDashboard*>( memory );
            state->music = !V_strcasecmp( value, "music" );
        }
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorSourceInfo::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    switch ( static_cast<OperatorSourceInfo*>( memory )->source )
    {
    case 1: Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sSource: emitter\n", level, "    " ); break;
    case 2: Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sSource: entity\n", level, "    " ); break;
    }
}

void CSoundOperatorConvar::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sConvar: %s\n", level, "    ", static_cast<OperatorConvar*>( memory )->name );
}

void CSoundOperatorConvar::Execute( void *memory, channel_t *, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorConvar *state = static_cast<OperatorConvar*>( memory );
    ConVarRef var( state->name );
    float output;
    if ( var.IsValid() )
        output = var.GetFloat();
    else
    {
        Log_Warning( LOG_SND_OPERATORS, "Warning: Unable to acquire convar value: %s\n", state->name );
        output = 1.0f;
    }
    state->output = output;
    PrintUpdate( memory, stack, index );
}
void CSoundOperatorOutput::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    const char *type = "none";
    switch ( static_cast<OperatorOutput*>( memory )->type )
    {
    case 1: type = "volume"; break;
    case 3: type = "position"; break;
    case 2: type = "dsp"; break;
    case 4: type = "speakers"; break;
    case 5: type = "facing"; break;
    case 6: type = "distvar"; break;
    case 7: type = "pitch"; break;
    }
    Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sOutput: %s\n", level, "    ", type );
}
void CSoundOperatorRemapValue::Execute( void *memory, channel_t *, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorRemap *state = static_cast<OperatorRemap*>( memory );
    // Both comparisons in SFM compare the embedded arrays by address.
    if ( state->inputMin.value > state->inputMax.value )
    {
        Log_Warning( LOG_SND_OPERATORS, "Warning: remap_value operator min arg is greater than max arg, swapping args\n" );
        state->inputMax.value[0] = state->inputMin.value[0];
    }
    if ( state->outputMin.value > state->outputMax.value )
    {
        Log_Warning( LOG_SND_OPERATORS, "Warning: remap_value operator map min arg is greater than map max arg, swapping args\n" );
        state->outputMax.value[0] = state->outputMin.value[0];
    }
    state->output = RemapVal( state->input.value[0], state->inputMin.value[0], state->inputMax.value[0],
                             state->outputMin.value[0], state->outputMax.value[0] );
    PrintUpdate( memory, stack, index );
}

int GetSoundOperatorMathType( const char *name )
{
    if ( !V_strcasecmp( name, "none" ) ) return MATH_NONE;
    if ( !V_strcasecmp( name, "set" ) ) return MATH_SET;
    if ( !V_strcasecmp( name, "add" ) ) return MATH_ADD;
    if ( !V_strcasecmp( name, "sub" ) ) return MATH_SUBTRACT;
    if ( !V_strcasecmp( name, "mult" ) ) return MATH_MULTIPLY;
    if ( !V_strcasecmp( name, "max" ) ) return MATH_MAX;
    if ( !V_strcasecmp( name, "min" ) ) return MATH_MIN;
    if ( !V_strcasecmp( name, "invert" ) ) return MATH_INVERT;
    return MATH_NONE;
}

template<int Channels>
__forceinline void ApplySoundOperatorChannels( float *out, const float *a, const float *b, int operation )
{
    for ( int i = 0; i < Channels; ++i )
    {
        switch ( operation )
        {
        case MATH_SET:      out[i] = a[i]; break;
        case MATH_ADD:      out[i] = a[i] + b[i]; break;
        case MATH_SUBTRACT: out[i] = a[i] - b[i]; break;
        case MATH_MULTIPLY: out[i] = a[i] * b[i]; break;
        case MATH_MAX:      out[i] = MAX( a[i], b[i] ); break;
        // The six-speaker path compares each channel against input A's second value.
        case MATH_MIN:      out[i] = MIN( a[Channels == 6 ? 1 : i], b[i] ); break;
        case MATH_INVERT:   out[i] = 1.0f - a[i]; break;
        }
    }
}

void ApplySoundOperatorMath( float *out, const float *a, const float *b, int count, int operation )
{
    if ( count == 1 )
        ApplySoundOperatorChannels<1>( out, a, b, operation );
    else if ( count == 6 )
        ApplySoundOperatorChannels<6>( out, a, b, operation );
    else if ( count == 3 )
        ApplySoundOperatorChannels<3>( out, a, b, operation );
}

void PrintSoundOperatorMathType( int operation, int level )
{
    const char *name;
    switch ( operation )
    {
    case MATH_NONE: name = "none"; break;
    case MATH_SET: name = "set"; break;
    case MATH_ADD: name = "add"; break;
    case MATH_SUBTRACT: name = "sub"; break;
    case MATH_MULTIPLY: name = "mult"; break;
    case MATH_MAX: name = "max"; break;
    case MATH_MIN: name = "min"; break;
    case MATH_INVERT: name = "invert"; break;
    default: name = "none"; break;
    }
    Log_Msg( LOG_SOUND_OPERATOR_SYSTEM, OpColor, "%*sOperation: %s\n", level, "    ", name );
}

void CSoundOperatorStopEntry::SetDefaults( void *memory ) const
{
    OperatorStopEntry *state = static_cast<OperatorStopEntry*>( memory );
    V_strncpy( state->entry, "", sizeof( state->entry ) );
    V_strncpy( state->sound, "", sizeof( state->sound ) );
    state->matchEntry = false;
    state->matchSound = false;
    state->matchEntity = false;
    state->matchChannel = false;
    state->maxVoices.Init( 1.0f );
}

void CSoundOperatorMergeSSSpeakers::SetDefaults( void *memory ) const
{
    OperatorSplitSpeakers *state = static_cast<OperatorSplitSpeakers*>( memory );
    for ( int slot = 0; slot < 4; ++slot )
        for ( int speaker = 0; speaker < 6; ++speaker )
            state->speakerVolumes[slot][speaker] = 0.0f;
}
void CSoundOperatorStopEntry::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        OperatorStopEntry *state = static_cast<OperatorStopEntry*>( memory );
        if ( !V_strcasecmp( name, "match_entry" ) )
        {
            state->matchEntry = true;
            V_strncpy( state->entry, value, sizeof( state->entry ) );
        }
        else if ( !V_strcasecmp( name, "match_sound" ) )
        {
            state->matchSound = true;
            V_strncpy( state->sound, value, sizeof( state->sound ) );
        }
        else if ( !V_strcasecmp( name, "match_entity" ) )
            state->matchEntity = !V_strcasecmp( value, "true" );
        else if ( !V_strcasecmp( name, "match_channel" ) )
            state->matchChannel = !V_strcasecmp( value, "true" );
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorMergeSSSpeakers::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( !name || !*name || !value || !*value || BaseParseKV( stack, memory, name, value ) )
            continue;
        OperatorSplitSpeakers *state = static_cast<OperatorSplitSpeakers*>( memory );
        if ( !V_strcasecmp( name, "iterate_operator" ) )
            V_strncpy( state->startOperator, value, sizeof( state->startOperator ) );
        else
            Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
    }
}

void CSoundOperatorMergeSSSpeakers::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sIterate Op: %s\n", level, "    ", static_cast<OperatorSplitSpeakers*>( memory )->startOperator );
}

void CSoundOperatorStopEntry::Print( void *memory, CSosOperatorStack *stack, int index, int level ) const
{
    PrintBaseParams( memory, stack, index, level );
    OperatorStopEntry *state = static_cast<OperatorStopEntry*>( memory );
    Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sMatch Entry: %s\n", level, "    ", state->entry );
    Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sMatch Sound: %s\n", level, "    ", state->sound );
    Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sMatch Entity: %s\n", level, "    ", state->matchEntity ? "true" : "false" );
    // Both diagnostics read the entity flag in SFM.
    Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sMatch Channel: %s\n", level, "    ", state->matchEntity ? "true" : "false" );
}

void CSoundOperatorOutput::Execute( void *memory, channel_t *channel, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorOutput *state = static_cast<OperatorOutput*>( memory );
    switch ( state->type )
    {
    case 3:
        channel->origin[0] = state->vector.value[0];
        channel->origin[1] = state->vector.value[1];
        channel->origin[2] = state->vector.value[2];
        break;
    case 2:
        channel->dspmix = state->scalar.value[0];
        break;
    case 4:
        ChannelSetVolTargets( channel, state->speakers.value, IFRONT_LEFT, CCHANVOLUMES / 2 );
        break;
    case 5:
        channel->dspface = state->scalar.value[0] * 2.0 - 1.0;
        break;
    case 6:
        channel->distmix = state->scalar.value[0];
        break;
    case 7:
        channel->basePitch = (int)( state->scalar.value[0] * 100 );
        channel->pitch = state->scalar.value[0];
        break;
    }
    PrintUpdate( memory, stack, index );
}


// In stock SFM registration starts by inserting the global instance into the operator
// dictionary. Each array then records its value offset, optional connection
// offset, and element count in parallel vectors.
//
// This engine's operator system (sos_system.cpp) is the CSosOperator one, and sos_op_*.cpp
// register a CSosOperator for every key below. CSoundOperator is not layout-compatible with
// CSosOperator (no virtual destructor or OpHelp slot, different per-op memory), so these
// instances must not go into m_vOperatorCollection: the dictionary allows duplicate keys and a
// lookup could hand sos_system a CSoundOperator, whose GetSize() slot is Execute(). TF content
// ships no scripts/sound_operator_stacks.txt; Portal 2's does and crashed in S_Init.
#define BEGIN_SOUND_OPERATOR( name, key ) \
    CSoundOperator##name g_CSoundOperator##name; \
    CSoundOperator##name::CSoundOperator##name() \
    { \
        (void)( key );

#define OPERATOR_OUTPUT( key, state, member, count ) \
    { \
        int index = outputOffsets.AddToTail( offsetof( state, member ) ); \
        outputCounts.AddToTail( count ); \
        outputNames.Insert( key, index ); \
    }

#define OPERATOR_INPUT( key, state, member, count ) \
    { \
        int index = inputOffsets.AddToTail( offsetof( state, member.value ) ); \
        connectionOffsets.AddToTail( offsetof( state, member.offset ) ); \
        inputCounts.AddToTail( count ); \
        inputNames.Insert( key, index ); \
    }

BEGIN_SOUND_OPERATOR( Float, "math_float" )
    OPERATOR_OUTPUT( "output", OperatorMath<1>, output, 1 )
    OPERATOR_INPUT( "input1", OperatorMath<1>, input1, 1 )
    OPERATOR_INPUT( "input2", OperatorMath<1>, input2, 1 )
}

BEGIN_SOUND_OPERATOR( Vec3, "math_vec3" )
    OPERATOR_OUTPUT( "output", OperatorMath<3>, output, 3 )
    OPERATOR_INPUT( "input1", OperatorMath<3>, input1, 3 )
    OPERATOR_INPUT( "input2", OperatorMath<3>, input2, 3 )
}

BEGIN_SOUND_OPERATOR( Speakers, "math_speakers" )
    OPERATOR_OUTPUT( "output", OperatorMath<6>, output, 6 )
    OPERATOR_INPUT( "input1", OperatorMath<6>, input1, 6 )
    OPERATOR_INPUT( "input2", OperatorMath<6>, input2, 6 )
}

BEGIN_SOUND_OPERATOR( Output, "sys_output" )
    OPERATOR_INPUT( "input_speakers", OperatorOutput, speakers, 6 )
    OPERATOR_INPUT( "input_vec3", OperatorOutput, vector, 3 )
    OPERATOR_INPUT( "input_float", OperatorOutput, scalar, 1 )
}

BEGIN_SOUND_OPERATOR( ElapsedTime, "get_elapsed_time" )
    OPERATOR_OUTPUT( "output_total", OperatorElapsedTime, total, 1 )
}

BEGIN_SOUND_OPERATOR( SourceInfo, "get_source_info" )
    OPERATOR_OUTPUT( "output_position", OperatorSourceInfo, position, 3 )
    OPERATOR_OUTPUT( "output_angles", OperatorSourceInfo, angles, 3 )
    OPERATOR_OUTPUT( "output_radius", OperatorSourceInfo, radius, 1 )
    OPERATOR_OUTPUT( "output_volume", OperatorSourceInfo, volume, 1 )
    OPERATOR_OUTPUT( "output_level", OperatorSourceInfo, level, 1 )
    OPERATOR_OUTPUT( "output_pitch", OperatorSourceInfo, pitch, 1 )
}

BEGIN_SOUND_OPERATOR( SourceDistance, "calc_source_distance" )
    OPERATOR_OUTPUT( "output", OperatorPosition, output, 1 )
    OPERATOR_INPUT( "input_position", OperatorPosition, position, 3 )
}

BEGIN_SOUND_OPERATOR( Falloff, "calc_falloff" )
    OPERATOR_OUTPUT( "output", OperatorLevel, output, 1 )
    OPERATOR_INPUT( "input_distance", OperatorLevel, distance, 1 )
    OPERATOR_INPUT( "input_level", OperatorLevel, level, 1 )
}

BEGIN_SOUND_OPERATOR( Occlusion, "calc_occlusion" )
    OPERATOR_INPUT( "input_position", OperatorPosition, position, 3 )
    OPERATOR_OUTPUT( "output", OperatorPosition, output, 1 )
}

BEGIN_SOUND_OPERATOR( Convar, "get_convar" )
    OPERATOR_OUTPUT( "output", OperatorConvar, output, 1 )
}

BEGIN_SOUND_OPERATOR( Dashboard, "get_dashboard" )
    OPERATOR_OUTPUT( "output", OperatorDashboard, output, 1 )
}

BEGIN_SOUND_OPERATOR( Facing, "calc_angles_facing" )
    OPERATOR_INPUT( "input_angles", OperatorPosition, position, 3 )
    OPERATOR_OUTPUT( "output", OperatorPosition, output, 1 )
}

BEGIN_SOUND_OPERATOR( RemapValue, "math_remap_float" )
    OPERATOR_INPUT( "input", OperatorRemap, input, 1 )
    OPERATOR_INPUT( "input_min", OperatorRemap, inputMin, 1 )
    OPERATOR_INPUT( "input_max", OperatorRemap, inputMax, 1 )
    OPERATOR_INPUT( "input_map_min", OperatorRemap, outputMin, 1 )
    OPERATOR_INPUT( "input_map_max", OperatorRemap, outputMax, 1 )
    OPERATOR_OUTPUT( "output", OperatorRemap, output, 1 )
}

BEGIN_SOUND_OPERATOR( MixGroup, "get_soundmixer" )
    OPERATOR_OUTPUT( "output_volume", OperatorMixGroup, volume, 1 )
    OPERATOR_OUTPUT( "output_level", OperatorMixGroup, level, 1 )
    OPERATOR_OUTPUT( "output_dsp", OperatorMixGroup, dsp, 1 )
}

BEGIN_SOUND_OPERATOR( DistantDSP, "calc_distant_dsp" )
    OPERATOR_OUTPUT( "output", OperatorLevel, output, 1 )
    OPERATOR_INPUT( "input_distance", OperatorLevel, distance, 1 )
    OPERATOR_INPUT( "input_level", OperatorLevel, level, 1 )
}

BEGIN_SOUND_OPERATOR( SpatializeSpeakers, "calc_spatialize_speakers" )
    OPERATOR_OUTPUT( "output", OperatorSpatialize, speakers, 6 )
    OPERATOR_INPUT( "input_radius", OperatorSpatialize, radius, 1 )
    OPERATOR_INPUT( "input_distance", OperatorSpatialize, distance, 1 )
    OPERATOR_INPUT( "input_position", OperatorSpatialize, position, 3 )
}

BEGIN_SOUND_OPERATOR( MergeSSSpeakers, "calc_merge_ss_speakers" )
}

void CSoundOperatorAccumulateSSFloat::SetDefaults( void *memory ) const
{
    OperatorSplitFloat *state = static_cast<OperatorSplitFloat*>( memory );
    state->input.Init( 0.0f );
    state->output = 0.0f;
    for ( int i = 0; i < 4; ++i )
        state->clientValues[i] = 0.0f;
}

BEGIN_SOUND_OPERATOR( AccumulateSSFloat, "calc_accumulate_ss_float" )
    OPERATOR_OUTPUT( "output", OperatorSplitFloat, output, 1 )
    OPERATOR_INPUT( "input", OperatorSplitFloat, input, 1 )
}

BEGIN_SOUND_OPERATOR( StopEntry, "sys_limit_voices" )
    OPERATOR_INPUT( "input_max_voices", OperatorStopEntry, maxVoices, 1 )
}

void CSoundOperatorConvar::ParseKV( CSosOperatorStack *stack, void *memory, KeyValues *keys ) const
{
    for ( KeyValues *key = keys->GetFirstSubKey(); key; key = key->GetNextKey() )
    {
        const char *name = key->GetName();
        const char *value = key->GetString();
        if ( name && *name && value && *value && !BaseParseKV( stack, memory, name, value ) )
        {
            if ( !V_strcasecmp( name, "convar" ) )
                V_strcpy( static_cast<OperatorConvar *>( memory )->name, value );
            else
                Log_Warning( LOG_SND_OPERATORS, "Error: Unknown sound operator attribute %s\n", name );
        }
    }
}

void CSoundOperatorFacing::Execute( void *memory, channel_t *channel, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const
{
    OperatorPosition *state = static_cast<OperatorPosition *>( memory );
    QAngle angles;
    angles[0] = state->position.value[0];
    angles[1] = state->position.value[1];
    angles[2] = state->position.value[2];
    // The retail scratch pad places the blended listener origin at 0xf8.
    const Vector &blendedListenerOrigin = *reinterpret_cast<const Vector *>(
        reinterpret_cast<const char *>( scratch ) + 0xf8 );
    float facing = SND_GetFacingDirection( channel, blendedListenerOrigin, angles );
    state->output = (facing + 1.0f) * 0.5f;
    PrintUpdate( memory, stack, index );
}

static int &GetSoundOperatorSlot( CScratchPad *scratch )
{
    return *reinterpret_cast<int *>( reinterpret_cast<unsigned char *>(scratch) + 0xf0 );
}

void CSoundOperatorMergeSSSpeakers::Execute( void *memory, channel_t *, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const
{
    const int slot = GetSoundOperatorSlot( scratch );
    if ( slot < splitscreen->GetNumSplitScreenPlayers() - 1 )
    {
        if ( snd_sos_show_operator_updates.GetBool() )
        {
            Print( memory, stack, index, 0 );
            Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sSS Client: %i\n", 1, "    ", slot );
        }
        GetSoundOperatorSlot( scratch ) = slot;
        return;
    }
    if ( snd_sos_show_operator_updates.GetBool() )
    {
        Print( memory, stack, index, 0 );
        Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sSS Client: %i\n", 1, "    ", GetSoundOperatorSlot(scratch) );
    }
}

void CSoundOperatorAccumulateSSFloat::Execute( void *memory, channel_t *, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const
{
    const int slot = GetSoundOperatorSlot( scratch );
    if ( slot < splitscreen->GetNumSplitScreenPlayers() - 1 )
    {
        if ( snd_sos_show_operator_updates.GetBool() )
        {
            Print( memory, stack, index, 0 );
            Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sSS Client: %i\n", 1, "    ", slot );
        }
        GetSoundOperatorSlot( scratch ) = slot;
        return;
    }

    OperatorSplitFloat *state = static_cast<OperatorSplitFloat *>( memory );
    float largest = state->clientValues[0];
    for ( int i = 0; i < splitscreen->GetNumSplitScreenPlayers(); ++i )
        largest = MAX( largest, state->clientValues[i] );
    state->output = largest;
    if ( snd_sos_show_operator_updates.GetBool() )
    {
        Log_Msg( LOG_SND_OPERATORS, OpColor, "%*sSS Client: %i\n", 1, "    ", GetSoundOperatorSlot(scratch) );
        Print( memory, stack, index, 0 );
    }
}

struct SoundOperatorListenerState
{
    Vector playerOrigin[MAX_SPLITSCREEN_CLIENTS];
    Vector playerForward[MAX_SPLITSCREEN_CLIENTS];
    Vector playerRight[MAX_SPLITSCREEN_CLIENTS];
    Vector playerUp[MAX_SPLITSCREEN_CLIENTS];
    Vector clientSourceVectors[MAX_SPLITSCREEN_CLIENTS];
    int splitScreenSlot;
    bool looping;
    bool playerSound;
    Vector blendedListenerOrigin;
    QAngle entityAngles;
    Vector entityOrigin;
    float entityRadius;
};

static_assert( offsetof(SoundOperatorListenerState, playerRight) == 0x60, "SFM listener right vectors" );
static_assert( offsetof(SoundOperatorListenerState, clientSourceVectors) == 0xc0, "SFM client source vectors" );
static_assert( offsetof(SoundOperatorListenerState, playerSound) == 0xf5, "SFM player sound flag" );
static_assert( offsetof(SoundOperatorListenerState, blendedListenerOrigin) == 0xf8, "SFM blended origin" );


void CSoundOperatorSourceDistance::Execute( void *memory, channel_t *, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const
{
    OperatorPosition *state = static_cast<OperatorPosition *>(memory);
    SoundOperatorListenerState *listener = reinterpret_cast<SoundOperatorListenerState *>(scratch);
    state->output = FLT_MAX;
    FOR_EACH_VALID_SPLITSCREEN_PLAYER( slot )
    {
        if ( listener->playerSound )
        {
            Vector forward;
            ConvertListenerVectorTo2D( &forward, &listener->playerRight[slot] );
            VectorMultiply( forward, 12.0f, listener->clientSourceVectors[slot] );
        }
        else
        {
            Vector position;
            position[0] = state->position.value[0];
            position[1] = state->position.value[1];
            position[2] = state->position.value[2];
            VectorSubtract( position, listener->playerOrigin[slot], listener->clientSourceVectors[slot] );
        }

        const float distance = VectorNormalize( listener->clientSourceVectors[slot] );
        if ( distance < state->output )
            state->output = distance;
    }
    PrintUpdate( memory, stack, index );
}

void CSoundOperatorOcclusion::Execute( void *memory, channel_t *channel, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const
{
    OperatorPosition *state = static_cast<OperatorPosition *>(memory);
    SoundOperatorListenerState *listener = reinterpret_cast<SoundOperatorListenerState *>(scratch);
    Vector position;
    position[0] = state->position.value[0];
    position[1] = state->position.value[1];
    position[2] = state->position.value[2];
    const bool trace = SND_ChannelOkToTrace( channel );
    float gain = 0.0f;
    FOR_EACH_VALID_SPLITSCREEN_PLAYER( slot )
    {
        const float listenerGain = SND_GetGainObscured( slot, &channel->gain[slot], channel, listener->playerOrigin[slot],
            listener->playerSound, listener->looping, true, trace, &position );
        gain = MAX( gain, listenerGain );
    }
    state->output = gain;
    PrintUpdate( memory, stack, index );
}



void CSoundOperatorMixGroup::Execute( void *memory, channel_t *channel, CScratchPad *, CSosOperatorStack *stack, int index ) const
{
    OperatorMixGroup *state = static_cast<OperatorMixGroup *>(memory);
    if ( state->group < 0 )
    {
        char soundName[MAX_PATH];
        channel->sfx->getname( soundName, sizeof(soundName) );
        Log_Warning( LOG_SND_OPERATORS, "Error: MixGroup index error, %s, %s", soundName,
            MXR_GetGroupnameFromId( state->group ) );
        return;
    }

    mixervalues_t values;
    MXR_GetValuesFromMixGroupIndex( &values, state->group );
    state->level = values.level;
    state->volume = values.volume;
    state->dsp = values.dsp;
    PrintUpdate( memory, stack, index );
    channel->last_mixgroupid = state->group;
}

// Refresh the entity-origin fields for a channel before exposing them as outputs.
void SND_GetEntitySpatialization( channel_t *channel, CScratchPad *scratch );

static_assert( offsetof(SoundOperatorListenerState, entityAngles) == 0x104, "SFM entity angles" );
static_assert( offsetof(SoundOperatorListenerState, entityOrigin) == 0x110, "SFM entity origin" );
static_assert( offsetof(SoundOperatorListenerState, entityRadius) == 0x11c, "SFM entity radius" );

void CSoundOperatorSourceInfo::Execute( void *memory, channel_t *channel, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const
{
    OperatorSourceInfo *state = static_cast<OperatorSourceInfo *>(memory);
    if ( state->source == 2 )
    {
        SND_GetEntitySpatialization( channel, scratch );
        const SoundOperatorListenerState *listener = reinterpret_cast<const SoundOperatorListenerState *>(scratch);
        state->position[0] = listener->entityOrigin[0];
        state->position[1] = listener->entityOrigin[1];
        state->position[2] = listener->entityOrigin[2];
        state->angles[0] = listener->entityAngles[0];
        state->angles[1] = listener->entityAngles[1];
        state->angles[2] = listener->entityAngles[2];
        state->radius = listener->entityRadius;
    }
    else if ( state->source == 1 )
    {
        state->position[0] = channel->origin[0];
        state->position[1] = channel->origin[1];
        state->position[2] = channel->origin[2];
        QAngle emitterAngles;
        VectorAngles( channel->direction, emitterAngles );
        state->angles[0] = emitterAngles[0];
        state->angles[1] = emitterAngles[1];
        state->angles[2] = emitterAngles[2];
        state->radius = channel->radius;
    }

    state->volume = channel->master_vol * (1.0 / 255.0);
    state->level = channel->m_flSoundLevel;
    state->pitch = channel->basePitch * 0.01;
    PrintUpdate( memory, stack, index );
}

void CSoundOperatorSpatializeSpeakers::Execute( void *memory, channel_t *, CScratchPad *scratch, CSosOperatorStack *stack, int index ) const
{
    OperatorSpatialize *state = static_cast<OperatorSpatialize *>(memory);
    SoundOperatorListenerState *listener = reinterpret_cast<SoundOperatorListenerState *>(scratch);

    const float radius = state->radius.value[0];
    const float distance = state->distance.value[0];
    float mono = 0.0f;
    if ( radius > 0.0f && distance < radius )
    {
        const float halfRadius = radius * 0.5f;
        mono = distance - halfRadius;
        if ( mono < 0.0f )
            mono = 0.0f;
        mono /= halfRadius;
        mono = 1.0f - mono;
    }

    Vector direction;
    Vector position;
    position[0] = state->position.value[0];
    position[1] = state->position.value[1];
    position[2] = state->position.value[2];
    float volumes[MAX_SPLITSCREEN_CLIENTS][CCHANVOLUMES / 2] = {0.0f};

    FOR_EACH_VALID_SPLITSCREEN_PLAYER( slot )
    {
        VectorSubtract( position, listener->playerOrigin[slot], direction );
        VectorNormalize( direction );
        g_AudioDevice->SpatializeChannel( slot, volumes[slot], direction, mono );
    }
    SND_MergeVolumes( volumes, state->speakers );
    PrintUpdate( memory, stack, index );
}

extern Color ConnectColor;
void CSoundOperator::PrintIO( void *memory, int level ) const
{
    for ( int i = 0; i < inputOffsets.Count(); ++i )
    {
        const char *name = inputNames.GetElementName( i );
        Log_Msg( LOG_SND_OPERATORS, OpColor, "%*s%s: ", level, "    ", name );
        const float *values = (const float *)((char *)memory + inputOffsets[i]);
        bool anyConnected = false;
        for ( int j = 0; j < inputCounts[i]; ++j )
        {
            bool isConnected = *((int *)((char *)memory + connectionOffsets[i]) + j) >= 0;
            anyConnected |= isConnected;
            if ( isConnected )
                Log_Msg( LOG_SND_OPERATORS, ConnectColor, "%f ", values[j] );
            else
                Log_Msg( LOG_SND_OPERATORS, OpColor, "%f ", values[j] );
        }
        Log_Msg( LOG_SND_OPERATORS, ConnectColor, "%s\n", anyConnected ? " (connected)" : "" );
    }
    for ( int i = 0; i < outputOffsets.Count(); ++i )
    {
        const char *name = outputNames.GetElementName( i );
        Log_Msg( LOG_SND_OPERATORS, OpColor, "%*s%s: ", level, "    ", name );
        const float *values = (const float *)((char *)memory + outputOffsets[i]);
        for ( int j = 0; j < outputCounts[i]; ++j )
            Log_Msg( LOG_SND_OPERATORS, OpColor, "%f ", values[j] );
        Log_Msg( LOG_SND_OPERATORS, OpColor, "\n" );
    }
}

void CSoundOperatorStopEntry::Execute( void *memory, channel_t *channel, CScratchPad *, CSosOperatorStack *, int ) const
{
    OperatorStopEntry *state = static_cast<OperatorStopEntry *>( memory );
    CUtlVector<int> matchingChannels;
    CChannelList list;
    g_ActiveChannels.GetActiveChannels( list );

    for ( int i = 0; i < list.Count(); ++i )
    {
        const int channelIndex = list.GetChannelIndex( i );
        if ( !channels[channelIndex].sfx )
            continue;

        bool matches = false;
        if ( state->matchEntry && channels[channelIndex].m_nSoundScriptHash > SOUNDEMITTER_INVALID_HANDLE )
        {
            const char *name = g_pSoundEmitterSystem->GetSoundName( channels[channelIndex].m_nSoundScriptHash );
            matches = !V_stricmp( name, state->entry );
        }
        if ( state->matchSound )
        {
            char name[64];
            channels[channelIndex].sfx->GetFileName( name, sizeof(name) );
            matches = !V_stricmp( name, state->sound );
        }
        if ( state->matchChannel )
            matches = channel->entchannel == channels[channelIndex].entchannel;
        if ( state->matchEntity )
        {
            if ( channel->soundsource == channels[channelIndex].soundsource )
                goto AddMatchingChannel;
            continue;
        }
        if ( !matches )
            continue;

    AddMatchingChannel:
        matchingChannels.AddToTail( channelIndex );
    }

    for ( int i = (int)state->maxVoices.value[0]; i < matchingChannels.Count(); ++i )
        S_FreeChannel( &channels[matchingChannels[i]] );
}
void CSoundOperatorSourceDistance::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorSourceDistance::ParseKV(CSosOperatorStack *s, void *m, KeyValues *keys) const
{
    for(KeyValues *k=keys->GetFirstSubKey();k;k=k->GetNextKey())
        if(*k->GetName() && *k->GetString() && !BaseParseKV(s,m,k->GetName(),k->GetString()))
            Log_Warning(LOG_SND_OPERATORS,"Unknown SourceDistance attribute %s\n",k->GetName());
}
void CSoundOperatorFalloff::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorFalloff::ParseKV(CSosOperatorStack *s, void *m, KeyValues *keys) const
{
    for(KeyValues *k=keys->GetFirstSubKey();k;k=k->GetNextKey())
        if(*k->GetName() && *k->GetString() && !BaseParseKV(s,m,k->GetName(),k->GetString()))
            Log_Warning(LOG_SND_OPERATORS,"Unknown Falloff attribute %s\n",k->GetName());
}
void CSoundOperatorOcclusion::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorOcclusion::ParseKV(CSosOperatorStack *s, void *m, KeyValues *keys) const
{
    for(KeyValues *k=keys->GetFirstSubKey();k;k=k->GetNextKey())
        if(*k->GetName() && *k->GetString() && !BaseParseKV(s,m,k->GetName(),k->GetString()))
            Log_Warning(LOG_SND_OPERATORS,"Unknown Occlusion attribute %s\n",k->GetName());
}
void CSoundOperatorDashboard::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorFacing::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorFacing::ParseKV(CSosOperatorStack *s, void *m, KeyValues *keys) const
{
    for(KeyValues *k=keys->GetFirstSubKey();k;k=k->GetNextKey())
        if(*k->GetName() && *k->GetString() && !BaseParseKV(s,m,k->GetName(),k->GetString()))
            Log_Warning(LOG_SND_OPERATORS,"Unknown Facing attribute %s\n",k->GetName());
}
void CSoundOperatorRemapValue::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorRemapValue::ParseKV(CSosOperatorStack *s, void *m, KeyValues *keys) const
{
    for(KeyValues *k=keys->GetFirstSubKey();k;k=k->GetNextKey())
        if(*k->GetName() && *k->GetString() && !BaseParseKV(s,m,k->GetName(),k->GetString()))
            Log_Warning(LOG_SND_OPERATORS,"Unknown RemapValue attribute %s\n",k->GetName());
}
void CSoundOperatorDistantDSP::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorDistantDSP::ParseKV(CSosOperatorStack *s, void *m, KeyValues *keys) const
{
    for(KeyValues *k=keys->GetFirstSubKey();k;k=k->GetNextKey())
        if(*k->GetName() && *k->GetString() && !BaseParseKV(s,m,k->GetName(),k->GetString()))
            Log_Warning(LOG_SND_OPERATORS,"Unknown DistantDSP attribute %s\n",k->GetName());
}
void CSoundOperatorSpatializeSpeakers::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorSpatializeSpeakers::ParseKV(CSosOperatorStack *s, void *m, KeyValues *keys) const
{
    for(KeyValues *k=keys->GetFirstSubKey();k;k=k->GetNextKey())
        if(*k->GetName() && *k->GetString() && !BaseParseKV(s,m,k->GetName(),k->GetString()))
            Log_Warning(LOG_SND_OPERATORS,"Unknown SpatializeSpeakers attribute %s\n",k->GetName());
}
void CSoundOperatorAccumulateSSFloat::Print(void *m,CSosOperatorStack *s,int i,int level) const { PrintBaseParams(m,s,i,level); }
void CSoundOperatorAccumulateSSFloat::ParseKV(CSosOperatorStack *s, void *m, KeyValues *keys) const
{
    for(KeyValues *k=keys->GetFirstSubKey();k;k=k->GetNextKey())
        if(*k->GetName() && *k->GetString() && !BaseParseKV(s,m,k->GetName(),k->GetString()))
            Log_Warning(LOG_SND_OPERATORS,"Unknown AccumulateSSFloat attribute %s\n",k->GetName());
}

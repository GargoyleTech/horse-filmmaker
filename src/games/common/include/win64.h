#ifdef X64_TF_SFM
#include <intrin.h>
#include <cmath>
// Win64 omits the old MMX conversion. Preserve the low two truncated lanes.
inline __m64 _mm_cvttps_pi32(__m128 values) {
    __m64 pair;
    const auto ints = _mm_cvttps_epi32(values);
    std::memcpy(&pair, &ints, sizeof(pair));
    return pair;
}
inline void _mm_empty() {} // SSE2 conversion leaves the x87 state untouched.
#endif

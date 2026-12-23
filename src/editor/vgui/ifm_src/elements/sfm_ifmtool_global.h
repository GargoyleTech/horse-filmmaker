// SFM: the movie maker global g_pMovieMaker lives at stock 0x10f32568, which the relink
// already names _ifm_g_pIFMTool (port viewport.json). Bind the donor name to that symbol.
#ifndef SFM_IFMTOOL_GLOBAL_H
#define SFM_IFMTOOL_GLOBAL_H
class CIFMTool;
extern "C" CIFMTool *ifm_g_pIFMTool;
#define g_pMovieMaker ifm_g_pIFMTool
#endif

#ifndef SFM_IFMTOOL_DOC
#define SFM_IFMTOOL_DOC
// SFM: CIFMTool::GetDocument() (inline) reads the document at +0x344 in the stock layout
// (donor CIFMTool has it at +0x338): e.g. CDmeLinearAttachedPositionInitializer::InitializeParticle 0x232650 +0x2e.
class CMovieDoc;
inline CMovieDoc *SFM_GetDocument() { return *(CMovieDoc **)( (char *)ifm_g_pIFMTool + 0x344 ); }
#endif

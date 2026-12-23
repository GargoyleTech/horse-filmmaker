// retry/c0 round 3: slot-only view of the SFM drawing context (CComicDrawingContext vftable 0xa8c914).
// Used through casts from the lane's CCairoContext parameter type. Everything is soft.
#ifndef C0DC_H
#define C0DC_H
// DECOMP: soft
class CC0DC
{
public:
	virtual void V0() = 0; virtual void V1() = 0; virtual void V2() = 0; virtual void V3() = 0;
	virtual void V4() = 0;
	virtual void SetColorRGBA( int r, int g, int b, int a ) = 0;	// 5
	virtual void V6() = 0; virtual void V7() = 0; virtual void V8() = 0; virtual void V9() = 0;
	virtual void V10() = 0; virtual void V11() = 0; virtual void V12() = 0; virtual void V13() = 0;
	virtual void V14() = 0; virtual void V15() = 0; virtual void V16() = 0;
	virtual void BeginPath() = 0;	// 17
	virtual void V18() = 0; virtual void V19() = 0; virtual void V20() = 0; virtual void V21() = 0;
	virtual void AddRect( float x, float y, float w, float h ) = 0;	// 22
	virtual void V23() = 0; virtual void V24() = 0; virtual void V25() = 0; virtual void V26() = 0;
	virtual void V27() = 0; virtual void V28() = 0; virtual void V29() = 0; virtual void V30() = 0;
	virtual void V31() = 0; virtual void V32() = 0; virtual void V33() = 0; virtual void V34() = 0;
	virtual void Save() = 0;	// 35
	virtual void Restore() = 0;	// 36
	virtual void V37() = 0; virtual void V38() = 0;
	virtual void FillPath() = 0;	// 39
	virtual void V40() = 0; virtual void V41() = 0; virtual void V42() = 0; virtual void V43() = 0;
	virtual void V44() = 0; virtual void V45() = 0;
	virtual void SaveImage( const char *pFileName ) = 0;	// 46
	virtual void V47() = 0; virtual void V48() = 0;
	int Unk_GetWidth_676770();
	int Unk_GetHeight_a2b20();
};
// DECOMP: endsoft
#endif

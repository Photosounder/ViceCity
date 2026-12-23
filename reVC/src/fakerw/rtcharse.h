#pragma once

#ifdef __cplusplus // rouz edit (Claude)
typedef rw::Charset RtCharset;
#else // rouz edit (Claude)
typedef struct RtCharsetFields RtCharset; // librw's rw::Charset data, from rwlayouts.h
#endif // rouz edit (Claude)
//+ rouz edit (Claude)
// C linkage for the RenderWare API, so C files call it through these same declarations
#ifdef __cplusplus
extern "C" {
#endif
//- rouz edit (Claude)
#ifdef __cplusplus // rouz edit (Claude)
typedef rw::Charset::Desc RtCharsetDesc;
#else // rouz edit (Claude)
typedef struct RtCharsetDescFields RtCharsetDesc; // rouz edit (Claude): librw's rw::Charset::Desc data, from rwlayouts.h, debugmenu.c reads it
#endif // rouz edit (Claude)

RwBool       RtCharsetOpen(void);
void         RtCharsetClose(void);
RtCharset   *RtCharsetPrint(RtCharset * charSet, const RwChar * string, RwInt32 x, RwInt32 y);
RtCharset   *RtCharsetPrintBuffered(RtCharset * charSet, const RwChar * string, RwInt32 x, RwInt32 y, RwBool hideSpaces);
RwBool       RtCharsetBufferFlush(void);
RtCharset   *RtCharsetSetColors(RtCharset * charSet, const RwRGBA * foreGround, const RwRGBA * backGround);
RtCharset   *RtCharsetGetDesc(RtCharset * charset, RtCharsetDesc * desc);
RtCharset   *RtCharsetCreate(const RwRGBA * foreGround, const RwRGBA * backGround);
RwBool       RtCharsetDestroy(RtCharset * charSet);

//+ rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

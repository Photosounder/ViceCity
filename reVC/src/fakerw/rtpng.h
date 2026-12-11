#pragma once
//+ rouz edit (Claude)
// C linkage for the RenderWare API, so C files call it through these same declarations
#ifdef __cplusplus
extern "C" {
#endif
//- rouz edit (Claude)

RwImage *RtPNGImageWrite(RwImage * image, const RwChar * imageName);
RwImage *RtPNGImageRead(const RwChar * imageName);

//+ rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

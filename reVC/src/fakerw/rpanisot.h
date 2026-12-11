#pragma once
//+ rouz edit (Claude)
// C linkage for the RenderWare API, so C files call it through these same declarations
#ifdef __cplusplus
extern "C" {
#endif
//- rouz edit (Claude)

RwInt8      RpAnisotGetMaxSupportedMaxAnisotropy(void);
RwTexture    *RpAnisotTextureSetMaxAnisotropy(RwTexture *tex, RwInt8 val);
RwInt8       RpAnisotTextureGetMaxAnisotropy(RwTexture *tex);
RwBool       RpAnisotPluginAttach(void);

//+ rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

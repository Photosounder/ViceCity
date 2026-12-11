//+ rouz edit (Claude)
// RenderWare texture dictionary and stream operations for the texture dictionary store, formerly TxdStore_native.cpp
#include "common.h"
#include "StreamingData.h"
#include "TxdStore_backend.h"

void TxdStore_HostDestroyDictionary(void *dictionary)
{
	RwTexDictionaryDestroy((RwTexDictionary *)dictionary);
}
void *TxdStore_HostGetCurrent(void)
{
	return RwTexDictionaryGetCurrent();
}
void TxdStore_HostSetCurrent(void *dictionary)
{
	RwTexDictionarySetCurrent((RwTexDictionary *)dictionary);
}
void *TxdStore_HostCreateDictionary(void)
{
	return RwTexDictionaryCreate();
}
void TxdStore_HostRemoveStreamingTxd(int slot)
{
	Streaming_RemoveTxd(slot);
}
bool TxdStore_HostFindDictionaryChunk(void *stream)
{
	return RwStreamFindChunk((RwStream *)stream, rwID_TEXDICTIONARY, NULL, NULL) != 0;
}
void TxdStore_HostEnableRasterConversion(bool enabled)
{
	_rwD3D8TexDictionaryEnableRasterFormatConversion(enabled);
}
void *TxdStore_HostOpenFileStream(const char *filename)
{
	return RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, filename);
}
void TxdStore_HostCloseStream(void *stream)
{
	RwStreamClose((RwStream *)stream, NULL);
}
//- rouz edit (Claude)

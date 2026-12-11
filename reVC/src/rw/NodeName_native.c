//+ rouz edit (Claude)
// RenderWare frame plugin registration and stream access for the node names, formerly NodeName_native.cpp
#include "common.h"
#include "NodeName_backend.h"

_Static_assert(MAKECHUNKID(rwVENDORID_ROCKSTAR, 0xFE) == 0x0253F2FE, "Node-name plugin identity");

static RwStream *
NodeNameReadNative(RwStream *stream, RwInt32 length, void *object, RwInt32 offset, RwInt32 size)
{
	return (RwStream *)NodeNameStreamRead(stream, length, object, offset, size);
}
static RwStream *
NodeNameWriteNative(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset, RwInt32 size)
{
	return (RwStream *)NodeNameStreamWrite(stream, length, object, offset, size);
}

int32_t NodeName_HostRegister(int32_t size, uint32_t id)
{
	return RwFrameRegisterPlugin(size, id, NodeNameConstructor, NodeNameDestructor, NodeNameCopy);
}
void NodeName_HostRegisterStream(uint32_t id)
{
	RwFrameRegisterPluginStream(id, NodeNameReadNative, NodeNameWriteNative, NodeNameStreamGetSize);
}
void NodeName_HostRead(void *stream, void *buffer, uint32_t length)
{
	RwStreamRead((RwStream *)stream, buffer, length);
}
void NodeName_HostWrite(void *stream, const void *buffer, uint32_t length)
{
	RwStreamWrite((RwStream *)stream, buffer, length);
}
//- rouz edit (Claude)

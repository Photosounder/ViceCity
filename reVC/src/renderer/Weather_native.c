//+ rouz edit (Claude)
// Formerly Weather.cpp
#include "common.h"
#include "Entity.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "VehicleLogic.h"
#include "Pad.h"
#include "ParticleType.h"
#include "Particle.h"
extern RwTexture *gpRainDropTex; // C linkage, defined in Particle.cpp
#include "Weather_backend.h"
#include "Game.h"
#include "Replay.h"
#include "PlayerInfo.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "Pad.h"
#include "PlayerPed.h"
#include "Particle.h"
#include "RenderBuffer.h"
#include "Stats.h"
#include "Timecycle.h"
#include "Vehicle.h"
#include "World.h"
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
#include "custompipes.h"
#endif
_Static_assert((int)WEATHER_rwRENDERSTATETEXTURERASTER==(int)rwRENDERSTATETEXTURERASTER,"Original native render constant");
_Static_assert((int)WEATHER_rwRENDERSTATEZTESTENABLE==(int)rwRENDERSTATEZTESTENABLE,"Original native render constant");
_Static_assert((int)WEATHER_rwRENDERSTATEZWRITEENABLE==(int)rwRENDERSTATEZWRITEENABLE,"Original native render constant");
_Static_assert((int)WEATHER_rwRENDERSTATESRCBLEND==(int)rwRENDERSTATESRCBLEND,"Original native render constant");
_Static_assert((int)WEATHER_rwRENDERSTATEDESTBLEND==(int)rwRENDERSTATEDESTBLEND,"Original native render constant");
_Static_assert((int)WEATHER_rwRENDERSTATEVERTEXALPHAENABLE==(int)rwRENDERSTATEVERTEXALPHAENABLE,"Original native render constant");
_Static_assert((int)WEATHER_rwRENDERSTATEFOGENABLE==(int)rwRENDERSTATEFOGENABLE,"Original native render constant");
_Static_assert((int)WEATHER_rwRENDERSTATEFOGTYPE==(int)rwRENDERSTATEFOGTYPE,"Original native render constant");
_Static_assert((int)WEATHER_rwFOGTYPELINEAR==(int)rwFOGTYPELINEAR,"Original native render constant");
_Static_assert((int)WEATHER_rwBLENDONE==(int)rwBLENDONE,"Original native render constant");
_Static_assert((int)WEATHER_rwBLENDSRCALPHA==(int)rwBLENDSRCALPHA,"Original native render constant");
_Static_assert((int)WEATHER_rwBLENDINVSRCALPHA==(int)rwBLENDINVSRCALPHA,"Original native render constant");

bool Weather_BackendNoHurricanes(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Stats_NoMoreHurricanes;
}
bool Weather_BackendShockDown(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Pad_GetRightShockJustDown(Pad_GetPad(1));
}
void Weather_BackendShake(int16_t duration,uint8_t frequency)
{
    // Access the original typed native operation without moving its weather decisions
    Pad_StartShake(Pad_GetPad(0),duration,frequency);
}
float Weather_BackendSunZ(void)
{
    // Access the original typed native operation without moving its weather decisions
    return TimeCycle_GetSunDirection()->z;
}
bool Weather_BackendInterior(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Game_IsInInterior();
}
bool Weather_BackendCutscene(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Cutscene_IsRunning(); // rouz edit (ChatGPT)
}
bool Weather_BackendPlayerExists(void)
{
    // Access the original typed native operation without moving its weather decisions
    return FindPlayerPed()!=NULL;
}
bool Weather_BackendPlayerInAir(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Ped_CheckIfInTheAir(PlayerPed_AsPed(FindPlayerPed()));
}
float Weather_BackendPlayerZ(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Entity_GetPlaceable(Ped_AsEntity(PlayerPed_AsPed(FindPlayerPed())))->m_matrix.pz;
}
float Weather_BackendPlayerSpeedX(void)
{
    // Access the original typed native operation without moving its weather decisions
    CVector speed;PlayerInfo_GetPlayerSpeed(&speed);return speed.x;
}
float Weather_BackendPlayerSpeedY(void)
{
    // Access the original typed native operation without moving its weather decisions
    CVector speed;PlayerInfo_GetPlayerSpeed(&speed);return speed.y;
}
CVehicle * Weather_BackendPlayerVehicle(void)
{
    // Access the original typed native operation without moving its weather decisions
    return FindPlayerVehicle();
}
bool Weather_BackendVehicleRoof(CVehicle *car)
{
    // Access the original typed native operation without moving its weather decisions
    return VehicleLogic_CarHasRoof(Vehicle_GetData(car));
}
int16_t Weather_BackendCameraMode(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Camera_GetActiveCamMode();
}
bool Weather_BackendCameraForwardFirstPerson(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Camera_GetLookingForwardFirstPerson();
}
bool Weather_BackendCameraLRBFirstPerson(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Camera_GetLookingLRBFirstPerson();
}
float Weather_BackendScreenWidth(void)
{
    // Access the original typed native operation without moving its weather decisions
    return SCREEN_WIDTH;
}
float Weather_BackendScreenHeight(void)
{
    // Access the original typed native operation without moving its weather decisions
    return SCREEN_HEIGHT;
}
float Weather_BackendCosValue(int32_t angle)
{
    // Access the original typed native operation without moving its weather decisions
    return Particle_GetCosTable()[angle];
}
float Weather_BackendSinValue(int32_t angle)
{
    // Access the original typed native operation without moving its weather decisions
    return Particle_GetSinTable()[angle];
}
float Weather_BackendCameraOrientation(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Camera_GetOrientation();
}
float Weather_BackendCameraSpeed(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Camera_GetCameraAverageSpeed();
}
CEntity * Weather_BackendTarget(void)
{
    // Access the original typed native operation without moving its weather decisions
    return Camera_GetTargetEntity();
}
WeatherVector Weather_BackendEntityPosition(CEntity *entity)
{
    // Access the original typed native operation without moving its weather decisions
    const CVector value = *(const CVector *)&Entity_GetPlaceable(entity)->m_matrix.px;return (WeatherVector){value.x,value.y,value.z};
}
float Weather_BackendGroundZ(float x,float y,float z,bool *found)
{
    // Access the original typed native operation without moving its weather decisions
    return World_FindGroundZFor3DCoord(x,y,z,found);
}
void Weather_BackendRemoveParticles(enum tParticleType type)
{
    // Access the original typed native operation without moving its weather decisions
    Particle_RemovePSystem(type);
}
void Weather_BackendParticleSimple(enum tParticleType type,WeatherVector position,WeatherVector direction)
{
    // Access the original typed native operation without moving its weather decisions
    const CVector pos={position.x,position.y,position.z},dir={direction.x,direction.y,direction.z};
    Particle_AddParticle(type,&pos,&dir,NULL,0.0f,0,0,0,0);
}
void Weather_BackendParticleColor(enum tParticleType type,WeatherVector position,WeatherVector direction,float size,WeatherColor value)
{
    // Access the original typed native operation without moving its weather decisions
    const CRGBA color=RGBA_Make(value.red,value.green,value.blue,value.alpha);
    const CVector pos={position.x,position.y,position.z},dir={direction.x,direction.y,direction.z};
    Particle_AddParticleColour(type,&pos,&dir,NULL,size,&color,0,0,0,0);
}
void Weather_BackendParticleDrop(enum tParticleType type,WeatherVector position,WeatherVector direction,float size,int32_t rotationSpeed,int32_t rotation,int32_t frame,int32_t lifespan)
{
    // Access the original typed native operation without moving its weather decisions
    const CVector pos={position.x,position.y,position.z},dir={direction.x,direction.y,direction.z};
    Particle_AddParticle(type,&pos,&dir,NULL,size,rotationSpeed,rotation,frame,lifespan);
}
bool Weather_BackendVerticalLine(WeatherVector value,float *height)
{
    // Access the original typed native operation without moving its weather decisions
    const CVector position={value.x,value.y,value.z};CColPoint point;CEntity *entity;bool hit=World_ProcessVerticalLineP(&position,-40.0f,&point,&entity,true,false,false,false,true,false,NULL);
    if(hit){
        // Copy only the valid collision height before the C controller decides whether to add splashes
        *height=point.point.z;
    }
    return hit;
}
bool Weather_BackendEnvMap(void)
{
    // Access the original typed native operation without moving its weather decisions
    #if defined(LIBRW) && defined(EXTENDED_PIPELINES)
    return CustomPipes_IsRenderingEnvMap();
#else
    return false;
#endif
}
void * Weather_BackendEnvCamera(void)
{
    // Access the original typed native operation without moving its weather decisions
    #if defined(LIBRW) && defined(EXTENDED_PIPELINES)
    return CustomPipes_GetEnvMapCam();
#else
    return NULL;
#endif
}
void * Weather_BackendCameraFrame(void *camera)
{
    // Access the original typed native operation without moving its weather decisions
    return RwCameraGetFrame((RwCamera*)camera);
}
void * Weather_BackendFrameMatrix(void *frame)
{
    // Access the original typed native operation without moving its weather decisions
    return RwFrameGetMatrix((RwFrame*)frame);
}
void Weather_BackendVertexRGBA(int32_t index,int32_t red,int32_t green,int32_t blue,int32_t alpha)
{
    // Access the original typed native operation without moving its weather decisions
    RwIm3DVertexSetRGBA(&TempBufferRenderVertices[index],red,green,blue,alpha);
}
void Weather_BackendVertexPos(int32_t index,float x,float y,float z)
{
    // Access the original typed native operation without moving its weather decisions
    RwIm3DVertexSetPos(&TempBufferRenderVertices[index],x,y,z);
}
void Weather_BackendVertexU(int32_t index,float u)
{
    // Access the original typed native operation without moving its weather decisions
    RwIm3DVertexSetU(&TempBufferRenderVertices[index],u);
}
void Weather_BackendVertexV(int32_t index,float v)
{
    // Access the original typed native operation without moving its weather decisions
    RwIm3DVertexSetV(&TempBufferRenderVertices[index],v);
}
void Weather_BackendRenderState(int32_t state,uintptr_t value)
{
    // Access the original typed native operation without moving its weather decisions
    RwRenderStateSet(state,(void*)value);
}
void * Weather_BackendRaster(void)
{
    // Access the original typed native operation without moving its weather decisions
    return RwTextureGetRaster(gpRainDropTex);
}
bool Weather_BackendTransform(int32_t vertices)
{
    // Access the original typed native operation without moving its weather decisions
    return RwIm3DTransform(TempBufferRenderVertices,vertices,NULL,1)!=NULL;
}
void Weather_BackendRenderIndexed(int32_t indices)
{
    // Access the original typed native operation without moving its weather decisions
    RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST,TempBufferRenderIndexList,indices);
}
void Weather_BackendEnd(void)
{
    // Access the original typed native operation without moving its weather decisions
    RwIm3DEnd();
}
WeatherVector Weather_BackendCameraPosition(void)
{
    // Access the original typed native operation without moving its weather decisions
    const CVector value=(*(const CVector *)&Camera_GetMatrixPtr()->px);return (WeatherVector){value.x,value.y,value.z};
}
WeatherVector Weather_BackendCameraForward(void)
{
    // Access the original typed native operation without moving its weather decisions
    const CVector value=(*(const CVector *)&Camera_GetMatrixPtr()->fx);return (WeatherVector){value.x,value.y,value.z};
}
WeatherVector Weather_BackendCameraRight(void)
{
    // Access the original typed native operation without moving its weather decisions
    const CVector value=(*(const CVector *)&Camera_GetMatrixPtr()->rx);return (WeatherVector){value.x,value.y,value.z};
}
WeatherVector Weather_BackendCameraUp(void)
{
    // Access the original typed native operation without moving its weather decisions
    const CVector value=(*(const CVector *)&Camera_GetMatrixPtr()->ux);return (WeatherVector){value.x,value.y,value.z};
}
WeatherVector Weather_BackendCameraPrevious(void)
{
    // Access the original typed native operation without moving its weather decisions
    CVector value;Camera_GetRealPreviousCameraPosition(&value);return (WeatherVector){value.x,value.y,value.z};
}
WeatherVector Weather_BackendMatrixPosition(void *matrix)
{
    // Access the original typed native operation without moving its weather decisions
    RwMatrix *value=(RwMatrix*)matrix;return (WeatherVector){value->pos.x,value->pos.y,value->pos.z};
}
WeatherVector Weather_BackendMatrixRight(void *matrix)
{
    // Access the original typed native operation without moving its weather decisions
    RwMatrix *value=(RwMatrix*)matrix;return (WeatherVector){value->right.x,value->right.y,value->right.z};
}
WeatherVector Weather_BackendMatrixUp(void *matrix)
{
    // Access the original typed native operation without moving its weather decisions
    RwMatrix *value=(RwMatrix*)matrix;return (WeatherVector){value->up.x,value->up.y,value->up.z};
}
//- rouz edit (Claude)

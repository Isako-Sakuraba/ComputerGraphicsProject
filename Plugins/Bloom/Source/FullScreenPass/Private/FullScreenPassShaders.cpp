#include "FullScreenPassShaders.h"

IMPLEMENT_GLOBAL_SHADER(FFullScreenPassVS, "/FullScreenPass/Private/FullScreenShader.usf", "MainVS", SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FFullScreenPassBloomPrepassPS, "/FullScreenPass/Private/FullScreenShader.usf", "PS_BloomPrepass", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FFullScreenPassBloomDownsamplePS, "/FullScreenPass/Private/FullScreenShader.usf", "PS_BloomDownsample", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FFullScreenPassBloomUpsamplePS, "/FullScreenPass/Private/FullScreenShader.usf", "PS_BloomUpsample", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FFullScreenPassBloomCombinePS, "/FullScreenPass/Private/FullScreenShader.usf", "PS_BloomCombine", SF_Pixel);

#pragma once
#include "CoreMinimal.h"
#include "ScreenPass.h"
#include "SceneTexturesConfig.h"


class FFullScreenPassVS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FFullScreenPassVS);

	FFullScreenPassVS() = default;
	FFullScreenPassVS(const ShaderMetaType::CompiledShaderInitializerType& Initializer) : FGlobalShader(Initializer) {}
};

class FFullScreenPassBloomPrepassPS : public FGlobalShader
{
	DECLARE_GLOBAL_SHADER(FFullScreenPassBloomPrepassPS);
	SHADER_USE_PARAMETER_STRUCT(FFullScreenPassBloomPrepassPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		RENDER_TARGET_BINDING_SLOTS()
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER(FVector2f, InputInvSize)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)
		SHADER_PARAMETER(float, BloomIntensity)
		SHADER_PARAMETER(float, BloomCurve)
		SHADER_PARAMETER(float, BloomSaturation)
	END_SHADER_PARAMETER_STRUCT()
};

class FFullScreenPassBloomDownsamplePS : public FGlobalShader
{
	DECLARE_GLOBAL_SHADER(FFullScreenPassBloomDownsamplePS);
	SHADER_USE_PARAMETER_STRUCT(FFullScreenPassBloomDownsamplePS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		RENDER_TARGET_BINDING_SLOTS()
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER(FVector2f, InputInvSize)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, InputTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, InputSampler)
	END_SHADER_PARAMETER_STRUCT()
};

class FFullScreenPassBloomUpsamplePS : public FGlobalShader
{
	DECLARE_GLOBAL_SHADER(FFullScreenPassBloomUpsamplePS);
	SHADER_USE_PARAMETER_STRUCT(FFullScreenPassBloomUpsamplePS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		RENDER_TARGET_BINDING_SLOTS()
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER(FVector2f, InputInvSize)
		SHADER_PARAMETER(float, LayerWeight)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, InputTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, InputSampler)
	END_SHADER_PARAMETER_STRUCT()
};

class FFullScreenPassBloomCombinePS : public FGlobalShader
{
	DECLARE_GLOBAL_SHADER(FFullScreenPassBloomCombinePS);
	SHADER_USE_PARAMETER_STRUCT(FFullScreenPassBloomCombinePS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		RENDER_TARGET_BINDING_SLOTS()
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER(FVector2f, InputInvSize)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, BloomTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, BloomSampler)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, BloomAdaptTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, BloomAdaptSampler)
		SHADER_PARAMETER(float, LayerWeightSum)
		SHADER_PARAMETER(float, BloomTonemapCompression)
		SHADER_PARAMETER(float, BloomAdaptStrength)
		SHADER_PARAMETER(float, BloomAdaptExposure)
		SHADER_PARAMETER(uint32, BloomAdaptMode)
		SHADER_PARAMETER(float, DebugTintStrength)
		SHADER_PARAMETER(FVector3f, DebugTintColor)
	END_SHADER_PARAMETER_STRUCT()
};

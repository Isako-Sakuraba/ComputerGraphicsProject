#include "FullScreenPassSceneViewExtension.h"
#include "FullScreenPassLog.h"
#include "FullScreenPassShaders.h"

#include "FXRenderingUtils.h"
#include "PostProcess/PostProcessInputs.h"
#include "DynamicResolutionState.h"
#include "RenderGraphUtils.h"


static TAutoConsoleVariable<int32> CVarEnabled(
	TEXT("r.FSP"),
	1,
	TEXT("Controls Full Screen Pass plugin\n")
	TEXT(" 0: disabled\n")
	TEXT(" 1: enabled (default)"));

static TAutoConsoleVariable<float> CVarBloomIntensity(
	TEXT("r.FSP.BloomIntensity"),
	1.2f,
	TEXT("Bloom intensity multiplier."));

static TAutoConsoleVariable<float> CVarBloomCurve(
	TEXT("r.FSP.BloomCurve"),
	1.5f,
	TEXT("Higher values bias bloom toward brighter pixels."));

static TAutoConsoleVariable<float> CVarBloomSaturation(
	TEXT("r.FSP.BloomSaturation"),
	2.0f,
	TEXT("Bloom color saturation."));

static TAutoConsoleVariable<float> CVarBloomTonemapCompression(
	TEXT("r.FSP.BloomTonemapCompression"),
	4.0f,
	TEXT("Compression factor for bloom tonemap curve."));

static TAutoConsoleVariable<float> CVarBloomAdaptStrength(
	TEXT("r.FSP.BloomAdaptStrength"),
	0.5f,
	TEXT("Bloom scene adaptation sensitivity."));

static TAutoConsoleVariable<float> CVarBloomAdaptExposure(
	TEXT("r.FSP.BloomAdaptExposure"),
	0.0f,
	TEXT("Bloom adaptation exposure bias."));

static TAutoConsoleVariable<int32> CVarBloomAdaptMode(
	TEXT("r.FSP.BloomAdaptMode"),
	0,
	TEXT("0: adapt full scene, 1: adapt bloom only."));

static TAutoConsoleVariable<float> CVarBloomLayerMult1(TEXT("r.FSP.BloomLayerMult1"), 0.05f, TEXT("Bloom layer 1 intensity."));
static TAutoConsoleVariable<float> CVarBloomLayerMult2(TEXT("r.FSP.BloomLayerMult2"), 0.05f, TEXT("Bloom layer 2 intensity."));
static TAutoConsoleVariable<float> CVarBloomLayerMult3(TEXT("r.FSP.BloomLayerMult3"), 0.05f, TEXT("Bloom layer 3 intensity."));
static TAutoConsoleVariable<float> CVarBloomLayerMult4(TEXT("r.FSP.BloomLayerMult4"), 0.10f, TEXT("Bloom layer 4 intensity."));
static TAutoConsoleVariable<float> CVarBloomLayerMult5(TEXT("r.FSP.BloomLayerMult5"), 0.50f, TEXT("Bloom layer 5 intensity."));
static TAutoConsoleVariable<float> CVarBloomLayerMult6(TEXT("r.FSP.BloomLayerMult6"), 0.01f, TEXT("Bloom layer 6 intensity."));
static TAutoConsoleVariable<float> CVarBloomLayerMult7(TEXT("r.FSP.BloomLayerMult7"), 0.01f, TEXT("Bloom layer 7 intensity."));
static TAutoConsoleVariable<float> CVarDebugTint(
	TEXT("r.FSP.DebugTint"),
	0.0f,
	TEXT("Debug tint strength. 0 disables tint, 1 forces strong tint."));

static void ApplyFSPDefaultSettings()
{
	CVarEnabled->Set(1, ECVF_SetByConsole);

	CVarBloomIntensity->Set(6.0f, ECVF_SetByConsole);
	CVarBloomCurve->Set(1.0f, ECVF_SetByConsole);
	CVarBloomSaturation->Set(2.0f, ECVF_SetByConsole);
	CVarBloomTonemapCompression->Set(4.0f, ECVF_SetByConsole);

	CVarBloomLayerMult1->Set(0.10f, ECVF_SetByConsole);
	CVarBloomLayerMult2->Set(0.20f, ECVF_SetByConsole);
	CVarBloomLayerMult3->Set(0.35f, ECVF_SetByConsole);
	CVarBloomLayerMult4->Set(0.60f, ECVF_SetByConsole);
	CVarBloomLayerMult5->Set(1.00f, ECVF_SetByConsole);
	CVarBloomLayerMult6->Set(0.20f, ECVF_SetByConsole);
	CVarBloomLayerMult7->Set(0.10f, ECVF_SetByConsole);

	CVarBloomAdaptStrength->Set(0.5f, ECVF_SetByConsole);
	CVarBloomAdaptExposure->Set(0.0f, ECVF_SetByConsole);
	CVarBloomAdaptMode->Set(0, ECVF_SetByConsole);
	CVarDebugTint->Set(0.0f, ECVF_SetByConsole);

	UE_LOG(FullScreenPass, Log, TEXT("Applied FullScreenPass debug defaults. Use r.FSP.SetDefault"));
}

static void ApplyFSPExtremeSettings()
{
	CVarEnabled->Set(1, ECVF_SetByConsole);

	CVarBloomIntensity->Set(12.0f, ECVF_SetByConsole);
	CVarBloomCurve->Set(0.4f, ECVF_SetByConsole);
	CVarBloomSaturation->Set(3.0f, ECVF_SetByConsole);
	CVarBloomTonemapCompression->Set(3.0f, ECVF_SetByConsole);

	CVarBloomLayerMult1->Set(0.75f, ECVF_SetByConsole);
	CVarBloomLayerMult2->Set(1.00f, ECVF_SetByConsole);
	CVarBloomLayerMult3->Set(1.00f, ECVF_SetByConsole);
	CVarBloomLayerMult4->Set(1.00f, ECVF_SetByConsole);
	CVarBloomLayerMult5->Set(1.00f, ECVF_SetByConsole);
	CVarBloomLayerMult6->Set(1.00f, ECVF_SetByConsole);
	CVarBloomLayerMult7->Set(1.00f, ECVF_SetByConsole);

	CVarBloomAdaptStrength->Set(0.0f, ECVF_SetByConsole);
	CVarBloomAdaptExposure->Set(1.0f, ECVF_SetByConsole);
	CVarBloomAdaptMode->Set(1, ECVF_SetByConsole);

	CVarDebugTint->Set(1.0f, ECVF_SetByConsole);

	UE_LOG(FullScreenPass, Log, TEXT("Applied FullScreenPass EXTREME preset. Use r.FSP.Extreme"));
}

static FAutoConsoleCommand CCmdSetDefault(
	TEXT("r.FSP.SetDefault"),
	TEXT("Apply a high-visibility FullScreenPass bloom preset for validation."),
	FConsoleCommandDelegate::CreateStatic(&ApplyFSPDefaultSettings));

static FAutoConsoleCommand CCmdExtreme(
	TEXT("r.FSP.Extreme"),
	TEXT("Apply an unmistakable bloom+tint preset to validate that the pass is running."),
	FConsoleCommandDelegate::CreateStatic(&ApplyFSPExtremeSettings));


FFullScreenPassSceneViewExtension::FFullScreenPassSceneViewExtension(const FAutoRegister& AutoRegister) :
	FSceneViewExtensionBase(AutoRegister)
{

}

void FFullScreenPassSceneViewExtension::PrePostProcessPass_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessingInputs& Inputs)
{
	if (CVarEnabled->GetInt() == 0)
	{
		return;
	}

	Inputs.Validate();

	const FIntRect PrimaryViewRect = UE::FXRenderingUtils::GetRawViewRectUnsafe(View);

	FScreenPassTexture SceneColor((*Inputs.SceneTextures)->SceneColorTexture, PrimaryViewRect);

	if (!SceneColor.IsValid())
	{
		return;
	}

	const FScreenPassTextureViewport Viewport(SceneColor);

	FRDGTextureDesc SceneColorDesc = SceneColor.Texture->Desc;
	SceneColorDesc.Format = PF_FloatRGBA;
	FLinearColor ClearColor(0., 0., 0., 0.);
	SceneColorDesc.ClearValue = FClearValueBinding(ClearColor);

	auto CreateBloomTexture = [&](const TCHAR* Name, int32 Divisor)
	{
		const int32 Width = FMath::Max(1, SceneColor.ViewRect.Width() / Divisor);
		const int32 Height = FMath::Max(1, SceneColor.ViewRect.Height() / Divisor);
		FRDGTextureDesc Desc = FRDGTextureDesc::Create2D(
			FIntPoint(Width, Height),
			PF_FloatRGBA,
			FClearValueBinding::Black,
			TexCreate_RenderTargetable | TexCreate_ShaderResource);
		return GraphBuilder.CreateTexture(Desc, Name);
	};

	FRDGTexture* BloomSource = CreateBloomTexture(TEXT("FSP.BloomSource"), 2);
	FRDGTexture* Bloom1 = CreateBloomTexture(TEXT("FSP.Bloom1"), 2);
	FRDGTexture* Bloom2 = CreateBloomTexture(TEXT("FSP.Bloom2"), 4);
	FRDGTexture* Bloom3 = CreateBloomTexture(TEXT("FSP.Bloom3"), 8);
	FRDGTexture* Bloom4 = CreateBloomTexture(TEXT("FSP.Bloom4"), 16);
	FRDGTexture* Bloom5 = CreateBloomTexture(TEXT("FSP.Bloom5"), 32);
	FRDGTexture* Bloom6 = CreateBloomTexture(TEXT("FSP.Bloom6"), 64);
	FRDGTexture* Bloom7 = CreateBloomTexture(TEXT("FSP.Bloom7"), 128);

	FRDGTexture* ResultTexture = GraphBuilder.CreateTexture(SceneColorDesc, TEXT("FulllScreenPassResult"));
	FScreenPassRenderTarget ResultRenderTarget(ResultTexture, SceneColor.ViewRect, ERenderTargetLoadAction::EClear);
	
	FGlobalShaderMap* GlobalShaderMap = GetGlobalShaderMap(GMaxRHIFeatureLevel);
	TShaderMapRef<FFullScreenPassVS> ScreenPassVS(GlobalShaderMap);
	TShaderMapRef<FFullScreenPassBloomPrepassPS> BloomPrepassPS(GlobalShaderMap);
	TShaderMapRef<FFullScreenPassBloomDownsamplePS> BloomDownsamplePS(GlobalShaderMap);
	TShaderMapRef<FFullScreenPassBloomUpsamplePS> BloomUpsamplePS(GlobalShaderMap);
	TShaderMapRef<FFullScreenPassBloomCombinePS> BloomCombinePS(GlobalShaderMap);

	auto AddPass = [&](const FScreenPassTextureViewport& PassViewport, auto* Parameters, const TShaderRef<FFullScreenPassVS>& VS, auto PS)
	{
		AddDrawScreenPass(
			GraphBuilder,
			RDG_EVENT_NAME("FSP.BloomPass"),
			View,
			PassViewport,
			PassViewport,
			VS,
			PS,
			Parameters);
	};

	auto MakeViewport = [&](FRDGTexture* Texture)
	{
		return FScreenPassTextureViewport(Texture, FIntRect(0, 0, Texture->Desc.Extent.X, Texture->Desc.Extent.Y));
	};

	auto AddPrepass = [&](FRDGTexture* Target)
	{
		const FScreenPassTextureViewport PassViewport = MakeViewport(Target);
		FFullScreenPassBloomPrepassPS::FParameters* Parameters = GraphBuilder.AllocParameters<FFullScreenPassBloomPrepassPS::FParameters>();
		Parameters->View = View.ViewUniformBuffer;
		Parameters->SceneColorTexture = SceneColor.Texture;
		Parameters->SceneColorSampler = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
		Parameters->BloomIntensity = CVarBloomIntensity->GetFloat();
		Parameters->BloomCurve = CVarBloomCurve->GetFloat();
		Parameters->BloomSaturation = CVarBloomSaturation->GetFloat();
		Parameters->InputInvSize = FVector2f(1.0f / SceneColor.ViewRect.Width(), 1.0f / SceneColor.ViewRect.Height());
		Parameters->RenderTargets[0] = FRenderTargetBinding(Target, ERenderTargetLoadAction::EClear);
		AddPass(PassViewport, Parameters, ScreenPassVS, BloomPrepassPS);
	};

	auto AddDownsample = [&](FRDGTexture* Input, FRDGTexture* Target)
	{
		const FScreenPassTextureViewport PassViewport = MakeViewport(Target);
		FFullScreenPassBloomDownsamplePS::FParameters* Parameters = GraphBuilder.AllocParameters<FFullScreenPassBloomDownsamplePS::FParameters>();
		Parameters->View = View.ViewUniformBuffer;
		Parameters->InputTexture = Input;
		Parameters->InputSampler = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
		Parameters->InputInvSize = FVector2f(1.0f / Input->Desc.Extent.X, 1.0f / Input->Desc.Extent.Y);
		Parameters->RenderTargets[0] = FRenderTargetBinding(Target, ERenderTargetLoadAction::EClear);
		AddPass(PassViewport, Parameters, ScreenPassVS, BloomDownsamplePS);
	};

	auto AddUpsample = [&](FRDGTexture* Input, FRDGTexture* Target, float Layer)
	{
		const FScreenPassTextureViewport PassViewport = MakeViewport(Target);
		FFullScreenPassBloomUpsamplePS::FParameters* Parameters = GraphBuilder.AllocParameters<FFullScreenPassBloomUpsamplePS::FParameters>();
		Parameters->View = View.ViewUniformBuffer;
		Parameters->InputTexture = Input;
		Parameters->InputSampler = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
		Parameters->InputInvSize = FVector2f(1.0f / Input->Desc.Extent.X, 1.0f / Input->Desc.Extent.Y);
		Parameters->LayerWeight = Layer;
		Parameters->RenderTargets[0] = FRenderTargetBinding(Target, ERenderTargetLoadAction::ELoad);
		AddPass(PassViewport, Parameters, ScreenPassVS, BloomUpsamplePS);
	};

	AddPrepass(BloomSource);
	AddDownsample(BloomSource, Bloom1);
	AddDownsample(Bloom1, Bloom2);
	AddDownsample(Bloom2, Bloom3);
	AddDownsample(Bloom3, Bloom4);
	AddDownsample(Bloom4, Bloom5);
	AddDownsample(Bloom5, Bloom6);
	AddDownsample(Bloom6, Bloom7);

	AddUpsample(Bloom7, Bloom6, CVarBloomLayerMult7->GetFloat());
	AddUpsample(Bloom6, Bloom5, CVarBloomLayerMult6->GetFloat());
	AddUpsample(Bloom5, Bloom4, CVarBloomLayerMult5->GetFloat());
	AddUpsample(Bloom4, Bloom3, CVarBloomLayerMult4->GetFloat());
	AddUpsample(Bloom3, Bloom2, CVarBloomLayerMult3->GetFloat());
	AddUpsample(Bloom2, Bloom1, CVarBloomLayerMult2->GetFloat());

	FFullScreenPassBloomCombinePS::FParameters* CombineParameters = GraphBuilder.AllocParameters<FFullScreenPassBloomCombinePS::FParameters>();
	CombineParameters->View = View.ViewUniformBuffer;
	CombineParameters->SceneColorTexture = SceneColor.Texture;
	CombineParameters->SceneColorSampler = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
	CombineParameters->BloomTexture = Bloom1;
	CombineParameters->BloomSampler = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
	CombineParameters->BloomAdaptTexture = Bloom7;
	CombineParameters->BloomAdaptSampler = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
	CombineParameters->InputInvSize = FVector2f(1.0f / Bloom1->Desc.Extent.X, 1.0f / Bloom1->Desc.Extent.Y);
	CombineParameters->LayerWeightSum =
		CVarBloomLayerMult1->GetFloat() +
		CVarBloomLayerMult2->GetFloat() +
		CVarBloomLayerMult3->GetFloat() +
		CVarBloomLayerMult4->GetFloat() +
		CVarBloomLayerMult5->GetFloat() +
		CVarBloomLayerMult6->GetFloat() +
		CVarBloomLayerMult7->GetFloat();
	CombineParameters->BloomTonemapCompression = CVarBloomTonemapCompression->GetFloat();
	CombineParameters->BloomAdaptStrength = CVarBloomAdaptStrength->GetFloat();
	CombineParameters->BloomAdaptExposure = CVarBloomAdaptExposure->GetFloat();
	CombineParameters->BloomAdaptMode = CVarBloomAdaptMode->GetInt() != 0 ? 1u : 0u;
	CombineParameters->DebugTintStrength = CVarDebugTint->GetFloat();
	CombineParameters->DebugTintColor = FVector3f(1.0f, 0.0f, 0.35f);
	CombineParameters->RenderTargets[0] = ResultRenderTarget.GetRenderTargetBinding();

	AddDrawScreenPass(
		GraphBuilder,
		RDG_EVENT_NAME("FSP.BloomCombine"),
		View,
		Viewport,
		Viewport,
		ScreenPassVS,
		BloomCombinePS,
		CombineParameters);

	AddCopyTexturePass(GraphBuilder, ResultTexture, SceneColor.Texture);
}

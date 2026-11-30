#pragma once

#include "Nectarine/Core/Application.h"

#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/Texture.h"
#include "Nectarine/RHI/RootSignature.h"
#include "Nectarine/RHI/PipelineState.h"

#include "Nectarine/Graphics/Camera/Camera.h"
#include "Nectarine/Graphics/Camera/FreeFlightManipulator.h"
#include "Nectarine/Graphics/Camera/OrbitManipulator.h"

#include "Assets/Shaders/SharedWithShaders.h"

#include "World.h"

enum MainPass_RootParameters
{
	MainPass_PerInstance = 0,
	MainPass_PerPass,
	MainPass_PerView,

	NumMainPassRootParameters
};

struct RenderView
{
	Camera Camera;
	Uint2 ViewportDimensions;
	Ref<Buffer> ViewBuffer; ///< GPU buffer that holds data for a view.

	void Resize(uint32_t inWidth, uint32_t inHeight)
	{
		Camera.SetAspect((float)inWidth / inHeight);
		ViewportDimensions = Uint2(inWidth, inHeight);
	}
};

struct PassConstants
{
	uint32_t EnableNormalMaps = 1;
	int32_t VisibilityTerm = 0;
	int BRDF_DIFFUSE = 2;
};

struct Renderable
{
	uint32_t InstanceId;
	const Mesh* Mesh;
	const Material* Material;

	enum class Blending
	{
		Opaque = 0,
		AlphaMask,
		AlphaBlend
	} BlendMode;
};
DECLARE_ENUM_CLASS_OPERATORS(Renderable::Blending)

class NectarineRenderer : public Application
{
public:
	NectarineRenderer();
	~NectarineRenderer();

private:
	void Initialize() override;
	void Shutdown() override;

	void Update() override;
	void Render() override;

	void AfterResize() override;

	void CreateRenderTargets(uint32_t inWidth, uint32_t inHeight);

	void UploadWorldData(CommandContext& inContext);

	/// Convert contents of a RenderView into ViewContents and copy them into a GPU buffer.
	void UploadViewConstants(CommandContext& inContext, RenderView& inView);
	void GetViewConstants(SharedWithShaders::ViewConstants& outConstants, const RenderView& inView);

	RenderView mMainView;
	FreeFlightManipulator* mFreeFlightMan;
	OrbitManipulator* mOrbitMan;

	World mWorld;
	Ref<Buffer> mInstanceBuffer;
	Ref<Buffer> mMeshBuffer;
	Ref<Buffer> mMaterialBuffer;
	Ref<Buffer> mLightBuffer;

	std::vector<Renderable> mRenderables;

	Ref<RootSignature> mRootSignature;
	Ref<PipelineState> mPSOStandard;
	Ref<PipelineState> mPSOMesh;
	Ref<Texture> mRenderTarget;
	Ref<Texture> mDepthBuffer;

	DXGI_FORMAT mRTFormat[1] = { DXGI_FORMAT_R16G16B16A16_FLOAT };

	Ref<RootSignature> mCompositeRS;
	Ref<PipelineState> mPSOComposite;
	Ref<Texture> mCompositeTarget;

	Vector4 mTintColor = Vector4::One;

	PassConstants mPassConstants;

	float mSunAzimuth = 0.0f;
	float mSunElevation = 45.0f;
	float mExposure = 1.69f;
	bool mFastSRGB = false;
	bool mUseMeshShaders = true;
};
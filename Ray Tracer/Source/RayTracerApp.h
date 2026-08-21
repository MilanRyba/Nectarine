#pragma once
#include "Nectarine/Core/Application.h"

#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/Texture.h"
#include "Nectarine/RHI/RootSignature.h"

#include "Nectarine/Graphics/Camera.h"

class RayTracerApp : public Application
{
public:
	RayTracerApp();
	~RayTracerApp();

private:
	void Initialize() override;
	void Shutdown() override;

	void Update() override;
	void Render() override;

	void AfterResize() override;

	void ViewportResized(uint32_t inWidth, uint32_t inHeight);

	PerspectiveCamera mCamera;
	Ref<Texture> mViewportTexture;

	Ref<RootSignature> mRayTracingRS;
	ComPtr<ID3D12PipelineState> mRayTracingPSO;
	Ref<Texture> mRayTracingTarget;

	Ref<Buffer> mSphereBuffer;
	Ref<Buffer> mMaterialBuffer;

	Ref<RootSignature> mAccumulationRS;
	ComPtr<ID3D12PipelineState> mAccumulationPSO;
	Ref<Texture> mAccumulationTarget[2];

	uint32_t mFrameIndex = 0;
	Vector3 mSphereColor = Vector3(1, 0, 0);
	float mFOV = 45.0f;
};
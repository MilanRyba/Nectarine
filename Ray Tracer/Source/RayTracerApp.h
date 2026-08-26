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

	void ResetAccumulation() { mFrameIndex = 1; }

	void MakeScreenshot(Texture* inSource);

	PerspectiveCamera mCamera;
	Ref<Texture> mViewportTexture;

	Ref<RootSignature> mRayTracingRS;
	ComPtr<ID3D12PipelineState> mRayTracingPSO;
	Ref<Texture> mRayTracingTarget;

	Ref<Buffer> mSphereBuffer;
	Ref<Buffer> mMaterialBuffer;

	Ref<RootSignature> mAccumulationRS;
	ComPtr<ID3D12PipelineState> mAccumulationPSO;
	Ref<Texture> mAccumulationTarget;

	uint32_t mFrameIndex = 1;
	bool mAccumulate = false;
	uint32_t mNumBounces = 50;
	uint32_t mNumSamples = 1; // Number of random samples for each pixel

	// struct RenderSettings
	// {
	// 	int Width = 1280;
	// 	int Height = 720;
	// 	int NumBounces = 50;
	// 	int NumSamples = 1;
	// 	int NumFrames = 1;
	// 	std::string FileOutput = "Image.png";
	// } mRenderSettings;
	// 
	// bool mRendering = false;

	bool mMakeScreenshot = false;

	struct EnvironmentSettings
	{
		bool Enabled = true;
		Vector3 HorizonColor = Vector3::One;
		Vector3 ZenithColor = Vector3(0.5f, 0.7f, 1.0f);
		Vector3 GroundColor = Vector3(0.65f);
	} mEnvironment;
};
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

	void ResetAccumulation() { mNumAccumulatedFrames = 0; }

	void MakeScreenshot(Texture* inSource, const wchar_t* inFileName);

	PerspectiveCamera mCamera;

	/// Scene buffers
	Ref<Buffer> mSphereBuffer;
	Ref<Buffer> mQuadBuffer;
	Ref<Buffer> mMaterialBuffer;

	Ref<Texture> mRTOutputTexture;     ///< Contains the averaged results from ray tracing
	Ref<Texture> mViewportTexture;     ///< Texture that gets shown in the viewport

	Ref<RootSignature> mUniversalRS;   ///< Root signature with a single constant buffer
	ComPtr<ID3D12PipelineState> mRayTracingPSO;
	ComPtr<ID3D12PipelineState> mCompositePSO;

	uint32_t mNumAccumulatedFrames = 1;


	const DXGI_FORMAT cRTFormat = DXGI_FORMAT_R32G32B32A32_FLOAT;

	bool mAccumulate = true;
	uint32_t mNumBounces = 50;

	bool mMakeScreenshot = false;

	struct EnvironmentSettings
	{
		bool Enabled = true;
		Vector3 HorizonColor = Vector3::One;
		Vector3 ZenithColor = Vector3(0.5f, 0.7f, 1.0f);
		Vector3 GroundColor = Vector3(0.65f);
	} mEnvironment;
};
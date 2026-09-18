#pragma once

#include "Nectarine/Core/Application.h"
#include "Nectarine/Core/Delegates.h"

#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/Texture.h"
#include "Nectarine/RHI/RootSignature.h"

#include "Nectarine/Graphics/Camera/Camera.h"
#include "Nectarine/Graphics/Camera/FreeFlightManipulator.h"
#include "Nectarine/Graphics/Camera/OrbitManipulator.h"
#include "Nectarine/Graphics/PrimitiveGenerator.h"

#include "Assets/Shaders/SharedWithShaders.h"

enum MainPass_RootParameters
{
	MainPass_ObjectCBV = 0,
	MainPass_PassCBV,

	NumMainPassRootParameters
};

struct ObjectConstants
{
	Matrix World = Matrix::Identity;
};

struct PassConstants
{
	Matrix ViewProj = Matrix::Identity;
	Vector3 CameraPosition = Vector3::Zero;
	uint32_t GridTexureSRV;
	Vector3 AmbientLight = Vector3::Zero;
	uint32_t NumLights = 0;

	// For now, lights will be part of Pass Constants
	static const uint32_t cMaxNumLights = 16;
	SharedWithShaders::Light Lights[cMaxNumLights];
};

struct RenderItem
{
	// Any per-object constants
	ObjectConstants ObjectCB;

	// Data to correctly draw a submesh stored in MeshGeometry
	SubmeshGeometry Submesh;
};

class ViewportPanel
{
public:
	void Initialize(Device* inDevice);
	void DrawUI();

	Texture* GetViewportTexture() const { return mViewportTexture; }
	FloatRect GetViewport() const { return mViewport; }

	MulticastDelegate<uint32_t, uint32_t> OnResized;
	MulticastDelegate<> OnHovered;

private:
	Device* mDevice;
	Ref<Texture> mViewportTexture;
	FloatRect mViewport;
};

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

	void CreateShapeGeometry();
	void CreateRenderItems();

	void ViewportResized(uint32_t inWidth, uint32_t inHeight);

	Camera* mCamera;
	FreeFlightManipulator* mFreeFlightMan;
	OrbitManipulator* mOrbitMan;

	Ref<Texture> mTexture;
	Ref<Texture> mViewportTexture;     ///< Texture that gets shown in the viewport

	// Vertex and index buffer containing mesh geometries
	Ref<Buffer> mVertexBuffer;
	Ref<Buffer> mIndexBuffer;

	// Map of submeshes contained in the GPU buffers
	std::unordered_map<std::string, SubmeshGeometry> mSubmeshes;

	// Container with all render items
	std::vector<std::unique_ptr<RenderItem>> mAllRenderItems;

	// Render items sorted by PSO
	std::vector<RenderItem*> mOpaqueRenderItems;
	std::vector<RenderItem*> mTransparentRenderItems;

	Ref<RootSignature> mRootSignature;
	ComPtr<ID3D12PipelineState> mPSOSolid;
	ComPtr<ID3D12PipelineState> mPSOWireframe;
	Ref<Texture> mRenderTarget;
	Ref<Texture> mDepthBuffer;

	Ref<RootSignature> mCompositeRS;
	ComPtr<ID3D12PipelineState> mCompositePSO;
	Ref<Texture> mCompositeTarget;

	Vector4 mTintColor = Vector4::One;

	// Use solid or wireframe rendering
	int mWireframe = 0;

	ComPtr<ID3DBlob> mVSByteCode;
	ComPtr<ID3DBlob> mPSByteCode;

	PassConstants mPassConstants;

	float mSunAzimuth = 0.0f;
	float mSunElevation = 45.0f;
	bool mFastSRGB = false;

	ViewportPanel mViewportPanel;
};
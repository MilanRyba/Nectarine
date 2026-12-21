#pragma once

#include "Nectarine/Core/Core.h"
#include "Nectarine/Graphics/Camera/Camera.h"
#include "Nectarine/RHI/TempBufferAllocator.h"
#include "Nectarine/RHI/Context.h"

#include "Mesh/Mesh.h"

#include "Assets/Shaders/SharedWithShaders.h"

struct ResourceBinding
{
	static constexpr uint32_t PerInstance = 0;
	static constexpr uint32_t PerPass = 1;
	static constexpr uint32_t PerView = 2;
	static constexpr uint32_t PerFrame = 3;
};

struct FrameContext
{
	TempBuffer FrameConstants;

	void BindFrameConstants(CommandContext& inContext) const
	{
		inContext.SetRootCBV(ResourceBinding::PerFrame, FrameConstants.GPUAddress);
	}
};

struct RenderView
{
	Camera Camera;
	Uint2 ViewportDimensions;
	TempBuffer ViewBuffer; ///< GPU buffer that holds data for a view.

	void Resize(uint32_t inWidth, uint32_t inHeight)
	{
		Camera.SetAspect((float)inWidth / inHeight);
		ViewportDimensions = Uint2(inWidth, inHeight);
	}

	void AllocateViewConstants(CommandContext& inContext)
	{
		ViewBuffer = inContext.AllocateConstantBuffer(sizeof(SharedWithShaders::ViewConstants));

		SharedWithShaders::ViewConstants& data = ViewBuffer.As<SharedWithShaders::ViewConstants>();
		data.WorldToView = Camera.GetViewMatrix();
		data.ViewToWorld = Camera.GetWorldMatrix();
		data.ViewToClip = Camera.GetProjectionMatrix();
		data.ClipToView = Camera.GetProjectionMatrix().Invert();
		data.WorldToClip = Camera.GetViewProjectionMatrix();
		data.ClipToWorld = Camera.GetViewProjectionMatrix().Invert();

		data.CameraPosition = Camera.GetPosition();
		data.ViewDimensions = Vector2(ViewportDimensions);
		data.ViewDimensionsInv = 1.0f / data.ViewDimensions;

		data.NearPlane = Camera.GetNear();
		data.FarPlane = Camera.GetFar();
	}

	void BindViewConstants(CommandContext& inContext) const
	{
		inContext.SetRootCBV(ResourceBinding::PerView, ViewBuffer.GPUAddress);
	}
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

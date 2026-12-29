#pragma once

#include "Nectarine/Core/Span.h"

#include "ShaderCompiler.h"
#include "GraphicsObject.h"

struct PipelineStateSettings
{
	PipelineStateSettings();

	void SetName(const char* inName);

	void SetRootSignature(ID3D12RootSignature* inRootSignature);
	void SetRenderTargetFormats(std::span<DXGI_FORMAT> inRTFormats, DXGI_FORMAT inDSFormat, uint32_t inNumMsaaSamples = 1);
	void SetDepthOnlyTarget(DXGI_FORMAT inDSFormat, uint32_t inNumMsaaSamples = 1);

	/// Enable or disable depth testing.
	void SetDepthEnabled(bool inEnable);

	/// Enable or disable writing into the depth buffer.
	void SetDepthWrite(bool inEnable);

	/// Set the comparison function used for depth testing.
	void SetDepthTest(D3D12_COMPARISON_FUNC inFunc);

	void SetFillMode(D3D12_FILL_MODE inFillMode);
	void SetCullMode(D3D12_CULL_MODE inCullMode);

	void SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY_TYPE inTopologyType);

	struct ShaderSettings
	{
		std::string Path;
		std::string EntryPoint;
		std::vector<ShaderDefine> Defines;
	};

	void SetVertexShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines = {});
	void SetPixelShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines = {});
	void SetComputeShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines = {});
	void SetMeshShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines = {});
	void SetAmplificationShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines = {});

private:
	friend class PipelineState;

#pragma warning (push)
#pragma warning (disable : 4324)
	template<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE SubObjectType, typename T>
	struct alignas(void*) StreamSubObject
	{
		StreamSubObject() = default;
		StreamSubObject(const T& inRHS)
			: mType(SubObjectType), mValue(inRHS)
		{}
		
		operator T& () { return mValue; }

	private:
		D3D12_PIPELINE_STATE_SUBOBJECT_TYPE mType = SubObjectType;
		T mValue = {};
	};
#pragma warning (pop)

	struct PipelineStateStream
	{
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE, ID3D12RootSignature*> RootSignature;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS, D3D12_SHADER_BYTECODE> VS;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS, D3D12_SHADER_BYTECODE> PS;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CS, D3D12_SHADER_BYTECODE> CS;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS, D3D12_SHADER_BYTECODE> AS;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS, D3D12_SHADER_BYTECODE> MS;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS, D3D12_RT_FORMAT_ARRAY> RTFormats;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL_FORMAT, DXGI_FORMAT> DSFormat;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER, CD3DX12_RASTERIZER_DESC> Rasterizer;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL1, D3D12_DEPTH_STENCIL_DESC1> DepthStencil;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND, CD3DX12_BLEND_DESC> Blend;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY, D3D12_PRIMITIVE_TOPOLOGY_TYPE> PrimitiveTopology;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT, D3D12_INPUT_LAYOUT_DESC> InputLayout;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_MASK, UINT> SampleMask;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC, DXGI_SAMPLE_DESC> SampleDesc;
		StreamSubObject<D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_FLAGS, D3D12_PIPELINE_STATE_FLAGS> Flags;
	} mStream;

	std::string mName;
	std::array<ShaderSettings, (int)EShaderType::NumShaderTypes> mShaderSettings;
};

class PipelineState : public GraphicsObject
{
public:
	PipelineState(Device* inDevice, const PipelineStateSettings& inSettings);

	ID3D12PipelineState* Get() const { return mPSO.Get(); }

private:
	ComPtr<ID3D12PipelineState> mPSO;
	PipelineStateSettings mSettings;

	// TODO: Once we have shader manager this will change
	std::array<ComPtr<ID3DBlob>, (int)EShaderType::NumShaderTypes> mShaders = {};
};

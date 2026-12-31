#include "Pch.h"
#include "PipelineState.h"
#include "Device.h"

PipelineStateSettings::PipelineStateSettings()
{
	mStream.Rasterizer = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	mStream.Blend = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	mStream.DepthStencil = CD3DX12_DEPTH_STENCIL_DESC1(D3D12_DEFAULT);
	mStream.SampleDesc = DXGI_SAMPLE_DESC{ .Count = 1, .Quality = 0 };
	mStream.SampleMask = UINT_MAX;
	mStream.PrimitiveTopology = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	mStream.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
}

void PipelineStateSettings::SetName(const char* inName)
{
	mName = inName;
}

void PipelineStateSettings::SetRootSignature(ID3D12RootSignature* inRootSignature)
{
	mStream.RootSignature = inRootSignature;
}

void PipelineStateSettings::SetRenderTargetFormats(std::span<DXGI_FORMAT> inRTFormats, DXGI_FORMAT inDSFormat, uint32_t inNumMsaaSamples)
{
	D3D12_RT_FORMAT_ARRAY& rt_formats = mStream.RTFormats;
	memset(rt_formats.RTFormats, 0, ARRAYSIZE(rt_formats.RTFormats) * sizeof(DXGI_FORMAT));
	for (size_t i = 0; i < inRTFormats.size(); i++)
		rt_formats.RTFormats[i] = inRTFormats[i];

	rt_formats.NumRenderTargets = (uint32_t)inRTFormats.size();

	mStream.DSFormat = inDSFormat;

	DXGI_SAMPLE_DESC& sample_desc = mStream.SampleDesc;
	sample_desc.Count = inNumMsaaSamples;
	sample_desc.Quality = 0;

	D3D12_RASTERIZER_DESC& rasterizer = mStream.Rasterizer;
	rasterizer.MultisampleEnable = inNumMsaaSamples > 1;
}

void PipelineStateSettings::SetDepthOnlyTarget(DXGI_FORMAT inDSFormat, uint32_t inNumMsaaSamples)
{
	SetRenderTargetFormats({}, inDSFormat, inNumMsaaSamples);
}

void PipelineStateSettings::SetDepthEnabled(bool inEnable)
{
	D3D12_DEPTH_STENCIL_DESC1& depth_stencil_desc = mStream.DepthStencil;
	depth_stencil_desc.DepthEnable = inEnable;
}

void PipelineStateSettings::SetDepthWrite(bool inEnable)
{
	D3D12_DEPTH_STENCIL_DESC1& depth_stencil_desc = mStream.DepthStencil;
	depth_stencil_desc.DepthWriteMask = inEnable ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
}

void PipelineStateSettings::SetDepthTest(D3D12_COMPARISON_FUNC inFunc)
{
	D3D12_DEPTH_STENCIL_DESC1& depth_stencil_desc = mStream.DepthStencil;
	depth_stencil_desc.DepthFunc = inFunc;
}

void PipelineStateSettings::SetFillMode(D3D12_FILL_MODE inFillMode)
{
	D3D12_RASTERIZER_DESC& rasterizer = mStream.Rasterizer;
	rasterizer.FillMode = inFillMode;
}

void PipelineStateSettings::SetCullMode(D3D12_CULL_MODE inCullMode)
{
	D3D12_RASTERIZER_DESC& rasterizer = mStream.Rasterizer;
	rasterizer.CullMode = inCullMode;
}

void PipelineStateSettings::SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY_TYPE inTopologyType)
{
	mStream.PrimitiveTopology = inTopologyType;
}

void PipelineStateSettings::SetVertexShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines)
{
	mShaderSettings[(int)EShaderType::Vertex] = { inShaderPath, inEntryPoint, inDefines.ToVector() };
}

void PipelineStateSettings::SetPixelShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines)
{
	mShaderSettings[(int)EShaderType::Pixel] = { inShaderPath, inEntryPoint, inDefines.ToVector() };
}

void PipelineStateSettings::SetComputeShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines)
{
	mShaderSettings[(int)EShaderType::Compute] = { inShaderPath, inEntryPoint, inDefines.ToVector() };
}

void PipelineStateSettings::SetMeshShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines)
{
	mShaderSettings[(int)EShaderType::Mesh] = { inShaderPath, inEntryPoint, inDefines.ToVector() };
}

void PipelineStateSettings::SetAmplificationShader(const char* inShaderPath, const char* inEntryPoint, Span<ShaderDefine> inDefines)
{
	mShaderSettings[(int)EShaderType::Amplification] = { inShaderPath, inEntryPoint, inDefines.ToVector() };
}

PipelineState::PipelineState(Device* inDevice, const PipelineStateSettings& inSettings)
	: GraphicsObject(inDevice), mSettings(inSettings)
{
	for (uint32_t i = 0; i < (int)EShaderType::NumShaderTypes; i++)
	{
		const auto& shader_settings = mSettings.mShaderSettings[i];
		if (shader_settings.Path.empty())
			continue;

		// TODO: Have a 'shader manager' and check if the same shader was already compiled and cached
		mShaders[i] = inDevice->CompileShader(shader_settings.Path.c_str(), shader_settings.EntryPoint.c_str(), (EShaderType)i, shader_settings.Defines);
		D3D12_SHADER_BYTECODE byte_code = { reinterpret_cast<uint8_t*>(mShaders[i]->GetBufferPointer()), mShaders[i]->GetBufferSize() };
		switch ((EShaderType)i)
		{
		case EShaderType::Vertex:        mSettings.mStream.VS = byte_code; break;
		case EShaderType::Pixel:         mSettings.mStream.PS = byte_code; break;
		case EShaderType::Mesh:          mSettings.mStream.MS = byte_code; break;
		case EShaderType::Amplification: mSettings.mStream.AS = byte_code; break;
		case EShaderType::Compute:       mSettings.mStream.CS = byte_code; break;
		case EShaderType::NumShaderTypes:
		default:
			NCR_UNREACHABLE_POINT;
			break;
		}
	}

	D3D12_PIPELINE_STATE_STREAM_DESC stream_desc;
	stream_desc.pPipelineStateSubobjectStream = &mSettings.mStream;
	stream_desc.SizeInBytes = sizeof(mSettings.mStream);

	NCR_VERIFY_HR(inDevice->GetDevice()->CreatePipelineState(&stream_desc, IID_PPV_ARGS(&mPSO)));
	NCR_VERIFY_HR(mPSO->SetName(TO_WSTRING(mSettings.mName.c_str())));
}

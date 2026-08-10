#include "Pch.h"
#include "ShaderCompiler.h"

#include "Nectarine/Core/FileSystem.h"

#include "dxcapi.h"

static ComPtr<IDxcUtils> sDxcUtils;
static ComPtr<IDxcCompiler3> sDxcCompiler;
static ComPtr<IDxcLibrary> sDxcLibrary;
static ComPtr<IDxcValidator2> sDxcValidator;
static ComPtr<IDxcIncludeHandler> sDxcDefaultIncludeHandler;

ShaderCompiler::ShaderCompiler()
{
    NCR_DX12(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&sDxcUtils)));
    NCR_DX12(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&sDxcCompiler)));
    NCR_DX12(DxcCreateInstance(CLSID_DxcLibrary, IID_PPV_ARGS(&sDxcLibrary)));
    NCR_DX12(DxcCreateInstance(CLSID_DxcValidator, IID_PPV_ARGS(&sDxcValidator)));
    NCR_DX12(sDxcUtils->CreateDefaultIncludeHandler(&sDxcDefaultIncludeHandler));
}

void* ShaderCompiler::CompileFromFile(const char* inShaderPath, const char* inEntryPoint, EShaderType inType)
{
    NCR_ASSERT(FileExists(inShaderPath), "Shader file does not exist!");

    ComPtr<IDxcBlobEncoding> source_code;
    NCR_DX12(sDxcLibrary->CreateBlobFromFile(TO_WSTRING(inShaderPath), nullptr, &source_code));

    DxcBuffer source;

    // Fill out arguments
    std::vector<LPWSTR> arguments;

    ComPtr<IDxcResult> compile_result;
    NCR_DX12(sDxcCompiler->Compile(&source, arguments.data(), (uint32_t)arguments.size(), 
        sDxcDefaultIncludeHandler.Get(), IID_PPV_ARGS(&compile_result)));

    return nullptr;
}

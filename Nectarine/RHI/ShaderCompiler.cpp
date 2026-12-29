#include "Pch.h"
#include "ShaderCompiler.h"

#include "Nectarine/Core/FileSystem.h"
#include "Nectarine/Core/Span.h"

#include "dxcapi.h"

static ComPtr<IDxcUtils> sDxcUtils;
static ComPtr<IDxcCompiler3> sDxcCompiler;
static ComPtr<IDxcLibrary> sDxcLibrary;
static ComPtr<IDxcValidator2> sDxcValidator;
static ComPtr<IDxcIncludeHandler> sDxcDefaultIncludeHandler;

class CompileArgumentsHelper
{
public:
    void AddArgument(const char* inArgument, const char* inValue = nullptr)
    {
        mArguments.push_back(TO_WSTRING(inArgument));
        if (inValue)
            mArguments.push_back(TO_WSTRING(inValue));
    }

    void AddArgument(const wchar_t* inArgument, const wchar_t* inValue = nullptr)
    {
        mArguments.push_back(inArgument);
        if (inValue)
            mArguments.push_back(inValue);
    }

    void AddDefine(const char* inDefine, const char* inValue = nullptr)
    {
        // Defines are in a format -D MY_DEFINE=1

        // This checks the case that inDefine is already formatted with the equal sign as one string
        if (strstr(inDefine, "=") != nullptr)
            AddArgument("-D", inDefine);
        else
            AddArgument("-D", std::format("{}={}", inDefine, inValue ? inValue : "1").c_str());
    }

    const wchar_t** GetArguments()
    {
        mRawArguments.reserve(mArguments.size());
        for (const std::wstring& arg : mArguments)
            mRawArguments.push_back(arg.c_str());

        return mRawArguments.data();
    }

    size_t GetNumArguments() const
    {
        return mArguments.size();
    }

private:
    std::vector<std::wstring> mArguments;
    std::vector<const wchar_t*> mRawArguments;
};

static const char* GetShaderTarget(EShaderType inType)
{
    switch (inType)
    {
    case EShaderType::Vertex: return "vs";
    case EShaderType::Pixel: return "ps";
    case EShaderType::Mesh: return "ms";
    case EShaderType::Amplification: "as";
    case EShaderType::Compute: return "cs";
    default: NCR_UNREACHABLE_POINT;
    }
    return "";
}

ShaderCompiler::ShaderCompiler(uint8_t inShaderModelMajor, uint8_t inShaderModelMinor)
    : mShaderModelMajor(inShaderModelMajor), mShaderModelMinor(inShaderModelMinor)
{
    NCR_VERIFY_HR(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&sDxcUtils)));
    NCR_VERIFY_HR(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&sDxcCompiler)));
    NCR_VERIFY_HR(DxcCreateInstance(CLSID_DxcLibrary, IID_PPV_ARGS(&sDxcLibrary)));
    NCR_VERIFY_HR(DxcCreateInstance(CLSID_DxcValidator, IID_PPV_ARGS(&sDxcValidator)));
    NCR_VERIFY_HR(sDxcUtils->CreateDefaultIncludeHandler(&sDxcDefaultIncludeHandler));
}

ComPtr<ID3DBlob> ShaderCompiler::CompileFromFile(const char* inShaderPath, const char* inEntryPoint, EShaderType inType, 
    Span<ShaderDefine> inDefines /* ={} */)
{
    NCR_ASSERT_MSG(Path::FileExists(inShaderPath), "Shader file does not exist!");

    ComPtr<IDxcBlobEncoding> source_code;
    NCR_VERIFY_HR(sDxcLibrary->CreateBlobFromFile(TO_WSTRING(inShaderPath), nullptr, &source_code));

    DxcBuffer source_buffer;
    source_buffer.Ptr = source_code->GetBufferPointer();
    source_buffer.Size = source_code->GetBufferSize();
    source_buffer.Encoding = DXC_CP_ACP;

    std::string target = std::format("{}_{}_{}", GetShaderTarget(inType), mShaderModelMajor, mShaderModelMinor);

    CompileArgumentsHelper arguments;
    arguments.AddArgument("-E", inEntryPoint); // -E for the entry point (eg. 'PSMain')
    arguments.AddArgument("-T", target.c_str()); // -T for the target profile (eg. 'ps_6_6')
    arguments.AddArgument(DXC_ARG_WARNINGS_ARE_ERRORS);
    arguments.AddArgument(DXC_ARG_OPTIMIZATION_LEVEL3);
    arguments.AddArgument(DXC_ARG_PACK_MATRIX_COLUMN_MAJOR);
    arguments.AddArgument(DXC_ARG_ALL_RESOURCES_BOUND);

    // arguments.AddArgument(DXC_ARG_SKIP_OPTIMIZATIONS); // Disable optimizations (Maybe add an option to turn this on)

#ifdef NCR_DEBUG
    arguments.AddArgument(DXC_ARG_DEBUG); // Enable debugging information
    arguments.AddArgument("-Qembed_debug");
#endif

    // Include directories are relative to the current working directory
    arguments.AddArgument("-I", "Assets/Shaders");
    arguments.AddArgument("-I", "Assets");
    arguments.AddArgument("-I", "../");

    for (const ShaderDefine& define : inDefines)
        arguments.AddDefine(define.Value.c_str());

    ComPtr<IDxcResult> compile_result;
    NCR_VERIFY_HR(sDxcCompiler->Compile(&source_buffer, arguments.GetArguments(), (uint32_t)arguments.GetNumArguments(),
        sDxcDefaultIncludeHandler.Get(), IID_PPV_ARGS(&compile_result)));

    ComPtr<IDxcBlobUtf8> errors;
    if (SUCCEEDED(compile_result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&errors), nullptr)))
    {
        if (errors && errors->GetStringLength())
        {
            // TODO:
            // For now, when shader compilation fails we stop the application
            // Later when introduce shader hot-reloading during runtime, we'll forward the error message, 
            // show a message box and allow the user to retry the compilation.
            NCR_ASSERT_MSG(false, "Shader compilation failed ({})\n{}", inShaderPath, (char*)errors->GetStringPointer());
        }
    }

    HRESULT compile_status;
    NCR_VERIFY_HR(compile_result->GetStatus(&compile_status));
    NCR_VERIFY_HR(compile_status);

    ComPtr<ID3DBlob> shader_obj;
    NCR_VERIFY_HR(compile_result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shader_obj), nullptr));

    return shader_obj;
}

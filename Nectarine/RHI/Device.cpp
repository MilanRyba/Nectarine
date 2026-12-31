#include "Pch.h"
#include "Device.h"
#include "Context.h"
#include "Buffer.h"
#include "Texture.h"
#include "Nectarine/Core/Window.h"
#include "DX12Helper.h"

#include "DirectXTex.h"

#include <Nectarine/Core/Profiler.h>
#include <Nectarine/Core/FileSystem.h>

Device::Device(Window* inWindow)
    : mDeferredReleaseQueue(this)
{
#if defined(_DEBUG)
    // Enable the D3D12 debug layer
    ComPtr<ID3D12Debug> debug_controller;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug_controller))))
        debug_controller->EnableDebugLayer();
#endif

    // Create DXGI Factory
    NCR_VERIFY_HR(CreateDXGIFactory1(IID_PPV_ARGS(&mDXGIFactory)));

    // Find adapter
    ComPtr<IDXGIAdapter1> adapter;
    HRESULT result = E_FAIL;

    ComPtr<IDXGIFactory6> factory6;
    if (SUCCEEDED(mDXGIFactory->QueryInterface(IID_PPV_ARGS(&factory6))))
    {
        for (uint32_t adapter_idx = 0;
            factory6->EnumAdapterByGpuPreference(adapter_idx, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter)) != DXGI_ERROR_NOT_FOUND;
            adapter_idx++)
        {
            DXGI_ADAPTER_DESC1 desc;
            NCR_VERIFY_HR(adapter->GetDesc1(&desc));

            // We don't want software adapters
            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
                continue;

            // Check to see wether the adapter supports Direct3D 12
            result = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&mDevice));
            if (SUCCEEDED(result))
                break;
        }
    }
    else
    {
        for (uint32_t adapter_idx = 0; mDXGIFactory->EnumAdapters1(adapter_idx, &adapter) != DXGI_ERROR_NOT_FOUND; adapter_idx++)
        {
            DXGI_ADAPTER_DESC1 desc;
            NCR_VERIFY_HR(adapter->GetDesc1(&desc));

            // We don't want software adapters
            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
                continue;

            // Check to see wether the adapter supports Direct3D 12
            result = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&mDevice));
            if (SUCCEEDED(result))
                break;
        }
    }

    // Check if we managed to obtain a device
    NCR_VERIFY_HR(result);

    mGraphicsCapabilities.Initialize(this);

    // ComPtr<ID3D12InfoQueue> pInfoQueue;
    // if (SUCCEEDED(mDevice->QueryInterface(IID_PPV_ARGS(pInfoQueue.GetAddressOf()))))
    // {
    //     NCR_VERIFY_HR(pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, true));
    //     NCR_VERIFY_HR(pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true));
    //     NCR_VERIFY_HR(pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, true));
    //     NCR_WARNING("D3D Validation Break on Severity Enabled");
    // 
    //     D3D12_MESSAGE_ID ignoreIDs[] = {
    //         D3D12_MESSAGE_ID_CLEARRENDERTARGETVIEW_MISMATCHINGCLEARVALUE,
    //         D3D12_MESSAGE_ID_CLEARDEPTHSTENCILVIEW_MISMATCHINGCLEARVALUE,
    //     };
    // 
    //     D3D12_INFO_QUEUE_FILTER filter{};
    //     filter.DenyList.NumIDs = ARRAYSIZE(ignoreIDs);
    //     filter.DenyList.pIDList = ignoreIDs;
    //     pInfoQueue->AddStorageFilterEntries(&filter);
    // }

    mGraphicsQueue = new CommandQueue(mDevice.Get(), D3D12_COMMAND_LIST_TYPE_DIRECT);
    mComputeQueue = new CommandQueue(mDevice.Get(), D3D12_COMMAND_LIST_TYPE_COMPUTE);
    mUploadQueue = new CommandQueue(mDevice.Get(), D3D12_COMMAND_LIST_TYPE_COPY);

    mResourceHeap = new ShaderVisibleDescriptorHeap(this, 2048, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    mSwapChain = new SwapChain(this, cFrameCount, inWindow->GetWindowHandle());

    mTempBufferManager = new TempBufferManager(this, 128 * 1024);
    mUploadRingBuffer = new UploadRingBuffer(this, 64 * 1024 * 1024);

    mFrameFence = new Fence(mDevice.Get(), "Frame Fence");

    uint8_t major, minor;
    mGraphicsCapabilities.GetShaderModel(major, minor);
    mShaderCompiler = std::make_unique<ShaderCompiler>(major, minor);

    CreateCommandSignatures();
}

Device::~Device()
{
    mShuttingDown = true;
}

void Device::BeginFrame()
{
    mUploadRingBuffer->WaitForAllUploads();
}

void Device::EndFrame()
{
    NCR_PROFILE_CPU_SCOPE("End Frame");

    mSwapChain->Present();
    SyncFrame();

    sFrameIndexUnbound++;
}

void Device::WaitForGPU()
{
    SyncFrame();

    // Wait until all the work for the most recent frame is finished
    mFrameFence->CPUWait(mFrameFence->GetLastSignaledFenceValue());

    mGraphicsQueue->WaitForIdle();
    mComputeQueue->WaitForIdle();
    mUploadQueue->WaitForIdle();
}

void Device::OnWindowResized(uint32_t inWidth, uint32_t inHeight)
{
    mSwapChain->Resize(inWidth, inHeight);
}

CommandContext* Device::AllocateCommandContext(D3D12_COMMAND_LIST_TYPE inType)
{
    uint32_t type_idx = ConvertCommandListTypeToIndex(inType);
    CommandContext* context = nullptr;
    {
        std::scoped_lock<std::mutex> lock(mContextAllocationMutex);
        if (mContextFreeList[type_idx].empty())
        {
            ComPtr<ID3D12CommandList> list;
            NCR_VERIFY_HR(mDevice->CreateCommandList1(0, inType, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&list)));
            std::string name = std::format("Pooled {} Command List {}", DX12::CommandListTypeToString(inType), mContextPool[type_idx].size());
            NCR_VERIFY_HR(list->SetName(TO_WSTRING(name.c_str())));
            context = mContextPool[type_idx].emplace_back(new CommandContext(this, list, inType, mTempBufferManager));
        }
        else
        {
            // Retreive the first available context from the pool
            context = mContextFreeList[type_idx].front();
            mContextFreeList[type_idx].pop();
        }
    }
    context->Reset();
    return context;
}

void Device::FreeCommandContext(CommandContext* inContext)
{
    std::scoped_lock<std::mutex> lock(mContextAllocationMutex);
    uint32_t type_idx = ConvertCommandListTypeToIndex(inContext->GetContextType());
    mContextFreeList[type_idx].push(inContext);
}

ComPtr<ID3D12CommandAllocator> Device::AllocateCommandAllocator(D3D12_COMMAND_LIST_TYPE inType)
{
    auto CreateAllocator = [this, inType]()
        {
            ComPtr<ID3D12CommandAllocator> allocator;
            NCR_VERIFY_HR(mDevice->CreateCommandAllocator(inType, IID_PPV_ARGS(&allocator)));
            // NCR_VERIFY_HR(allocator->SetName(std::format(L"Pooled Allocator {} - {}", 0, DX12::CommandListTypeToString(inType)).c_str()));
            return allocator;
        };

    uint32_t type_idx = ConvertCommandListTypeToIndex(inType);
    ComPtr<ID3D12CommandAllocator> allocator = mCommandAllocatorPool[type_idx].Allocate(CreateAllocator);

    // Re-use the memory that is associated with the command allocator
    NCR_VERIFY_HR(allocator->Reset());

    return allocator;
}

void Device::FreeCommandAllocator(ComPtr<ID3D12CommandAllocator>& inAllocator, D3D12_COMMAND_LIST_TYPE inType, const SyncPoint& inSyncPoint)
{
    uint32_t type_idx = ConvertCommandListTypeToIndex(inType);
    mCommandAllocatorPool[type_idx].Free(std::move(inAllocator), inSyncPoint);
}

Ref<Texture> Device::CreateTexture(const TextureSettings& inSettings, const char* inName, std::span<D3D12_SUBRESOURCE_DATA> inInitData)
{
    NCR_ASSERT(EnumHasAllFlags(inSettings.Flags, ETextureFlags::RenderTarget | ETextureFlags::DepthStencil) == false);

    D3D12_RESOURCE_DESC desc = DX12::GetResourceDesc(inSettings);
    D3D12_HEAP_TYPE heap_type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_STATES initial_state = D3D12_RESOURCE_STATE_COMMON;

    // When a resource is not
    // - D3D12_RESOURCE_DIMENSION_BUFFER
    // - and neither D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET nor D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL
    // then pOptimizedClearValue must be NULL.
    D3D12_CLEAR_VALUE* clear_ptr = nullptr;
    D3D12_CLEAR_VALUE clear_value = {};
    clear_value.Format = inSettings.Format;

    DXGI_FORMAT srv_format = inSettings.Format;

    if (EnumHasAllFlags(inSettings.Flags, ETextureFlags::RenderTarget))
    {
        initial_state = D3D12_RESOURCE_STATE_RENDER_TARGET;

        NCR_ASSERT(inSettings.ClearValue.Type == TextureClearValue::EClearValueType::Color);
        memcpy(clear_value.Color, &inSettings.ClearValue.Color, sizeof(Color));
        clear_ptr = &clear_value;
    }

    if (EnumHasAllFlags(inSettings.Flags, ETextureFlags::DepthStencil))
    {
        initial_state = D3D12_RESOURCE_STATE_DEPTH_WRITE;

        NCR_ASSERT(inSettings.ClearValue.Type == TextureClearValue::EClearValueType::DepthStencil);
        clear_value.DepthStencil.Depth = inSettings.ClearValue.DepthStencil.Depth;
        clear_value.DepthStencil.Stencil = inSettings.ClearValue.DepthStencil.Stencil;
        clear_ptr = &clear_value;

        if (EnumHasAllFlags(inSettings.Flags, ETextureFlags::ShaderResource))
            srv_format = DXGI_FORMAT_R32_FLOAT; // TEMPORARY
    }

    ID3D12ResourceX* resource;
    D3D12_HEAP_PROPERTIES heap_props = CD3DX12_HEAP_PROPERTIES(heap_type);
    NCR_VERIFY_HR(mDevice->CreateCommittedResource(&heap_props, D3D12_HEAP_FLAG_NONE, &desc, initial_state, clear_ptr, IID_PPV_ARGS(&resource)));
    NCR_VERIFY_HR(resource->SetName(TO_WSTRING(inName)));

    Texture* texture = new Texture(this, resource, inSettings);

    if (inInitData.size() > 0)
    {
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT* layouts = 
            (D3D12_PLACED_SUBRESOURCE_FOOTPRINT*)_alloca(sizeof(D3D12_PLACED_SUBRESOURCE_FOOTPRINT) * inInitData.size());
        uint32_t* num_rows = (uint32_t*)_alloca(sizeof(uint32_t) * inInitData.size());
        uint64_t* row_sizes = (uint64_t*)_alloca(sizeof(uint64_t) * inInitData.size());

        uint64_t total_mem_size = 0;
        mDevice->GetCopyableFootprints(&desc, 0, (uint32_t)inInitData.size(), 0, layouts, num_rows, row_sizes, &total_mem_size);

        RingBufferAllocation allocation = mUploadRingBuffer->Allocate(total_mem_size);

        for (uint32_t subresource = 0; subresource < inInitData.size(); subresource++)
        {
            const D3D12_SUBRESOURCE_DATA& src_data = inInitData[subresource];
            D3D12_PLACED_SUBRESOURCE_FOOTPRINT& dst_layout = layouts[subresource];

            D3D12_MEMCPY_DEST memcpy_dst = {
                .pData = (uint8_t*)allocation.MappedMemory + dst_layout.Offset,
                .RowPitch = dst_layout.Footprint.RowPitch,
                .SlicePitch = (uint64_t)dst_layout.Footprint.RowPitch * num_rows[subresource]
            };

            for (uint32_t z = 0; z < dst_layout.Footprint.Depth; z++)
            {
                uint8_t* dst_base = (uint8_t*)memcpy_dst.pData + memcpy_dst.SlicePitch * z;
                const uint8_t* src_base = (uint8_t*)src_data.pData + src_data.SlicePitch * z;
                for (uint32_t y = 0; y < num_rows[subresource]; y++)
                {
                    memcpy(dst_base + memcpy_dst.RowPitch * y, src_base + src_data.RowPitch * y, row_sizes[subresource]);
                }
            }

            D3D12_TEXTURE_COPY_LOCATION dst;
            dst.pResource = resource;
            dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            dst.SubresourceIndex = subresource;
            D3D12_TEXTURE_COPY_LOCATION src;
            src.pResource = allocation.Resource->GetResource();
            src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            src.PlacedFootprint = dst_layout;
            src.PlacedFootprint.Offset += allocation.ResourceOffset;
            allocation.Context->GetCommandList()->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        }

        mUploadRingBuffer->SubmitUpload(allocation);
    }

    CreateTextureViews(texture, srv_format);

    texture->SetResourceState(initial_state);

    return texture;
}

Ref<Texture> Device::CreateTextureFromFile(const char* inFileName, const char* inName, bool inSRGB)
{
    if (!Path::FileExists(inFileName))
    {
        NCR_WARNING("Texture file '{}' does not exist.", inFileName);
        return nullptr;
    }

    // TODO: Check that the texture is not already loaded.
    // This is more of a asset manager thing and I don't know if it fits into Nectarine

    DirectX::ScratchImage image;
    
    std::string_view extension = Path::GetExtension(inFileName);
    std::wstring file = TO_WSTRING(inFileName);
    if (extension == "dds")
    {
        NCR_VERIFY_HR(DirectX::LoadFromDDSFile(file.c_str(), DirectX::DDS_FLAGS_NONE, nullptr, image));
    }
    else if (extension == "tga")
    {
        NCR_VERIFY_HR(DirectX::LoadFromTGAFile(file.c_str(), nullptr, image));
        // TODO: Apparently you can generate mip maps
    }
    else
    {
        NCR_VERIFY_HR(DirectX::LoadFromWICFile(file.c_str(), DirectX::WIC_FLAGS_IGNORE_SRGB, nullptr, image));
        // TODO: Apparently you can generate mip maps
    }

    const DirectX::TexMetadata& meta_data = image.GetMetadata();
    DXGI_FORMAT format = meta_data.format;
    if (inSRGB)
        format = DirectX::MakeSRGB(format);

    TextureSettings settings = {};
    settings.Width = meta_data.width;
    settings.Height = meta_data.height;
    settings.Depth = meta_data.depth;
    settings.ArraySize = meta_data.arraySize;
    settings.Format = format;
    settings.NumMips = meta_data.mipLevels;
    settings.Flags = ETextureFlags::ShaderResource;
    settings.Type = meta_data.IsCubemap() ? ETextureType::TextureCube : ETextureType::Texture2D;
    if (meta_data.IsVolumemap())
        settings.Type = ETextureType::Texture3D;

    std::vector<D3D12_SUBRESOURCE_DATA> subresources(image.GetImageCount());
    const DirectX::Image* pImages = image.GetImages();
    for (int i = 0; i < image.GetImageCount(); ++i)
    {
        auto& subresource = subresources[i];
        subresource.RowPitch = pImages[i].rowPitch;
        subresource.SlicePitch = pImages[i].slicePitch;
        subresource.pData = pImages[i].pixels;
    }

    return CreateTexture(settings, inName, subresources);
}

Ref<Texture> Device::CreateTextureForSwapChain(ID3D12ResourceX* inResource, uint32_t inIndex)
{
    D3D12_RESOURCE_DESC desc = inResource->GetDesc();
    TextureSettings settings = {};
    settings.Width = desc.Width;
    settings.Height = desc.Height;
    settings.Format = desc.Format;
    settings.NumMips = desc.MipLevels;
    settings.SampleCount = desc.SampleDesc.Count;
    settings.Flags = ETextureFlags::RenderTarget | ETextureFlags::ShaderResource;
    settings.Type = ETextureType::Texture2D;
    settings.ClearValue = TextureClearValue(Color(DirectX::Colors::Black));
    Texture* texture = new Texture(this, inResource, settings);
    texture->GetResource()->SetName(TO_WSTRING(std::format("Back Buffer {}", inIndex).c_str()));

    // texture->mSRV = CreateSRV(texture, TextureSRVSettings(0, 1));
    CreateTextureViews(texture, texture->GetFormat());

    // DescriptorAllocation rtv = mRtvHeap->Allocate();
    // mDevice->CreateRenderTargetView(texture->GetResource(), nullptr, rtv.CPUHandle);
    // texture->mRTV = rtv.CPUHandle;

    texture->SetResourceState(D3D12_RESOURCE_STATE_PRESENT);

    return texture;
}

Ref<Buffer> Device::CreateBuffer(const BufferSettings& inSettings, const char* inName, const void* inInitData)
{
    // Determine all the flags and descriptions
    D3D12_RESOURCE_DESC desc = DX12::GetResourceDesc(inSettings);
    D3D12_HEAP_TYPE heap_type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_STATES initial_state = D3D12_RESOURCE_STATE_COMMON;

    if (EnumHasAllFlags(inSettings.Flags, EBufferFlags::Upload))
    {
        heap_type = D3D12_HEAP_TYPE_UPLOAD;
        // MSDN says:
        // Resources in this heap must be created with D3D12_RESOURCE_STATE_GENERIC_READ and cannot be changed away from this.
        initial_state = D3D12_RESOURCE_STATE_GENERIC_READ;
    }
    if (EnumHasAllFlags(inSettings.Flags, EBufferFlags::Readback))
    {
        NCR_ASSERT(initial_state == D3D12_RESOURCE_STATE_COMMON);
        initial_state = D3D12_RESOURCE_STATE_COPY_DEST;
        heap_type = D3D12_HEAP_TYPE_READBACK;
    }

    // Create resource
    ID3D12ResourceX* resource;
    D3D12_HEAP_PROPERTIES heap_props = CD3DX12_HEAP_PROPERTIES(heap_type);
    NCR_VERIFY_HR(mDevice->CreateCommittedResource(&heap_props, D3D12_HEAP_FLAG_NONE, &desc, initial_state, nullptr, IID_PPV_ARGS(&resource)));
    NCR_VERIFY_HR(resource->SetName(TO_WSTRING(inName)));

    Buffer* buffer = new Buffer(this, resource, inSettings);

    if (EnumHasAnyFlags(inSettings.Flags, EBufferFlags::Upload | EBufferFlags::Readback))
    {
        NCR_VERIFY_HR(resource->Map(0, nullptr, reinterpret_cast<void**>(&buffer->mMappedData)));
    }

    if (inInitData)
    {
        if (EnumHasAllFlags(inSettings.Flags, EBufferFlags::Upload))
        {
            memcpy(buffer->GetMappedData(), inInitData, inSettings.Size);
        }
        else
        {
            // Upload through upload queue
            RingBufferAllocation allocation = mUploadRingBuffer->Allocate(inSettings.Size);
            memcpy(allocation.MappedMemory, inInitData, inSettings.Size);
            allocation.Context->CopyBuffer(buffer, 0, allocation.Resource, allocation.ResourceOffset, inSettings.Size);
            mUploadRingBuffer->SubmitUpload(allocation);
        }
    }

    CreateBufferViews(buffer);

    buffer->SetResourceState(initial_state);

    return buffer;
}

void Device::CreateTextureViews(Texture* inTexture, DXGI_FORMAT inSRVFormat)
{
    const TextureSettings& Settings = inTexture->GetSettings();

    const bool HasSRV = EnumHasAllFlags(Settings.Flags, ETextureFlags::ShaderResource);
    const bool HasUAV = EnumHasAllFlags(Settings.Flags, ETextureFlags::UnorderedAccess);

    if (HasSRV)
    {
        D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};

        desc.Format = inSRVFormat;
        desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

        switch (Settings.Type)
        {
        case ETextureType::Texture1D:
            if (Settings.ArraySize > 1)
            {
                desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE1DARRAY;
                desc.Texture1DArray.MostDetailedMip = 0;
                desc.Texture1DArray.MipLevels = Settings.NumMips;
                desc.Texture1DArray.FirstArraySlice = 0;
                desc.Texture1DArray.ArraySize = Settings.ArraySize;
            }
            else
            {
                desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE1D;
                desc.Texture1D.MostDetailedMip = 0;
                desc.Texture1D.MipLevels = Settings.NumMips;
            }
            break;

        case ETextureType::Texture2D:
            if (Settings.SampleCount > 1)
            {
                if (Settings.ArraySize > 1)
                {
                    desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMSARRAY;
                    desc.Texture2DMSArray.FirstArraySlice = 0;
                    desc.Texture2DMSArray.ArraySize = Settings.ArraySize;
                }
                else
                {
                    desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
                }
            }
            else if (Settings.ArraySize > 1)
            {
                desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
                desc.Texture2DArray.MostDetailedMip = 0;
                desc.Texture2DArray.MipLevels = Settings.NumMips;
                desc.Texture2DArray.FirstArraySlice = 0;
                desc.Texture2DArray.ArraySize = Settings.ArraySize;
            }
            else
            {
                desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
                desc.Texture2D.MostDetailedMip = 0;
                desc.Texture2D.MipLevels = Settings.NumMips;
            }
            break;

        case ETextureType::Texture3D:
            desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE3D;
            desc.Texture3D.MostDetailedMip = 0;
            desc.Texture3D.MipLevels = Settings.NumMips;
            break;

        case ETextureType::TextureCube:
            if (Settings.ArraySize > 1)
            {
                desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
                desc.TextureCubeArray.MostDetailedMip = 0;
                desc.TextureCubeArray.MipLevels = Settings.NumMips;
                desc.TextureCubeArray.First2DArrayFace = 0;
                desc.TextureCubeArray.NumCubes = Settings.ArraySize;
            }
            else
            {
                desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
                desc.TextureCube.MostDetailedMip = 0;
                desc.TextureCube.MipLevels = Settings.NumMips;
            }
            break;
        }

        Descriptor descriptor = mResourceHeap->Allocate();
        mDevice->CreateShaderResourceView(inTexture->GetResource(), &desc, descriptor.CPUOnlyHandle);
        mDevice->CopyDescriptorsSimple(1, descriptor.CPUHandle, descriptor.CPUOnlyHandle, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        inTexture->mSRV = ResourceView(descriptor);
    }

    if (HasUAV)
    {
        NCR_ASSERT_MSG(Settings.SampleCount == 1, "Multisampled textures cannot have UAVs.");

        D3D12_UNORDERED_ACCESS_VIEW_DESC desc = {};
        desc.Format = Settings.Format;

        switch (Settings.Type)
        {
        case ETextureType::Texture1D:
            if (Settings.ArraySize > 1)
            {
                desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE1DARRAY;
                desc.Texture1DArray.MipSlice = 0;
                desc.Texture1DArray.FirstArraySlice = 0;
                desc.Texture1DArray.ArraySize = Settings.ArraySize;
            }
            else
            {
                desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE1D;
                desc.Texture1D.MipSlice = 0;
            }
            break;

        case ETextureType::Texture2D:
            if (Settings.ArraySize > 1)
            {
                desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
                desc.Texture2DArray.MipSlice = 0;
                desc.Texture2DArray.FirstArraySlice = 0;
                desc.Texture2DArray.ArraySize = Settings.ArraySize;
            }
            else
            {
                desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
                desc.Texture2D.MipSlice = 0;
            }
            break;

        case ETextureType::Texture3D:
            desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE3D;
            desc.Texture3D.MipSlice = 0;
            desc.Texture3D.FirstWSlice = 0;
            desc.Texture3D.WSize = Settings.Depth;
            break;

        case ETextureType::TextureCube:
            // UAVs do not support TEXTURECUBE dimensions.
            // Use a 2D array UAV instead.
            desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
            desc.Texture2DArray.MipSlice = 0;
            desc.Texture2DArray.FirstArraySlice = 0;
            desc.Texture2DArray.ArraySize = Settings.ArraySize * 6;
            break;
        }

        Descriptor descriptor = mResourceHeap->Allocate();
        mDevice->CreateUnorderedAccessView(inTexture->GetResource(), nullptr, &desc, descriptor.CPUOnlyHandle);
        mDevice->CopyDescriptorsSimple(1, descriptor.CPUHandle, descriptor.CPUOnlyHandle, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        inTexture->mUAV = ResourceView(descriptor);
    }
}

void Device::CreateBufferViews(Buffer* inBuffer)
{
    NCR_ASSERT(inBuffer);

    const BufferSettings& settings = inBuffer->GetSettings();
    const bool IsRaw = EnumHasAllFlags(settings.Flags, EBufferFlags::Raw);

    const bool HasSRV = EnumHasAllFlags(settings.Flags, EBufferFlags::ShaderResource);
    const bool HasUAV = EnumHasAllFlags(settings.Flags, EBufferFlags::UnorderedAccess);

    // For buffers, there are three important view types:
    // - Structured buffer : DXGI_FORMAT_UNKNOWN, with StructureByteStride.
    // - Raw buffer        : DXGI_FORMAT_R32_TYPELESS, with D3D12_BUFFER_SRV_FLAG_RAW / D3D12_BUFFER_UAV_FLAG_RAW.
    // - Typed buffer      : Uses the specified DXGI_FORMAT, with StructureByteStride = 0.

    if (HasSRV)
    {
        D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};
    
        desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        desc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;

        desc.Format = IsRaw ? DXGI_FORMAT_R32_TYPELESS : settings.Format;
    
        desc.Buffer.FirstElement = 0;
        desc.Buffer.NumElements = IsRaw ? static_cast<uint32_t>(settings.Size / 4) : settings.NumElements();
        desc.Buffer.StructureByteStride = IsRaw || settings.Format != DXGI_FORMAT_UNKNOWN ? 0 : settings.ElementSize;
        desc.Buffer.Flags = IsRaw ? D3D12_BUFFER_SRV_FLAG_RAW : D3D12_BUFFER_SRV_FLAG_NONE;

        Descriptor descriptor = mResourceHeap->Allocate();
        mDevice->CreateShaderResourceView(inBuffer->GetResource(), &desc, descriptor.CPUOnlyHandle);
        mDevice->CopyDescriptorsSimple(1, descriptor.CPUHandle, descriptor.CPUOnlyHandle, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        inBuffer->mSRV = ResourceView(descriptor);
    }

    if (HasUAV)
    {
        D3D12_UNORDERED_ACCESS_VIEW_DESC desc = {};
        desc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
        desc.Format = IsRaw ? DXGI_FORMAT_R32_TYPELESS : settings.Format;

        desc.Buffer.FirstElement = 0;
        desc.Buffer.NumElements = IsRaw ? static_cast<uint32_t>(settings.Size / 4) : settings.NumElements();
        desc.Buffer.StructureByteStride = IsRaw || settings.Format != DXGI_FORMAT_UNKNOWN ? 0 : settings.ElementSize;
        desc.Buffer.CounterOffsetInBytes = 0;
        desc.Buffer.Flags = IsRaw ? D3D12_BUFFER_UAV_FLAG_RAW : D3D12_BUFFER_UAV_FLAG_NONE;

        Descriptor descriptor = mResourceHeap->Allocate();
        mDevice->CreateUnorderedAccessView(inBuffer->GetResource(), nullptr, &desc, descriptor.CPUOnlyHandle);
        mDevice->CopyDescriptorsSimple(1, descriptor.CPUHandle, descriptor.CPUOnlyHandle, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        inBuffer->mUAV = ResourceView(descriptor);
    }
}

void Device::FreeResourceDescriptor(ResourceView& inResourceView)
{
    if (inResourceView.IsValid())
        mResourceHeap->Free(inResourceView);
}

Descriptor Device::GetResourceDescriptor(ResourceView inResourceView)
{
    NCR_ASSERT(inResourceView.IsValid());
    return mResourceHeap->DescriptorFromResourceView(inResourceView);
}

ComPtr<ID3DBlob> Device::CompileShader(const char* inFileName, const char* inEntryPoint, EShaderType inType, Span<ShaderDefine> inDefines)
{
    return mShaderCompiler->CompileFromFile(inFileName, inEntryPoint, inType, inDefines);
}

SyncPoint Device::SubmitContextWork(CommandContext* inContext)
{
    switch (inContext->GetContextType())
    {
    case D3D12_COMMAND_LIST_TYPE_DIRECT:
        return mGraphicsQueue->ExecuteCommandList(inContext);
    case D3D12_COMMAND_LIST_TYPE_COMPUTE:
        return mComputeQueue->ExecuteCommandList(inContext);
    case D3D12_COMMAND_LIST_TYPE_COPY:
        NCR_UNREACHABLE_POINT;
        break;
    default:
        NCR_UNREACHABLE_POINT;
        break;
    }

    return SyncPoint();
}

void Device::DeferRelease(ID3D12Object* inObject)
{
    // The device is being destroyed so just release any remaining resources immediately
    if (mShuttingDown)
    {
        inObject->Release();
        return;
    }

    mDeferredReleaseQueue.EnqueueObject(inObject, mFrameFence);
}

void Device::SyncFrame()
{
    mDeferredReleaseQueue.CollectGarbage();

    // Signal on the graphics queue
    uint64_t fence_value = mFrameFence->Signal(mGraphicsQueue);

    // Store the fence value for this frame
    mFrameFenceValues[mFrameIndex] = fence_value;

    // Update the frame index
    mFrameIndex = (mFrameIndex + 1) % cFrameCount;

    // If the next frame is not finished yet, wait until it is ready
    mFrameFence->CPUWait(mFrameFenceValues[mFrameIndex]);
}

void Device::CreateCommandSignatures()
{
    D3D12_INDIRECT_ARGUMENT_DESC argumentDesc = {};
    argumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;

    D3D12_COMMAND_SIGNATURE_DESC desc = {};
    desc.ByteStride = sizeof(D3D12_DISPATCH_ARGUMENTS);
    desc.NumArgumentDescs = 1;
    desc.pArgumentDescs = &argumentDesc;

    ID3D12CommandSignature* signature;
    NCR_VERIFY_HR(mDevice->CreateCommandSignature(&desc, nullptr, IID_PPV_ARGS(&signature)));
    mDispatchCommandSignature = new CommandSignature(this, signature);
}

uint32_t Device::ConvertCommandListTypeToIndex(D3D12_COMMAND_LIST_TYPE inType)
{
    switch (inType)
    {
    case D3D12_COMMAND_LIST_TYPE_DIRECT: return 0;
    case D3D12_COMMAND_LIST_TYPE_COMPUTE: return 1;
    case D3D12_COMMAND_LIST_TYPE_COPY: return 2;
    default:
        NCR_UNREACHABLE_POINT;
        break;
    }
    return 0;
}

Device::DeferredReleaseQueue::DeferredReleaseQueue(Device* inDevice)
    : GraphicsObject(inDevice)
{
}

Device::DeferredReleaseQueue::~DeferredReleaseQueue()
{
    GetDevice()->WaitForGPU();
    CollectGarbage();
    NCR_ASSERT(mReleaseQueue.empty());
}

void Device::DeferredReleaseQueue::EnqueueObject(ID3D12Object* inObject, Fence* inFence)
{
    std::unique_lock<std::mutex> lock(mReleaseMutex);

    ObjectForDeferredRelease obj;
    obj.Object = inObject;
    obj.Sync = SyncPoint(inFence, inFence->GetNextFenceValue());
    mReleaseQueue.push(obj);
}

void Device::DeferredReleaseQueue::CollectGarbage()
{
    std::unique_lock<std::mutex> lock(mReleaseMutex);

    while (!mReleaseQueue.empty())
    {
        const ObjectForDeferredRelease& obj = mReleaseQueue.front();
        if (!obj.Sync.IsComplete())
            break;

        NCR_VERIFY(obj.Object->Release() == 0);

        mReleaseQueue.pop();
    }
}

void GraphicsCapabilities::Initialize(Device* inDevice)
{
    NCR_VERIFY_HR(mFeatureSupport.Init(inDevice->GetDevice()));
    NCR_ASSERT_MSG(mFeatureSupport.HighestShaderModel() >= D3D_SHADER_MODEL_6_6, 
        "Device does not support SM 6.6 which is required for dynamic resources.");
    NCR_ASSERT_MSG(mFeatureSupport.ResourceBindingTier() >= D3D12_RESOURCE_BINDING_TIER_3, 
        "Device does not support Resource Binding Tier 3 or higher.");
}

void GraphicsCapabilities::GetShaderModel(uint8_t& outMajor, uint8_t& outMinor) const
{
    D3D_SHADER_MODEL shader_model = mFeatureSupport.HighestShaderModel();
    outMajor = (uint8_t)(shader_model >> 4);
    outMinor = (uint8_t)(shader_model & 0xF);
}

#ifndef __BINDLESS_HLSLI__
#define __BINDLESS_HLSLI__

struct DescriptorHandle
{
    uint Index;
    uint GetIndex() { return Index; }
    bool IsValid() { return Index != 0xffffffff; }
};

template<typename ResourceType>
struct TypedDescriptorHandle : DescriptorHandle
{
    ResourceType Get()
    {
        ResourceType resource = ResourceDescriptorHeap[NonUniformResourceIndex(GetIndex())];
        return resource;
    }
};

//====================================================
// Typed/Structured buffers (Buffer/StructuredBuffer)
//====================================================

template<typename ResourceType, typename StorageType>
struct BufferHandleT : TypedDescriptorHandle<ResourceType>
{
    using TypedDescriptorHandle<ResourceType>::Get;
    
    StorageType Load(uint inIdx)
    {
        return Get().Load(inIdx);
    }
    
    StorageType operator [] (uint inIdx)
    {
        return Get()[inIdx];
    }
};

template<typename StorageType> struct TypedBufferHandle : BufferHandleT<Buffer<StorageType>, StorageType> {};
template<typename StorageType> struct StructuredBufferHandle : BufferHandleT<StructuredBuffer<StorageType>, StorageType> {};

//=================================
// Raw buffers (ByteAddressBuffer)
//=================================

template<typename ResourceType>
struct RawBufferT : TypedDescriptorHandle<ResourceType>
{
    using TypedDescriptorHandle<ResourceType>::Get;
    
    template<typename T>
    T Load(uint inByteOffset)
    {
        return Get().template Load<T>(inByteOffset);
    }
    
    template<typename T>
    T LoadObject(uint inElementIdx, uint inStartByteOffset)
    {
        return Load<T>(inStartByteOffset + inElementIdx * sizeof(T));
    }
};

struct RawBufferHandle : RawBufferT<ByteAddressBuffer>
{
    using RawBufferT<ByteAddressBuffer>::Get;
};

// template<typename StorageType>
// struct Texture2DHandle : TypedDescriptorHandle<Texture2D<StorageType> >
// {
//     using TypedDescriptorHandle<Texture2D<StorageType> >::Get;
// };

template<typename ResourceType, typename StorageType>
struct TextureHandle : TypedDescriptorHandle<ResourceType>
{
    using TypedDescriptorHandle<ResourceType>::Get;
};

template<typename StorageType> struct Texture2DHandle : TextureHandle<Texture2D<StorageType>, StorageType> {};

#endif // __BINDLESS_HLSLI__

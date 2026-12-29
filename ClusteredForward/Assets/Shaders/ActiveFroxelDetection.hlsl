#include "Common.hlsli"

#define NUM_THREADS 8

struct PassConstants
{
    uint DepthBufferSRV;
    uint FroxelizerBufferSRV;
};
ConstantBuffer<PassConstants> cPass : register(b0);

[numthreads(NUM_THREADS, NUM_THREADS, 1)]
void CSMain(ComputeShaderInput In)
{
    
}

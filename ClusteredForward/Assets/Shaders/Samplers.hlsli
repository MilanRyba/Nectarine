#ifndef __SAMPLERS_HLSLI__
#define __SAMPLERS_HLSLI__

// Standard static samplers that are part of every root signature (see RootSignature::Bake())
SamplerState SamplerLinearWrap : register(s0, space0);
SamplerState SamplerLinearClamp : register(s1, space0);
SamplerState SamplerLinearBorder : register(s2, space0);

SamplerState SamplerPointWrap : register(s3, space0);
SamplerState SamplerPointClamp : register(s4, space0);
SamplerState SamplerPointBorder : register(s5, space0);

SamplerState SamplerAnisotropicWrap : register(s6, space0);
SamplerState SamplerAnisotropicClamp : register(s7, space0);
SamplerState SamplerAnisotropicBorder : register(s8, space0);

#endif // __SAMPLERS_HLSLI__

#pragma once

// Standard static samplers that are part of every root signature (see RootSignature::Bake())
SamplerState LinearWrap : register(s0, space0);
SamplerState LinearClamp : register(s1, space0);
SamplerState LinearBorder : register(s2, space0);

SamplerState PointWrap : register(s3, space0);
SamplerState PointClamp : register(s4, space0);
SamplerState PointBorder : register(s5, space0);

SamplerState AnisotropicWrap : register(s6, space0);
SamplerState AnisotropicClamp : register(s7, space0);
SamplerState AnisotropicBorder : register(s8, space0);

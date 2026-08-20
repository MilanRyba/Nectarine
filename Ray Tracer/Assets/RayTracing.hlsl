#include "Common.hlsli"

struct FrameConstants
{
    float4x4 ClipToView;
    float4x4 ViewToWorld;
    float3 CameraPosition;
    uint Padding;
    float2 Resolution;    // Viewport resolution in pixels
    float2 ResolutionInv; // (1 / Resolution)
    float3 SphereColor;
    float Time;
    // uint Num
    uint FrameIndex;
    uint OutputUAV;
    uint SphereBufferSRV;
};

ConstantBuffer<FrameConstants> FrameCB : register(b0);

//===============================================================================

// The farthest we look for ray hits
static const float cSuperFar = 10000.0;

// The minimunm distance a ray must travel before we consider an intersection.
// This is to prevent a ray from intersecting a surface it just bounced off of.
static const float cMinimumRayHitDistance = 0.1f;

static const uint cNumBounces = 8;

// Ffter a hit, move the ray this far along the normal away from a surface.
// Helps prevent incorrect intersections when rays bounce off of objects.
static const float cRayPosNormalNudge = 0.01f;

static const float c_pi = 3.14159265359f;
static const float c_twopi = 2.0f * c_pi;

float3 GetEnvironmentLight(Ray inRay)
{
    const float3 HorizonColor = 1.0;
    const float3 ZenithColor = float3(0.5, 0.7, 1.0);
    const float3 GroundColor = 0.65;
    
    float sky_t = pow(smoothstep(0.0, 0.4, inRay.mDirection.y), 0.35);
    float3 sky_gradient = lerp(HorizonColor, ZenithColor, sky_t);
    
    // Set everything below horizon (y is negative) to 0 and everything above horizon to 1.
    // Using smoothstep we get a nicer transition on the horizon.
    // Smaller first parameter will create bigger curviture (of the Earth I guess).
    float ground_to_sky = smoothstep(-0.01, 0, inRay.mDirection.y);
    float3 color = lerp(GroundColor, sky_gradient, ground_to_sky);
    return color;
}

HitInfo FindRayIntersection(Ray inRay)
{
    StructuredBuffer<Sphere> spheres = ResourceDescriptorHeap[FrameCB.SphereBufferSRV];
    
    HitInfo closestHit = (HitInfo)0;
    closestHit.mT = cSuperFar;
    
    for (uint i = 0; i < 3; i++)
    {
        Sphere sphere = spheres[i];
        
        RayCastResult result;
        if (RaySphereIntersection(inRay, sphere, result))
        {
            if (result.mT0 < closestHit.mT)
            {
                closestHit.mT = result.mT0;
                closestHit.mPosition = inRay.mOrigin + inRay.mDirection * result.mT0;
    
                float3 normal = normalize(closestHit.mPosition - sphere.mCenter);
                closestHit.SetFaceNormal(inRay, normal);
                closestHit.DidHit = true;
        
                closestHit.Albedo = float3(0.9f, 0.75f, 0.9f);
                closestHit.Emissive = float3(0.0f, 0.0f, 0.0f);
            }
        }
    }

    return closestHit;
}

float3 TraceRay(Ray inRay, inout uint inRngState)
{
    float3 incoming_light = 0.0;
    float3 ray_color = 1.0;
    
    for (uint bounce_idx = 0; bounce_idx < 10; bounce_idx++)
    {
        HitInfo info = FindRayIntersection(inRay);

        if (info.DidHit)
        {
            inRay.mOrigin = (inRay.mOrigin + inRay.mDirection * info.mT) + info.mNormal * cRayPosNormalNudge;
            inRay.mDirection = normalize(info.mNormal + RandomDirection(inRngState));
            
            incoming_light += info.Emissive * ray_color;
            ray_color *= info.Albedo;
        }
        else
        {
            incoming_light += GetEnvironmentLight(inRay);
            break;
        }
    }
    
    return incoming_light;
}

[numthreads(16, 16, 1)]
void CSMain(ComputeShaderInput inInput)
{
    // Calculate pixel coordinates where (0, 0) is at the bottom left corner (instead of top left corner)
    uint2 pixel_coord = inInput.DispatchThreadID.xy;
    pixel_coord.y = (uint)FrameCB.Resolution.y - pixel_coord.y;
    
    // Get uvs that go from -1 to 1
    float2 uv = TexelToUV(pixel_coord, FrameCB.ResolutionInv);
    uv = uv * 2.0 - 1.0;
    
    // Create ray
    // Ray ray;
    // ray.mOrigin = FrameCB.CameraPosition;
    // 
    // const float FOV = 90.0;
    // float distance_to_camera = 1.0 / tan(radians(FOV * 0.5));
    // 
    // // We are shooting rays through an imaginary plane that is distance_to_camera units away from the ray origin.
    // // Each ray passes through one pixel on this plane given by the [-1, 1] uvs.
    // float3 ray_target = float3(uv, distance_to_camera);
    // 
    // // Correct for aspect ratio
    // float aspect_ratio = FrameCB.Resolution.x / FrameCB.Resolution.y;
    // ray_target.y /= aspect_ratio;
    // 
    // // Transform this target point from view space to world space
    // ray_target = mul(FrameCB.ViewToWorld, float4(ray_target, 1.0)).xyz;
    // 
    // // Calculate normalized ray direction
    // ray.mDirection = normalize(ray_target - ray.mOrigin);
    
    // Create seed for random number generator
    uint2 numPixels = FrameCB.Resolution.xy;
    uint pixelIndex = inInput.DispatchThreadID.y * numPixels.x + inInput.DispatchThreadID.x;
    uint rng_state = pixelIndex + FrameCB.FrameIndex * 719393;
    
    Ray ray = GetCameraRay(TexelToUV(pixel_coord, FrameCB.ResolutionInv), FrameCB.CameraPosition, FrameCB.ClipToView, FrameCB.ViewToWorld);
    
    float3 total_light = 0.0;
    total_light += TraceRay(ray, rng_state);
    
    RWTexture2D<float4> dest = ResourceDescriptorHeap[FrameCB.OutputUAV];
    dest[inInput.DispatchThreadID.xy] = float4(total_light, 1.0);
}
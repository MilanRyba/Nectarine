// #include "Common.hlsli"

struct ComputeShaderInput
{
    uint3 GroupID : SV_GroupID;
    uint3 GroupThreadID : SV_GroupThreadID;
    uint3 DispatchThreadID : SV_DispatchThreadID;
    uint GroupIndex : SV_GroupIndex;
};

// Returns [0, 1] UV coordinates.
// inTexel - Integer pixel coordinate.
// inTexelSize - (1 / number of pixels) in each dimension.
float2 TexelToUV(uint2 inTexel, float2 inTexelSize)
{
    return ((float2) inTexel + 0.5f) * inTexelSize;
}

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
    uint FrameIndex;
    uint OutputUAV;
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

struct Ray
{
    float3 mOrigin;
    float3 mDirection;
};

Ray GetCameraRay(float2 inUV, float3 inCameraPosition, float4x4 inProjInv, float4x4 inViewInv)
{
    Ray ray;
    ray.mOrigin = inCameraPosition;
    ray.mDirection = mul(inProjInv, float4(inUV * 2.0 - 1.0, 0.0f, 1.0f)).xyz;
    ray.mDirection = mul(inViewInv, float4(ray.mDirection, 0.0f)).xyz;
    ray.mDirection = normalize(ray.mDirection);
    return ray;
}

struct Sphere
{
    float3 mCenter;
    float mRadius;
};

struct RayCastResult
{
    // Distance to the near intersection. If mInside is true, then mT0 is 0.0.
    float mT0;
    
    // Distance to the far intersection. Use this if mInside is true.
    float mT1;
    
    // Is the ray origin inside the object.
    bool mInside;
};

// Test for ray-sphere intersection. Returns true if there is at least one intersection.
// If ray origin is inside the sphere, mInside is set to true and mT0 will be 0.
// Properpties of outResult are not set if there was no hit.
bool RaySphereIntersection(Ray inRay, Sphere inSphere, out RayCastResult outResult)
{
    float3 of = inRay.mOrigin - inSphere.mCenter;
    const float a = 1.0;
    float b = 2.0 * dot(of, inRay.mDirection);
    float c = dot(of, of) - inSphere.mRadius * inSphere.mRadius;
    float discriminant = b * b - 4.0 * a * c;
    
    // If discriminant is negative there is no hit
    if (discriminant < 0.0)
        return false;
    
    // Calculate t0 and t1. If didiscriminant is 0, then t0 = t1.
    discriminant = sqrt(discriminant);
    outResult.mT0 = (-b - discriminant) / (2.0 * a);
    outResult.mT1 = (-b + discriminant) / (2.0 * a);
    outResult.mInside = false;
    
    if (outResult.mT0 < 0.0)
    {
        // T0 and T1 are both negative -> sphere is behind ray origin
        if (outResult.mT1 < 0.0)
            return false;
        
        outResult.mInside = true;
        outResult.mT0 = 0.0;
    }
    
    return true;
}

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
    Ray ray;
    ray.mOrigin = FrameCB.CameraPosition;
    
    const float FOV = 90.0;
    float distance_to_camera = 1.0 / tan(radians(FOV * 0.5));
    
    // We are shooting rays through an imaginary plane that is distance_to_camera units away from the ray origin.
    // Each ray passes through one pixel on this plane given by the [-1, 1] uvs.
    float3 ray_target = float3(uv, distance_to_camera);
    
    // Correct for aspect ratio
    float aspect_ratio = FrameCB.Resolution.x / FrameCB.Resolution.y;
    ray_target.y /= aspect_ratio;
    
    // Transform this target point from view space to world space
    ray_target = mul(FrameCB.ViewToWorld, float4(ray_target, 1.0)).xyz;
    
    // Calculate normalized ray direction
    ray.mDirection = normalize(ray_target - ray.mOrigin);
    
    ray = GetCameraRay(TexelToUV(pixel_coord, FrameCB.ResolutionInv), FrameCB.CameraPosition, FrameCB.ClipToView, FrameCB.ViewToWorld);
    
    Sphere sphere;
    sphere.mCenter = float3(3, 8, 20);
    sphere.mRadius = 3.0;
    
    float3 color = 0;
    
    RayCastResult result;
    if (RaySphereIntersection(ray, sphere, result))
    {
        float3 hit_point = ray.mOrigin + ray.mDirection * result.mT0;
        float3 normal = normalize(hit_point - sphere.mCenter);
        color = (normal + 1.0) * 0.5;
        // ray.mDirection = reflect(ray.mDirection, normal);
        // color = FrameCB.SphereColor * GetEnvironmentLight(ray);
    }
    else
    {
        color = GetEnvironmentLight(ray);
    }
    
    RWTexture2D<float4> dest = ResourceDescriptorHeap[FrameCB.OutputUAV];
    dest[inInput.DispatchThreadID.xy] = float4(color, 1.0);
}
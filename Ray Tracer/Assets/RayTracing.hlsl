#include "Common.hlsli"

ConstantBuffer<FrameConstants> FrameCB : register(b0);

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
    if (!FrameCB.EnvironmentEnabled)
        return 0.0;
        
    float sky_t = pow(smoothstep(0.0, 0.4, inRay.mDirection.y), 0.35);
    float3 sky_gradient = lerp(FrameCB.HorizonColor, FrameCB.ZenithColor, sky_t);
    
    // Set everything below horizon (y is negative) to 0 and everything above horizon to 1.
    // Using smoothstep we get a nicer transition on the horizon.
    // Smaller first parameter will create bigger curviture (of the Earth I guess).
    float ground_to_sky = smoothstep(-0.01, 0, inRay.mDirection.y);
    float3 color = lerp(FrameCB.GroundColor, sky_gradient, ground_to_sky);
    return color;
}

HitInfo FindRayIntersection(Ray inRay)
{
    HitInfo closestHit = (HitInfo) 0;
    closestHit.mT = cSuperFar;
    
    StructuredBuffer<Sphere> spheres = ResourceDescriptorHeap[FrameCB.SphereBufferSRV];
    for (uint sphere_idx = 0; sphere_idx < FrameCB.NumSpheres; sphere_idx++)
    {
        Sphere sphere = spheres[sphere_idx];
        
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
                closestHit.MaterialIdx = sphere.mMaterialIdx;
            }
        }
    }

    StructuredBuffer<Triangle> triangles = ResourceDescriptorHeap[FrameCB.TriangleBufferSRV];
    for (uint triangle_idx = 0; triangle_idx < FrameCB.NumTriangles; triangle_idx++)
    {
        Triangle tri = triangles[triangle_idx];
        
        HitInfo info = RayTriangleIntersection(inRay, tri);
        if (info.DidHit && info.mT < closestHit.mT)
        {
            closestHit = info;
        }
    }
    
    return closestHit;
}

float3 TraceRay(Ray inRay, inout uint inRngState)
{
    float3 incoming_light = 0.0;
    float3 ray_color = 1.0;
    
    StructuredBuffer<Material> materials = ResourceDescriptorHeap[FrameCB.MaterialBufferSRV];
    
    for (uint bounce = 0; bounce < FrameCB.NumBounces; bounce++)
    {
        HitInfo info = FindRayIntersection(inRay);

        if (info.DidHit)
        {
            Material mat = materials[info.MaterialIdx];
            
            inRay.mOrigin = (inRay.mOrigin + inRay.mDirection * info.mT) + info.mNormal * cRayPosNormalNudge;
            
            // Determine if we are going to do a specular or diffuse reflection
            bool do_specular_reflection = RandomValue01(inRngState) <= mat.mSpecularProbability;
            
            float3 diffuse_dir = normalize(info.mNormal + RandomUnitVector(inRngState));
            float3 specular_dir = reflect(inRay.mDirection, info.mNormal);
            specular_dir = normalize(lerp(specular_dir, diffuse_dir, mat.mRoughness * mat.mRoughness));
            inRay.mDirection = lerp(diffuse_dir, specular_dir, do_specular_reflection);
            
            incoming_light += mat.mEmissive * mat.mEmissiveStrength * ray_color;
            ray_color *= lerp(mat.mAlbedo, mat.mSpecularColor, do_specular_reflection);
        }
        else
        {
            incoming_light += GetEnvironmentLight(inRay) * ray_color;
            break;
        }
    }
    
    return incoming_light;
}

[numthreads(16, 16, 1)]
void CSMain(ComputeShaderInput inInput)
{
    // if (any(inInput.DispatchThreadID.xy >= uint2(FrameCB.Resolution)))
    //     return;
    
    // Create seed for random number generator
    uint2 numPixels = FrameCB.Resolution.xy;
    uint pixelIndex = inInput.DispatchThreadID.y * numPixels.x + inInput.DispatchThreadID.x;
    uint rng_state = pixelIndex + FrameCB.AccumulatedFrames * 719393;
    
    // Calculate pixel coordinates where (0, 0) is at the bottom left corner (instead of top left corner)
    uint2 pixel_coord = inInput.DispatchThreadID.xy;
    pixel_coord.y = (uint) FrameCB.Resolution.y - pixel_coord.y;
    
    // Get uvs that go from -1 to 1
    float2 uv = TexelToUV(pixel_coord, FrameCB.ResolutionInv);
    uv = uv * 2.0 - 1.0;
    
    // Create ray
    Ray ray;
    if (FrameCB.UseMatrices)
    {
        float2 uv01 = TexelToUV(pixel_coord, FrameCB.ResolutionInv);
        ray = GetCameraRay(uv01, FrameCB.CameraPosition, FrameCB.ClipToView, FrameCB.ViewToWorld);
    }
    else
    {
        ray.mOrigin = FrameCB.CameraPosition;
        
        float distance_to_camera = 1.0 / tan(radians(FrameCB.FOV * 0.5));
    
        // We are shooting rays through an imaginary plane that is distance_to_camera units away from the ray origin.
        // Each ray passes through one pixel on this plane given by the [-1, 1] uvs.
        float3 ray_target = float3(uv, distance_to_camera);
    
        // Correct for aspect ratio
        float aspect_ratio = FrameCB.Resolution.x / FrameCB.Resolution.y;
        ray_target.y /= aspect_ratio;
    
        // float3 target = ray_target;
        // float2 offset = RandomPointInsideUnitCircle(rng_state);
        
        // target.xy += offset * FrameCB.ResolutionInv;
        
        // Transform this target point from view space to world space
        ray_target = mul(FrameCB.ViewToWorld, float4(ray_target, 1.0)).xyz;
    
        // Calculate normalized ray direction
        ray.mDirection = normalize(ray_target - ray.mOrigin);
    }
    
    RWTexture2D<float4> output = ResourceDescriptorHeap[FrameCB.OutputUAV];
    float3 lastFrameColor = output[inInput.DispatchThreadID.xy].rgb;
    
    float3 color = TraceRay(ray, rng_state);
    
    color = lerp(lastFrameColor, color, 1.0f / float(FrameCB.AccumulatedFrames));

    output[inInput.DispatchThreadID.xy] = float4(color, 1.0f);
};

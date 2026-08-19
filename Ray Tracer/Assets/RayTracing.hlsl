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
    float2 Resolution;    // Viewport resolution in pixels
    float2 ResolutionInv; // (1 / Resolution)
    float Time;
    uint OutputUAV;
};

ConstantBuffer<FrameConstants> FrameCB : register(b0);

//===============================================================================

// The farthest we look for ray hits
static const float cSuperFar = 10000.0;

// The minimunm distance a ray must travel before we consider an intersection.
// This is to prevent a ray from intersecting a surface it just bounced off of.
static const float cMinimumRayHitDistance = 0.1f;

struct RayHitInfo
{
    float3 mNormal;
    float mDistance;
};

struct Ray
{
    float3 mOrigin;
    float3 mDirection;
};

// struct RayCastResult
// {
//     // Distance to the near intersection. If mInside is true, then mT0 is 0.0.
//     float mT0;
//     
//     // Distance to the far intersection. Use this if mInside is true.
//     float mT1;
//     
//     // Is the ray origin inside the object.
//     bool mInside;
// };

// Test for ray-sphere intersection. Returns true if there is at least one intersection.
// If ray origin is inside the sphere, mInside is set to true and mT0 will be 0.
// Properpties of outResult are not set if there was no hit.
// bool RaySphereIntersection(float3 inCenter, float inRadius, Ray ray, out RayCastResult outResult)
// {
//     float3 of = ray.mOrigin - inCenter;
//     const float a = 1.0;
//     float b = 2.0 * dot(of, ray.mDirection);
//     float c = dot(of, of) - inRadius * inRadius;
//     float discriminant = b * b - 4.0 * a * c;
//     
//     // If discriminant is negative there is no hit
//     if (discriminant < 0.0)
//         return false;
//     
//     // Calculate t0 and t1. If didiscriminant is 0, then t0 = t1.
//     discriminant = sqrt(discriminant);
//     outResult.mT0 = (-b - discriminant) / (2.0 * a);
//     outResult.mT1 = (-b + discriminant) / (2.0 * a);
//     outResult.mInside = false;
//     
//     if (outResult.mT0 < 0.0)
//     {
//         // T0 and T1 are both negative -> sphere is behind ray origin
//         if (outResult.mT1 < 0.0)
//             return false;
//         
//         outResult.mInside = true;
//         outResult.mT0 = 0.0;
//     }
//     
//     return true;
// }

bool TestSphereTrace(Ray inRay, inout RayHitInfo outInfo, float4 inSphere)
{
	//get the vector from the center of this sphere to where the ray begins.
    float3 m = inRay.mOrigin - inSphere.xyz;

    //get the dot product of the above vector and the ray's vector
    float b = dot(m, inRay.mDirection);

    float c = dot(m, m) - inSphere.w * inSphere.w;

	//exit if r's origin outside s (c > 0) and r pointing away from s (b > 0)
    if (c > 0.0 && b > 0.0)
        return false;

	//calculate discriminant
    float discr = b * b - c;

	//a negative discriminant corresponds to ray missing sphere
    if (discr < 0.0)
        return false;
    
	//ray now found to intersect sphere, compute smallest t value of intersection
    bool fromInside = false;
    float dist = -b - sqrt(discr);
    if (dist < 0.0f)
    {
        fromInside = true;
        dist = -b + sqrt(discr);
    }
    
    if (dist > cMinimumRayHitDistance && dist < outInfo.mDistance)
    {
        outInfo.mDistance = dist;
        outInfo.mNormal = normalize((inRay.mOrigin + inRay.mDirection * dist) - inSphere.xyz) * (fromInside ? -1.0f : 1.0f);
        return true;
    }
    
    return false;
}

float ScalarTriple(float3 u, float3 v, float3 w)
{
    return dot(cross(u, v), w);
}

bool TestQuadTrace(Ray inRay, inout RayHitInfo outInfo, in float3 a, in float3 b, in float3 c, in float3 d)
{
    // calculate normal and flip vertices order if needed
    float3 normal = normalize(cross(c - a, c - b));
    if (dot(normal, inRay.mDirection) > 0.0f)
    {
        normal *= -1.0f;
        
        float3 temp = d;
        d = a;
        a = temp;
        
        temp = b;
        b = c;
        c = temp;
    }
    
    float3 p = inRay.mOrigin;
    float3 q = inRay.mOrigin + inRay.mDirection;
    float3 pq = q - p;
    float3 pa = a - p;
    float3 pb = b - p;
    float3 pc = c - p;
    
    // determine which triangle to test against by testing against diagonal first
    float3 m = cross(pc, pq);
    float v = dot(pa, m);
    float3 intersectPos;
    if (v >= 0.0f)
    {
        // test against triangle a,b,c
        float u = -dot(pb, m);
        if (u < 0.0f)
            return false;
        float w = ScalarTriple(pq, pb, pa);
        if (w < 0.0f)
            return false;
        float denom = 1.0f / (u + v + w);
        u *= denom;
        v *= denom;
        w *= denom;
        intersectPos = u * a + v * b + w * c;
    }
    else
    {
        float3 pd = d - p;
        float u = dot(pd, m);
        if (u < 0.0f)
            return false;
        float w = ScalarTriple(pq, pa, pd);
        if (w < 0.0f)
            return false;
        v = -v;
        float denom = 1.0f / (u + v + w);
        u *= denom;
        v *= denom;
        w *= denom;
        intersectPos = u * a + v * d + w * c;
    }
    
    float dist;
    if (abs(inRay.mDirection.x) > 0.1f)
    {
        dist = (intersectPos.x - inRay.mOrigin.x) / inRay.mDirection.x;
    }
    else if (abs(inRay.mDirection.y) > 0.1f)
    {
        dist = (intersectPos.y - inRay.mOrigin.y) / inRay.mDirection.y;
    }
    else
    {
        dist = (intersectPos.z - inRay.mOrigin.z) / inRay.mDirection.z;
    }
    
    if (dist > cMinimumRayHitDistance && dist < outInfo.mDistance)
    {
        outInfo.mDistance = dist;
        outInfo.mNormal = normal;
        return true;
    }
    
    return false;
}


float3 GetColorFromRay(Ray inRay)
{
    RayHitInfo hit;
    hit.mDistance = cSuperFar;
    
    float3 color = 0.0;
    if (TestSphereTrace(inRay, hit, float4(-10.0, 0.0, 20.0, 1.0)))
    {
        color = float3(1.0, 0.1, 0.1);
    }
    
    if (TestSphereTrace(inRay, hit, float4(0.0, 0.0, 20.0, 1.0)))
    {
        color = float3(0.1, 1.0, 0.1);
    }
    
    if (TestSphereTrace(inRay, hit, float4(10.0, 0.0, 20.0, 1.0)))
    {
        color = float3(0.1, 0.1, 1.0);
    }
    
    {
        float3 A = float3(-15.0, -15.0, 22.0);
        float3 B = float3(15.0, -15.0, 22.0);
        float3 C = float3(15.0, 15.0, 22.0);
        float3 D = float3(-15.0, 15.0, 22.0);
        if (TestQuadTrace(inRay, hit, A, B, C, D))
        {
            color = float3(0.7, 0.7, 0.7);
        }
    }
    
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
    
    Ray ray;
    
    // Rays start at the origin
    ray.mOrigin = 0.0;
    
    const float FOV = 90.0;
    float distance_to_camera = 1.0 / tan(radians(FOV * 0.5));
    
    // We are shooting rays through an imaginary plane that is distance_to_camera units away from the ray origin.
    // Each ray passes through one pixel on this plane given by the [-1, 1] uvs.
    float3 ray_target = float3(uv, distance_to_camera);
    
    // Correct for aspect ratio
    float aspect_ratio = FrameCB.Resolution.x / FrameCB.Resolution.y;
    ray_target.y /= aspect_ratio;
    
    // Calculate normalized ray direction
    ray.mDirection = normalize(ray_target - ray.mOrigin);
    
    float3 color = GetColorFromRay(ray);
    
    RWTexture2D<float4> dest = ResourceDescriptorHeap[FrameCB.OutputUAV];
    dest[inInput.DispatchThreadID.xy] = float4(color, 1.0);
}
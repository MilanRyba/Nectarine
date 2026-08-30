#include "Common.hlsli"

ConstantBuffer<FrameConstants> FrameCB : register(b0);

// The minimunm distance a ray must travel before we consider an intersection.
// This is to prevent a ray from intersecting a surface it just bounced off of.
static const float c_minimumRayHitTime = 0.01f;

// after a hit, it moves the ray this far along the normal away from a surface.
// Helps prevent incorrect intersections when rays bounce off of objects.
static const float c_rayPosNormalNudge = 0.01f;

// the farthest we look for ray hits
static const float c_superFar = 10000.0f;

// camera FOV
static const float c_FOVDegrees = 90.0f;

// number of ray bounces allowed
static const int c_numBounces = 8;

// how many renders per frame - to get around the vsync limitation.
static const int c_numRendersPerFrame = 1;

static const float c_pi = 3.14159265359f;
static const float c_twopi = 2.0f * c_pi;

uint wang_hash(inout uint seed)
{
    seed = uint(seed ^ uint(61)) ^ uint(seed >> uint(16));
    seed *= uint(9);
    seed = seed ^ (seed >> 4);
    seed *= uint(0x27d4eb2d);
    seed = seed ^ (seed >> 15);
    return seed;
}

float RandomFloat01(inout uint state)
{
    return float(wang_hash(state)) / 4294967296.0;
}

float3 RandomUnitVector(inout uint state)
{
    float z = RandomFloat01(state) * 2.0f - 1.0f;
    float a = RandomFloat01(state) * c_twopi;
    float r = sqrt(1.0f - z * z);
    float x = r * cos(a);
    float y = r * sin(a);
    return float3(x, y, z);
}

struct SRayHitInfo
{
    float dist;
    float3 normal;
    float3 albedo;
    float3 emissive;
};

float ScalarTriple(float3 u, float3 v, float3 w)
{
    return dot(cross(u, v), w);
}

bool TestQuadTrace(in float3 rayPos, in float3 rayDir, inout SRayHitInfo info, in float3 a, in float3 b, in float3 c, in float3 d)
{
    // calculate normal and flip vertices order if needed
    float3 normal = normalize(cross(c - a, c - b));
    if (dot(normal, rayDir) > 0.0f)
    {
        normal *= -1.0f;
        
        float3 temp = d;
        d = a;
        a = temp;
        
        temp = b;
        b = c;
        c = temp;
    }
    
    float3 p = rayPos;
    float3 q = rayPos + rayDir;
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
    if (abs(rayDir.x) > 0.1f)
    {
        dist = (intersectPos.x - rayPos.x) / rayDir.x;
    }
    else if (abs(rayDir.y) > 0.1f)
    {
        dist = (intersectPos.y - rayPos.y) / rayDir.y;
    }
    else
    {
        dist = (intersectPos.z - rayPos.z) / rayDir.z;
    }
    
    if (dist > c_minimumRayHitTime && dist < info.dist)
    {
        info.dist = dist;
        info.normal = normal;
        return true;
    }
    
    return false;
}

bool TestSphereTrace(in float3 rayPos, in float3 rayDir, inout SRayHitInfo info, in float4 sphere)
{
	//get the vector from the center of this sphere to where the ray begins.
    float3 m = rayPos - sphere.xyz;

    //get the dot product of the above vector and the ray's vector
    float b = dot(m, rayDir);

    float c = dot(m, m) - sphere.w * sphere.w;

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
    
    if (dist > c_minimumRayHitTime && dist < info.dist)
    {
        info.dist = dist;
        info.normal = normalize((rayPos + rayDir * dist) - sphere.xyz) * (fromInside ? -1.0f : 1.0f);
        return true;
    }
    
    return false;
}

void TestSceneTrace(in float3 rayPos, in float3 rayDir, inout SRayHitInfo hitInfo)
{
    // to move the scene around, since we can't move the camera yet
    float3 sceneTranslation = float3(0.0f, 0.0f, 10.0f);
    float4 sceneTranslation4 = float4(sceneTranslation, 0.0f);
    
   	// back wall
    {
        float3 A = float3(-12.6f, -12.6f, 25.0f) + sceneTranslation;
        float3 B = float3(12.6f, -12.6f, 25.0f) + sceneTranslation;
        float3 C = float3(12.6f, 12.6f, 25.0f) + sceneTranslation;
        float3 D = float3(-12.6f, 12.6f, 25.0f) + sceneTranslation;
        if (TestQuadTrace(rayPos, rayDir, hitInfo, A, B, C, D))
        {
            hitInfo.albedo = float3(0.7f, 0.7f, 0.7f);
            hitInfo.emissive = float3(0.0f, 0.0f, 0.0f);
        }
    }
    
    // floor
    {
        float3 A = float3(-12.6f, -12.45f, 25.0f) + sceneTranslation;
        float3 B = float3(12.6f, -12.45f, 25.0f) + sceneTranslation;
        float3 C = float3(12.6f, -12.45f, 15.0f) + sceneTranslation;
        float3 D = float3(-12.6f, -12.45f, 15.0f) + sceneTranslation;
        if (TestQuadTrace(rayPos, rayDir, hitInfo, A, B, C, D))
        {
            hitInfo.albedo = float3(0.7f, 0.7f, 0.7f);
            hitInfo.emissive = float3(0.0f, 0.0f, 0.0f);
        }
    }
    
    // cieling
    {
        float3 A = float3(-12.6f, 12.5f, 25.0f) + sceneTranslation;
        float3 B = float3(12.6f, 12.5f, 25.0f) + sceneTranslation;
        float3 C = float3(12.6f, 12.5f, 15.0f) + sceneTranslation;
        float3 D = float3(-12.6f, 12.5f, 15.0f) + sceneTranslation;
        if (TestQuadTrace(rayPos, rayDir, hitInfo, A, B, C, D))
        {
            hitInfo.albedo = float3(0.7f, 0.7f, 0.7f);
            hitInfo.emissive = float3(0.0f, 0.0f, 0.0f);
        }
    }
    
    // left wall
    {
        float3 A = float3(-12.5f, -12.6f, 25.0f) + sceneTranslation;
        float3 B = float3(-12.5f, -12.6f, 15.0f) + sceneTranslation;
        float3 C = float3(-12.5f, 12.6f, 15.0f) + sceneTranslation;
        float3 D = float3(-12.5f, 12.6f, 25.0f) + sceneTranslation;
        if (TestQuadTrace(rayPos, rayDir, hitInfo, A, B, C, D))
        {
            hitInfo.albedo = float3(0.7f, 0.1f, 0.1f);
            hitInfo.emissive = float3(0.0f, 0.0f, 0.0f);
        }
    }
    
    // right wall 
    {
        float3 A = float3(12.5f, -12.6f, 25.0f) + sceneTranslation;
        float3 B = float3(12.5f, -12.6f, 15.0f) + sceneTranslation;
        float3 C = float3(12.5f, 12.6f, 15.0f) + sceneTranslation;
        float3 D = float3(12.5f, 12.6f, 25.0f) + sceneTranslation;
        if (TestQuadTrace(rayPos, rayDir, hitInfo, A, B, C, D))
        {
            hitInfo.albedo = float3(0.1f, 0.7f, 0.1f);
            hitInfo.emissive = float3(0.0f, 0.0f, 0.0f);
        }
    }
    
    // light
    {
        float3 A = float3(-5.0f, 12.4f, 22.5f) + sceneTranslation;
        float3 B = float3(5.0f, 12.4f, 22.5f) + sceneTranslation;
        float3 C = float3(5.0f, 12.4f, 17.5f) + sceneTranslation;
        float3 D = float3(-5.0f, 12.4f, 17.5f) + sceneTranslation;
        if (TestQuadTrace(rayPos, rayDir, hitInfo, A, B, C, D))
        {
            hitInfo.albedo = float3(0.0f, 0.0f, 0.0f);
            hitInfo.emissive = float3(1.0f, 0.9f, 0.7f) * 20.0f;
        }
    }
    
    if (TestSphereTrace(rayPos, rayDir, hitInfo, float4(-9.0f, -9.5f, 20.0f, 3.0f) + sceneTranslation4))
    {
        hitInfo.albedo = float3(0.9f, 0.9f, 0.75f);
        hitInfo.emissive = float3(0.0f, 0.0f, 0.0f);
    }
    
    if (TestSphereTrace(rayPos, rayDir, hitInfo, float4(0.0f, -9.5f, 20.0f, 3.0f) + sceneTranslation4))
    {
        hitInfo.albedo = float3(0.9f, 0.75f, 0.9f);
        hitInfo.emissive = float3(0.0f, 0.0f, 0.0f);
    }
    
    if (TestSphereTrace(rayPos, rayDir, hitInfo, float4(9.0f, -9.5f, 20.0f, 3.0f) + sceneTranslation4))
    {
        hitInfo.albedo = float3(0.75f, 0.9f, 0.9f);
        hitInfo.emissive = float3(0.0f, 0.0f, 0.0f);
    }
}

float3 GetColorForRay(in float3 startRayPos, in float3 startRayDir, inout uint rngState)
{
    // initialize
    float3 ret = float3(0.0f, 0.0f, 0.0f);
    float3 throughput = float3(1.0f, 1.0f, 1.0f);
    float3 rayPos = startRayPos;
    float3 rayDir = startRayDir;
    
    for (int bounceIndex = 0; bounceIndex <= c_numBounces; ++bounceIndex)
    {
        // shoot a ray out into the world
        SRayHitInfo hitInfo;
        hitInfo.dist = c_superFar;
        TestSceneTrace(rayPos, rayDir, hitInfo);
        
        // if the ray missed, we are done
        if (hitInfo.dist == c_superFar)
        {
            ret += 0.0 * throughput;
            break;
        }
        
		// update the ray position
        rayPos = (rayPos + rayDir * hitInfo.dist) + hitInfo.normal * c_rayPosNormalNudge;
        
        // calculate new ray direction, in a cosine weighted hemisphere oriented at normal
        rayDir = normalize(hitInfo.normal + RandomUnitVector(rngState));
        
		// add in emissive lighting
        ret += hitInfo.emissive * throughput;
        
        // update the colorMultiplier
        throughput *= hitInfo.albedo;
    }
 
    // return pixel color
    return ret;
}

[numthreads(16, 16, 1)]
void CSMain(ComputeShaderInput inInput)
{
    // initialize a random number state based on frag coord and frame
    uint rngState = uint(uint(inInput.DispatchThreadID.x) * uint(1973) + 
                         uint(inInput.DispatchThreadID.y) * uint(9277) + 
                         uint(FrameCB.AccumulatedFrames) * uint(26699)) | uint(1);
    
    // The ray starts at the camera position (the origin)
    float3 rayPosition = float3(0.0f, 0.0f, 0.0f);
    
    // calculate the camera distance
    float cameraDistance = 1.0f / tan(c_FOVDegrees * 0.5f * c_pi / 180.0f);
    
    // calculate coordinates of the ray target on the imaginary pixel plane.
    // -1 to +1 on x,y axis. 1 unit away on the z axis
    uint2 pixel_coord = inInput.DispatchThreadID.xy;
    pixel_coord.y = (uint) FrameCB.Resolution.y - pixel_coord.y;
    float3 rayTarget = float3((pixel_coord / FrameCB.Resolution.xy) * 2.0f - 1.0f, cameraDistance);
    
    // correct for aspect ratio
    float aspectRatio = FrameCB.Resolution.x / FrameCB.Resolution.y;
    rayTarget.y /= aspectRatio;
    
    // calculate a normalized vector for the ray direction.
    // it's pointing from the ray position to the ray target.
    float3 rayDir = normalize(rayTarget - rayPosition);
    
    // raytrace for this pixel
    float3 color = float3(0.0f, 0.0f, 0.0f);
    for (int index = 0; index < c_numRendersPerFrame; ++index)
        color += GetColorForRay(rayPosition, rayDir, rngState) / float(c_numRendersPerFrame);
    
    RWTexture2D<float4> output = ResourceDescriptorHeap[FrameCB.OutputUAV];
    // average the frames together
    float3 lastFrameColor = output[inInput.DispatchThreadID.xy].rgb;
    color = lerp(lastFrameColor, color, 1.0f / float(FrameCB.AccumulatedFrames));

    // show the result
    output[inInput.DispatchThreadID.xy] = float4(color, 1.0f);
}

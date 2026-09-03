#pragma once
#include "Constants.hlsli"

// PCG (permuted congruential generator). Thanks to:
// https://pcg-random.org/ and https://www.shadertoy.com/view/XlGcRh
uint NextRandom(inout uint inState)
{
    inState = inState * 747796405 + 2891336453;
    uint result = ((inState >> ((inState >> 28) + 4)) ^ inState) * 277803737;
    result = (result >> 22) ^ result;
    return result;
}

// Return a random float in the range [0, 1].
float RandomValue01(inout uint inState)
{
    return NextRandom(inState) / Uint32MaxValue;
}

// Random value in normal distribution (with mean=0 and sd=1)
float RandomValueNormalDistribution(inout uint inState)
{
	// Thanks to https://stackoverflow.com/a/6178290
    float theta = 2 * Pi * RandomValue01(inState);
    float rho = sqrt(-2 * log(RandomValue01(inState)));
    return rho * cos(theta);
}

// Return a random unit vector
float3 RandomUnitVector(inout uint inState)
{
	// Thanks to https://math.stackexchange.com/a/1585996
    float x = RandomValueNormalDistribution(inState);
    float y = RandomValueNormalDistribution(inState);
    float z = RandomValueNormalDistribution(inState);
    return normalize(float3(x, y, z));
}

// Return a random that lies on a unit circle.
float2 RandomPointOnUnitCircle(inout uint inState)
{
    // Pick a random angle on the circle
    float angle = RandomValue01(inState) * 2 * Pi;
    
    // Convert from polar coordinates to cartesian where r=1
    return float2(cos(angle), sin(angle));
}

// Return a random that lies inside of a unit circle.
float2 RandomPointInsideUnitCircle(inout uint inState)
{
    float2 point_on_circle = RandomPointOnUnitCircle(inState);
    
    // Generate random radius between 0 and 1.
    // The square root is there to achieve even distribution, otherwise 
    // points would clump in the middle and edges would have fewer points.
    return point_on_circle * sqrt(RandomValue01(inState));
}

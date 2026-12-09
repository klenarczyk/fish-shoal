#pragma once

#include <cuda_runtime.h>

#include <cstdio>
#include <cstdlib>

#define CUDA_CHECK(call)                                                    \
    do {                                                                    \
        cudaError_t err = (call);                                           \
        if (err != cudaSuccess)                                             \
        {                                                                   \
            std::fprintf(stderr, "CUDA error at %s:%d: %s (%s)\n",          \
                         __FILE__, __LINE__,                                \
                         cudaGetErrorName(err), cudaGetErrorString(err));   \
            std::exit(EXIT_FAILURE);                                        \
        }                                                                   \
    } while (0)

struct Vec3f 
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

__host__ __device__ inline Vec3f operator+(const Vec3f& a, const Vec3f& b) 
{
    return { a.x + b.x, a.y + b.y, a.z + b.z };
}

__host__ __device__ inline Vec3f operator-(const Vec3f& a, const Vec3f& b) 
{
    return { a.x - b.x, a.y - b.y, a.z - b.z };
}

__host__ __device__ inline Vec3f operator*(const Vec3f& a, float s) 
{
    return { a.x * s, a.y * s, a.z * s };
}

__host__ __device__ inline Vec3f operator/(const Vec3f& a, float s) 
{
    return { a.x / s, a.y / s, a.z / s };
}

__host__ __device__ inline float Dot(const Vec3f& a, const Vec3f& b) 
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

__host__ __device__ inline float LengthSq(const Vec3f& a)
{
    return Dot(a, a);
}

__host__ __device__ inline Vec3f ClampLength(const Vec3f& v, float maxLen) 
{
    if (maxLen <= 0.0f) return {};

    float sq = LengthSq(v);

    if (sq > maxLen * maxLen)
    {
        return v * (maxLen * rsqrtf(sq));
    }

    return v;
}

__host__ __device__ inline Vec3f LimitSpeed(const Vec3f& v, float minSpeed, float maxSpeed) 
{
    float sq = LengthSq(v);

    if (sq <= 1e-12f)
    {
        return { minSpeed, 0.0f, 0.0f };
    }

    if (maxSpeed > 0.0f && sq > maxSpeed * maxSpeed)
    {
        return v * (maxSpeed * rsqrtf(sq));
    }

    if (minSpeed > 0.0f && sq < minSpeed * minSpeed)
    {
        return v * (minSpeed * rsqrtf(sq));
    }

    return v;
}
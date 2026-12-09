#pragma once

#include "Core/HostFishData.h"

struct FishDataView
{
    float* posX = nullptr;
    float* posY = nullptr;
    float* posZ = nullptr;

    float* velX = nullptr;
    float* velY = nullptr;
    float* velZ = nullptr;

    int* type = nullptr;
};

struct DeviceFishData
{
    float* posX = nullptr;
    float* posY = nullptr;
    float* posZ = nullptr;

    float* velX = nullptr;
    float* velY = nullptr;
    float* velZ = nullptr;

    int* type = nullptr;

    size_t count = 0;

    DeviceFishData() = default;
    explicit DeviceFishData(size_t fishCount);
    ~DeviceFishData();

    DeviceFishData(const DeviceFishData&) = delete;
    DeviceFishData& operator=(const DeviceFishData&) = delete;

    void Allocate(size_t fishCount);
    void Release();

    FishDataView GetView() const
    {
        return FishDataView{ posX, posY, posZ, velX, velY, velZ, type };
    }

    void UploadFromHost(const HostFishData& hostData);
    void DownloadToHost(HostFishData& hostData) const;
};
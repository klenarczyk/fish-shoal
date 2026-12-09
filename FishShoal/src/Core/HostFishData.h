#pragma once

#include <vector>

struct HostFishData
{
    std::vector<float> posX;
    std::vector<float> posY;
    std::vector<float> posZ;

    std::vector<float> velX;
    std::vector<float> velY;
    std::vector<float> velZ;

    std::vector<int> type;

    explicit HostFishData(size_t count = 0) { resize(count); }

    size_t size() const { return posX.size(); }

    void resize(size_t count) 
    {
        posX.resize(count);
        posY.resize(count);
        posZ.resize(count);

        velX.resize(count);
        velY.resize(count);
        velZ.resize(count);

        type.resize(count);
    }
};
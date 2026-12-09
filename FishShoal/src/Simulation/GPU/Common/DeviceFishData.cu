#include "DeviceFishData.cuh"

#include "CudaUtils.cuh"

#include <stdexcept>

DeviceFishData::DeviceFishData(size_t fishCount)
{
	Allocate(fishCount);
}

DeviceFishData::~DeviceFishData()
{
	Release();
}

void DeviceFishData::Allocate(size_t fishCount)
{
	Release();

	count = fishCount;
	if (count == 0) return;

	const size_t floatBytes = count * sizeof(float);
	const size_t intBytes = count * sizeof(int);

	CUDA_CHECK(cudaMalloc(&posX, floatBytes));
	CUDA_CHECK(cudaMalloc(&posY, floatBytes));
	CUDA_CHECK(cudaMalloc(&posZ, floatBytes));

	CUDA_CHECK(cudaMalloc(&velX, floatBytes));
	CUDA_CHECK(cudaMalloc(&velY, floatBytes));
	CUDA_CHECK(cudaMalloc(&velZ, floatBytes));

	CUDA_CHECK(cudaMalloc(&type, intBytes));
}

void DeviceFishData::Release()
{
	if (posX) cudaFree(posX);
	if (posY) cudaFree(posY);
	if (posZ) cudaFree(posZ);

	if (velX) cudaFree(velX);
	if (velY) cudaFree(velY);
	if (velZ) cudaFree(velZ);

	if (type) cudaFree(type);

	posX = posY = posZ = nullptr;
	velX = velY = velZ = nullptr;
	type = nullptr;
	count = 0;
}

void DeviceFishData::UploadFromHost(const HostFishData& hostData)
{
	if (hostData.size() != count)
		throw std::runtime_error("DeviceFishData::UploadFromHost: sizes don't match.");

	if (count == 0) return;

	const size_t floatBytes = count * sizeof(float);
	const size_t intBytes = count * sizeof(int);

	CUDA_CHECK(cudaMemcpy(posX, hostData.posX.data(), floatBytes, cudaMemcpyHostToDevice));
	CUDA_CHECK(cudaMemcpy(posY, hostData.posY.data(), floatBytes, cudaMemcpyHostToDevice));
	CUDA_CHECK(cudaMemcpy(posZ, hostData.posZ.data(), floatBytes, cudaMemcpyHostToDevice));

	CUDA_CHECK(cudaMemcpy(velX, hostData.velX.data(), floatBytes, cudaMemcpyHostToDevice));
	CUDA_CHECK(cudaMemcpy(velY, hostData.velY.data(), floatBytes, cudaMemcpyHostToDevice));
	CUDA_CHECK(cudaMemcpy(velZ, hostData.velZ.data(), floatBytes, cudaMemcpyHostToDevice));

	CUDA_CHECK(cudaMemcpy(type, hostData.type.data(), intBytes, cudaMemcpyHostToDevice));
}

void DeviceFishData::DownloadToHost(HostFishData& hostData) const
{
	if (hostData.size() != count)
		hostData.resize(count);

	if (count == 0) return;

	const size_t floatBytes = count * sizeof(float);
	const size_t intBytes = count * sizeof(int);

	CUDA_CHECK(cudaMemcpy(hostData.posX.data(), posX, floatBytes, cudaMemcpyDeviceToHost));
	CUDA_CHECK(cudaMemcpy(hostData.posY.data(), posY, floatBytes, cudaMemcpyDeviceToHost));
	CUDA_CHECK(cudaMemcpy(hostData.posZ.data(), posZ, floatBytes, cudaMemcpyDeviceToHost));

	CUDA_CHECK(cudaMemcpy(hostData.velX.data(), velX, floatBytes, cudaMemcpyDeviceToHost));
	CUDA_CHECK(cudaMemcpy(hostData.velY.data(), velY, floatBytes, cudaMemcpyDeviceToHost));
	CUDA_CHECK(cudaMemcpy(hostData.velZ.data(), velZ, floatBytes, cudaMemcpyDeviceToHost));

	CUDA_CHECK(cudaMemcpy(hostData.type.data(), type, intBytes, cudaMemcpyDeviceToHost));
}
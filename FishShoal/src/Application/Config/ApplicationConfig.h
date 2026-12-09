#pragma once

#include <string>

struct ApplicationConfig
{
	size_t fishCount = 10000;
	bool useCuda = true;

	int windowWidth = 1280;
	int windowHeight = 720;

	std::string windowTitle = "Fish Shoal Simulation";
};
#include "BananaBrain.h"

std::string frame_to_string(int frame)
{
	constexpr double fps = 1000. / 42.0;
	int gameSeconds = int(frame / fps);
	std::stringstream stream;
	stream << (gameSeconds / 60) << ':';
	stream.width(2);
	stream.fill('0');
	stream << (gameSeconds % 60);
	return stream.str();
}

std::default_random_engine& random_generator()
{
	static std::unique_ptr<std::default_random_engine> generator_ptr;
	if (!generator_ptr) {
		auto seed = std::chrono::system_clock::now().time_since_epoch().count();
		generator_ptr.reset(new std::default_random_engine((unsigned int)seed));
	}
	return *generator_ptr.get();
}

int euclidian_remainder(int a,int b)
{
	int r = a % b;
	return (r >= 0) ? r : (r + std::abs(b));
}

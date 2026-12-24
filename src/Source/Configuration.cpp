#include "BananaBrain.h"

void Configuration::init()
{
	if (schnail_env_exists()) {
		human_opponent_ = true;
	}
	
	read_configuration_file("bwapi-data/AI/Configuration.txt");
	read_configuration_file("bwapi-data/read/Configuration.txt");
}

bool Configuration::schnail_env_exists() const
{
	std::ifstream f;
	f.open("bwapi-data/read/schnail.env");
	return f.good();
}

void Configuration::read_configuration_file(const char* path)
{
	std::ifstream f;
	f.open(path);
	if (f.good()) {
		std::string line;
		while (std::getline(f, line)) {
			size_t pos = line.find('=');
			if (pos != std::string::npos) {
				apply_key_value(line.substr(0, pos), line.substr(pos + 1));
			}
		}
	}
}

void Configuration::apply_key_value(std::string key,std::string value)
{
	if (key == "draw") {
		draw_enabled_ = (value == "true");
	} else if (key == "ucb1") {
		ucb1_ = (value == "true");
	} else if (key == "tournament") {
		tournament_ = (value == "true");
	} else if (key == "PvZ_opening") {
		PvZ_opening_ = value;
	} else if (key == "PvT_opening") {
		PvT_opening_ = value;
	} else if (key == "PvP_opening") {
		PvP_opening_ = value;
	} else if (key == "PvU_opening") {
		PvU_opening_ = value;
	} else if (key == "TvZ_opening") {
		TvZ_opening_ = value;
	} else if (key == "TvT_opening") {
		TvT_opening_ = value;
	} else if (key == "TvP_opening") {
		TvP_opening_ = value;
	} else if (key == "TvU_opening") {
		TvU_opening_ = value;
	} else if (key == "ZvZ_opening") {
		ZvZ_opening_ = value;
	} else if (key == "ZvT_opening") {
		ZvT_opening_ = value;
	} else if (key == "ZvP_opening") {
		ZvP_opening_ = value;
	} else if (key == "ZvU_opening") {
		ZvU_opening_ = value;
	}
}

#include "BananaBrain.h"

void ResultStore::init()
{
	init_filenames();
	read_prepared_results();
	prepared_result_count_ = results_.size();
	read_results();
}

void ResultStore::init_filenames()
{
	std::string opponent_name = determine_opponent_name();
	
	const auto generate_name = [&opponent_name](const char *directory_name){
		std::stringstream stream;
		stream << "bwapi-data/" << directory_name << "/Results_" << opponent_name << ".txt";
		return stream.str();
	};
	
	ai_filename_ = generate_name("AI");
	read_filename_ = generate_name("read");
	write_filename_ = generate_name("write");
}

void ResultStore::read_prepared_results()
{
	std::ifstream f;
	f.open(ai_filename_);
	if (f.good()) {
		read_file(f);
	}
}

void ResultStore::read_results()
{
	std::ifstream f;
	f.open(read_filename_);
	if (f.good()) {
		read_file(f);
	} else {
		std::ifstream ff;
		ff.open(write_filename_);
		if (ff.good()) {
			read_file(ff);
		}
	}
}

void ResultStore::read_file(std::ifstream& f)
{
	std::string line;
	while (std::getline(f, line)) {
		std::istringstream iss(line);
		std::vector<std::string> values;
		std::string value;
		while (std::getline(iss, value, ',')) {
			values.push_back(value);
		}
		if (values.size() == 13) {
			try {
				Result result;
				result.timestamp = values[0];
				result.start_positions = std::stoi(values[1]);
				result.start_clock_position = std::stoi(values[2]);
				result.opponent_clock_position = std::stoi(values[3]);
				result.map = values[4];
				result.strategy = values[5];
				result.late_game_strategy = values[6];
				result.opponent_strategy = values[7];
				result.duration = std::stoi(values[8]);
				result.opponent_dark_templar_frame = std::stoi(values[9]);
				result.opponent_mutalisk_frame = std::stoi(values[10]);
				result.opponent_lurker_frame = std::stoi(values[11]);
				result.is_win = (std::stoi(values[12]) != 0);
				results_.push_back(std::move(result));
			}
			catch (std::invalid_argument const&) {}
			catch (std::out_of_range const&) {}
		}
	}
}

std::string ResultStore::pick_strategy(std::vector<std::string> strategies)
{
	if (configuration.human_opponent() || configuration.ucb1()) {
		return pick_strategy_ucb1(strategies);
	} else {
		return pick_strategy_greedy(strategies);
	}
}

std::string ResultStore::pick_strategy_greedy(const std::vector<std::string>& strategies)
{
	struct StrategyRecord {
		int win_count = 0;
		int loss_count = 0;
		
		bool is_unplayed() { return win_count == 0 && loss_count == 0; }
		bool is_win_only() { return win_count >= 1 && loss_count == 0; }
	};
	
	std::set<std::string> strategies_set(strategies.begin(), strategies.end());
	std::map<std::string,StrategyRecord> map;
	for (auto &result : results_) {
		if (contains(strategies_set, result.strategy)) {
			auto& record = map[result.strategy];
			if (result.is_win) record.win_count++; else record.loss_count++;
		}
	}
	std::vector<std::string> unplayed_strategies;
	for (auto& strategy : strategies) {
		if (map[strategy].is_unplayed()) unplayed_strategies.push_back(strategy);
	}
	if (!unplayed_strategies.empty()) {
		std::vector<std::string> win_only_stratgies;
		for (auto& strategy : strategies) {
			if (map[strategy].is_win_only()) {
				win_only_stratgies.push_back(strategy);
			}
		}
		if (!win_only_stratgies.empty()) return pick_at_random(win_only_stratgies);
		
		return pick_at_random(unplayed_strategies);
	}
	
	std::map<std::string,std::vector<bool>> result_map;
	size_t count = 0;
	for (auto it = results_.rbegin(); it != results_.rend() && (configuration.tournament() || count < kMaxHistoricalGames); ++it) {
		auto& result = *it;
		if (contains(strategies_set, result.strategy)) {
			result_map[result.strategy].push_back(result.is_win);
			count++;
		}
	}
	
	const double decay_factor = configuration.tournament() ? kDecayFactorTournament : kDecayFactor;
	std::map<std::string,double> estimator_map;
	for (auto& strategy : strategies) {
		const std::vector<bool>& results = result_map[strategy];
		double weight_sum = 0.0;
		double won_weight_sum = 0.0;
		for (size_t i = 0; i < results.size(); i++) {
			size_t index = i + 1;
			double weight = 1.0 / (1.0 + (index / decay_factor));
			weight_sum += weight;
			if (results[i]) won_weight_sum += weight;
		}
		estimator_map[strategy] = (kPriorGames * kTargetWinRate + won_weight_sum) / (kPriorGames + weight_sum);
	}
	// @
	/*FILE *f = fopen("bwapi-data\\write\\greedyscores.txt", "w");
	for (auto& strategy : strategies) {
		fprintf(f, "%s %d %.2f%%\n", strategy.c_str(), int(result_map[strategy].size()), 100.0 * estimator_map[strategy]);
	}
	fclose(f);*/
	// /@
	auto it = std::max_element(estimator_map.begin(), estimator_map.end(), [](auto& entry1,auto& entry2){
		return entry1.second < entry2.second;
	});
	double max_estimator = (*it).second;
	
	std::vector<std::string> potential_strategies;
	for (auto& entry : estimator_map) {
		if (entry.second == max_estimator) potential_strategies.push_back(entry.first);
	}
	return pick_at_random(potential_strategies);
}

std::string ResultStore::pick_strategy_ucb1(const std::vector<std::string>& strategies)
{
	struct StrategyRecord
	{
		int win_count = 0;
		int loss_count = 0;
		double score = 0.0;
		
		bool empty() { return win_count == 0 && loss_count == 0; }
		int count() { return win_count + loss_count; }
	};
	
	std::map<std::string,StrategyRecord> map;
	for (auto& strategy : strategies) {
		StrategyRecord& record = map[strategy];
		for (auto& result : results_) {
			if (result.strategy == strategy) {
				if (result.is_win) record.win_count++; else record.loss_count++;
			}
		}
	}
	
	std::vector<std::string> unplayed_strategies;
	for (auto& strategy : strategies) {
		if (map[strategy].empty()) unplayed_strategies.push_back(strategy);
	}
	if (!unplayed_strategies.empty()) return pick_at_random(unplayed_strategies);
	
	int n = 0;
	for (auto& strategy : strategies) {
		StrategyRecord& result = map[strategy];
		n += result.count();
	}
	double twologn = 2.0 * std::log(n);
	for (auto& strategy : strategies) {
		StrategyRecord& record = map[strategy];
		double wins = record.win_count;
		double attempts = record.count();
		double average_reward = wins / attempts;
		record.score = average_reward + std::sqrt(twologn / attempts);
	}
	
	auto it = std::max_element(map.begin(), map.end(), [](auto& entry1,auto &entry2) {
		return entry1.second.score < entry2.second.score;
	});
	double max_score = (*it).second.score;
	
	std::vector<std::string> potential_strategies;
	for (auto& strategy : strategies) if (map[strategy].score == max_score) potential_strategies.push_back(strategy);
	return pick_at_random(potential_strategies);
}

std::string ResultStore::pick_at_random(const std::vector<std::string>& strategies)
{
	if (strategies.size() > 1) {
		std::uniform_int_distribution<size_t> dist(0, strategies.size() - 1);
		int r = dist(random_generator());
		return strategies[r];
	} else {
		return strategies[0];
	}
}

void ResultStore::apply_result(const std::string& strategy,const std::string& late_game_strategy,const std::string& opponent_strategy,bool win)
{
	Result result;
	
	char timestamp[80];
	time_t rawtime;
	time(&rawtime);
	struct tm timeinfo;
#if defined(_MSC_VER) && !defined(__llvm__) && !defined(__INTEL_COMPILER)
	gmtime_s(&timeinfo, &rawtime);
#else
	gmtime_r(&rawtime, &timeinfo);
#endif
	strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeinfo);
	
	result.timestamp = timestamp;
	result.start_positions = determine_start_positions();
	result.start_clock_position = determine_start_clock_position();
	result.opponent_clock_position = determine_opponent_clock_position();
	result.map = determine_map_name();
	result.strategy = strategy;
	result.late_game_strategy = late_game_strategy;
	result.opponent_strategy = opponent_strategy;
	result.duration = Broodwar->getFrameCount();
	result.opponent_dark_templar_frame = determine_opponent_dark_templar_frame();
	result.opponent_mutalisk_frame = determine_opponent_mutalisk_frame();
	result.opponent_lurker_frame = determine_opponent_lurker_frame();
	result.is_win = win;
	
	results_.push_back(std::move(result));
}

void ResultStore::store()
{
	std::ofstream f;
	f.open(write_filename_, std::ios_base::trunc);
	if (f.good()) {
		for (auto it = results_.cbegin() + prepared_result_count_; it != results_.cend(); ++it) {
			const auto& result = *it;
			f << result.timestamp << "," << result.start_positions << "," << result.start_clock_position << "," << result.opponent_clock_position << ","
			<< result.map << "," << result.strategy << "," << result.late_game_strategy << "," << result.opponent_strategy << ","
			<< result.duration << "," << result.opponent_dark_templar_frame << "," << result.opponent_mutalisk_frame << "," << result.opponent_lurker_frame << ","
			<< (result.is_win ? 1 : 0) << "\n";
		}
	}
}

std::string ResultStore::determine_opponent_name()
{
	if (Broodwar->enemy()->getType() != PlayerTypes::Computer) {
		return Broodwar->enemy()->getName();
	} else {
		return kComputerPlayerName;
	}
}

int ResultStore::determine_start_positions()
{
	return base_state.start_base_count();
}

std::string ResultStore::determine_map_name()
{
	return Broodwar->mapFileName();
}

int ResultStore::determine_start_clock_position()
{
	return determine_clock_position(base_state.start_base()->Center());
}

int ResultStore::determine_opponent_clock_position()
{
	int result = -1;
	if (combat_estimation.enemy_start_base() != nullptr) {
		result = determine_clock_position(combat_estimation.enemy_start_base()->Center());
	} else {
		Position position = combat_estimation.enemy_start_position();
		if (position.isValid()) {
			result = determine_clock_position(position);
		}
	}
	return result;
}

int ResultStore::determine_clock_position(Position position)
{
	const auto transform = [](int value,int max){
		double s = double(value) / double(max);
		return 2.0 * s - 1.0;
	};
	double x = transform(position.x, 32 * Broodwar->mapWidth());
	double y = transform(position.y, 32 * Broodwar->mapHeight());
	double theta = std::atan2(x, -y);
	const double part_angle = 2.0 * M_PI / 12.0;
	theta -= (part_angle / 2.0);
	if (theta < 0.0) {
		theta += (2.0 * M_PI);
	}
	return 1 + int(theta / (2.0 * M_PI / 12.0));
}

int ResultStore::determine_opponent_dark_templar_frame()
{
	int result = -1;
	if (opponent_model.dark_templar_frame() >= 0) {
		int min_distance = INT_MAX;
		for (auto& base : combat_estimation.possible_enemy_start_bases()) {
			int distance = ground_distance(opponent_model.dark_templar_position(), base->Center());
			if (distance > 0) min_distance = std::min(min_distance, distance);
		}
		if (min_distance < INT_MAX) {
			result = opponent_model.dark_templar_frame() - int(min_distance / UnitTypes::Protoss_Dark_Templar.topSpeed() + 0.5);
		}
	}
	return result;
}

int ResultStore::determine_opponent_mutalisk_frame()
{
	int result = -1;
	if (opponent_model.mutalisk_frame() >= 0) {
		int min_distance = INT_MAX;
		for (auto& base : combat_estimation.possible_enemy_start_bases()) {
			int distance = opponent_model.mutalisk_position().getApproxDistance(base->Center());
			min_distance = std::min(min_distance, distance);
		}
		if (min_distance < INT_MAX) {
			result = opponent_model.mutalisk_frame() - int(min_distance / UnitTypes::Zerg_Mutalisk.topSpeed() + 0.5);
		}
	}
	return result;
}

int ResultStore::determine_opponent_lurker_frame()
{
	int result = -1;
	if (opponent_model.lurker_frame() >= 0) {
		result = opponent_model.lurker_frame();
	}
	return result;
}

int ResultStore::minimum_historical_value(std::function<int(const Result&)> value_function,int default_value,size_t min_count,size_t max_count)
{
	int result;
	
	if (results_.size() >= min_count) {
		result = INT_MAX;
		size_t count = 0;
		for (auto it = results_.rbegin(); it != results_.rend(); ++it) {
			if (count >= max_count) break;
			result = std::min(result, value_function(*it));
			count++;
		}
	} else {
		result = default_value;
	}
	
	return result;
}

bool ResultStore::historical_exists(std::function<bool(const Result&)> predicate_function,size_t max_count)
{
	size_t count = 0;
	for (auto it = results_.rbegin(); it != results_.rend(); ++it) {
		if (count++ >= max_count) break;
		if (predicate_function(*it)) return true;
	}
	return false;
}

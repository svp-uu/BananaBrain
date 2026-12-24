#pragma once

struct CompareUnitByID {
	bool operator()(const Unit& a,const Unit& b) const {
		return a->getID() < b->getID();
	}
};

struct DPF
{
	DPF() : shield(0.0), hp(0.0) {}
	DPF(double shield,double hp) : shield(shield), hp(hp) {}
	
	double shield;
	double hp;
	
	DPF operator+(const DPF& o) const {
		return DPF(shield + o.shield, hp + o.hp);
	}
	
	DPF& operator+=(const DPF& o) {
		shield += o.shield;
		hp += o.hp;
		return *this;
	}
	
	operator bool() const {
		return shield > 0.0 && hp > 0.0;
	}
};

struct InformationUnit;

std::unordered_set<TilePosition> creep_spread(UnitType type,Position position);
Position center_position_for(UnitType unit_type,TilePosition tile_position);
int max_unit_dimension(UnitType type);
bool unit_has_pending_command(Unit unit,UnitCommandType command_type);
bool unit_has_target(Unit unit,Position target);
bool unit_has_target(Unit unit,Unit target);
bool not_incomplete(Unit unit);
bool not_cloaked(Unit unit);
bool is_disabled(Unit unit);
bool is_inside_bunker(Unit unit);
bool can_attack(Unit attacking_unit);
bool can_attack(Unit attacking_unit,bool defender_flying);
bool can_attack(UnitType attacking_unit_type,bool defender_flying);
bool can_attack(Unit attacking_unit,Unit defending_unit);
bool can_attack_in_range(Unit attacking_unit,Unit defending_unit,int margin=0);
bool can_attack_in_range_at_positions(Unit attacking_unit,Position attacking_position,Unit defending_unit,Position defending_position);
bool can_attack_in_range_at_positions(UnitType attacking_unit_type,Position attacking_position,Player attacking_player,UnitType defending_unit_type,Position defending_position,int margin=0);
bool can_attack_in_range_with_prediction(Unit attacking_unit,Unit defending_unit);
bool can_attack_in_range_at_position_with_prediction(Unit attacking_unit,Position attacking_position,Unit defending_unit);
bool is_melee(UnitType unit_type);
bool is_melee_or_worker(UnitType unit_type);
bool is_siege_tank(UnitType unit_type);
bool is_stimmable(UnitType unit_type);
bool is_suicidal(UnitType unit_type);
bool is_spellcaster(UnitType unit_type);
bool is_zerg_healing(UnitType unit_type);
bool is_low_priority_target(Unit unit);
bool is_undamaged(Unit unit);
bool is_less_than_half_damaged(Unit unit);
bool is_hp_undamaged(Unit unit);
bool is_on_cooldown(Unit unit,bool flying);
bool is_running_away(Unit combat_unit,Unit enemy_unit);
bool is_facing(Unit combat_unit,Unit enemy_unit);
double hitpoint_fraction(Unit unit);
int turn_frames_needed(Unit unit,Unit target_unit);
int offense_max_range(UnitType attacking_unit_type,Player attacking_player,bool defender_flying);
int offense_max_range(Unit attacking_unit,bool defender_flying);
int weapon_min_range(UnitType attacking_unit_type);
int weapon_min_range(Unit attacking_unit);
int weapon_max_range(WeaponType weapon_type,Player player);
int weapon_max_range(UnitType attacking_unit_type,Player attacking_player,bool defender_flying);
int weapon_max_range(Unit attacking_unit,bool defender_flying);
double top_speed(UnitType unit_type,Player player);
int sight_range(UnitType unit_type,Player player);
DPF calculate_damage_per_frame(Unit source,Unit destination);
DPF calculate_damage_per_frame(UnitType source_type,Player source_player,UnitType destination_type,Player destination_player,int source_bunker_marines_loaded=0);
double calculate_frames_to_live(Unit unit);
double calculate_frames_to_live(Unit unit,const std::vector<Unit> enemy_units);
double calculate_repair_hitpoints_per_frame(UnitType type);
Position predict_position(Unit unit);
Position predict_position(Unit unit,int frames);
int building_extra_frames(UnitType type);
int estimate_building_start_frame_based_on_hit_points(Unit unit);
std::vector<const InformationUnit*> colliding_units_sorted(Unit unit,Position position);
bool check_unit_collision(Unit unit,Position position,const InformationUnit* other_unit,int unit_margin=0);
bool check_collision(Unit unit,UnitType type,Position position,int unit_margin=0);
bool check_collision(Unit unit,Position position,int unit_margin=0);
bool done_or_in_progress(UpgradeType upgrade_type,int level=1);
bool done_or_in_progress(TechType tech_type);
void random_move(Unit unit);
void unit_move(Unit unit,Position position);
void unit_attack(Unit unit,Unit target);
void unit_right_click(Unit unit,Unit target);

class DamageModel
{
public:
	DamageModel(UnitType type,Player player,int count=1);
	DamageModel(Unit target);
	void apply_damage(Unit source_unit,int damage_divisor=1);
	void apply_damage(UnitType source_type,Player source_player,int source_bunker_marines_loaded=0,int damage_divisor=1);
	void apply_damage_for_frames(UnitType source_type,Player source_player,int frames,int source_bunker_marines_loaded=0);
	
	double shields() const { return shields_; }
	double hp() const { return hp_; }
	double shields_lost() const { return initial_shields_ - shields_; }
	double hp_lost() const { return initial_hp_ - hp_; }
	bool is_dead() const { return hp_ <= 0.0; }
	
private:
	double initial_shields_;
	double initial_hp_;
	double shields_;
	double hp_;
	int shield_armor_;
	int armor_;
	UnitSizeType size_;
	bool flying_;
};

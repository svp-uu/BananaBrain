#pragma once

void draw_diamond_map(Position position,int size,Color color);
void draw_filled_diamond_map(Position position,int size,Color color);
void draw_cross_map(Position position,int size,Color color);
bool building_visible(UnitType building_type,TilePosition tile_position);
bool building_explored(UnitType building_type,TilePosition tile_position);
const BWEM::Area* area_at(Position position);
const BWEM::Area* area_at(WalkPosition walk_position);
bool has_area(Position position);
bool has_area(WalkPosition walk_position);
bool resources_explored(const BWEM::Base* base);
bool walkable_line(WalkPosition a,WalkPosition b);
Position chokepoint_center(const BWEM::ChokePoint* cp);
std::pair<WalkPosition,WalkPosition> chokepoint_ends(const BWEM::ChokePoint* cp);
int chokepoint_width(const BWEM::ChokePoint* cp);
int chokepoint_distance(const BWEM::ChokePoint* choke,Position position);
int ground_height(Position position);
int distance_to_terrain(WalkPosition walk_position);
int distance_to_terrain(Position position);
int ground_distance(Position a,Position b);
int ground_distance_to_bwcircle(Position center,int radius,Position other_position);
bool check_terrain_collision(UnitType type,Position position);
void bwem_handle_destroy_safe(Unit unit);
int bwem_max_altitude();

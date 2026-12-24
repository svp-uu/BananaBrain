#include "BananaBrain.h"

Position center_position(WalkPosition walk_position)
{
	return Position(walk_position) + Position(4, 4);
}

Position center_position(TilePosition tile_position)
{
	return Position(tile_position) + Position(16, 16);
}

Position lever(Position a,Position b,double t)
{
	double s = 1.0 - t;
	double x = s * a.x + t * b.x;
	double y = s * a.y + t * b.y;
	return Position(int(x + 0.5), int(y + 0.5));
}

Position scale_line_segment(Position a,Position b,int requested_length)
{
	return lever(a, b, double(requested_length) / a.getDistance(b));
}

int line_segment_length_within_circle(Position a,Position b,Position center,int radius)
{
	return line_segment_length_within_circle(a - center, b - center, radius);
}

int line_segment_length_within_circle(Position a,Position b,int radius)
{
	double dx = b.x - a.x;
	double dy = b.y - a.y;
	double dr2 = dx * dx + dy * dy;
	double D = a.x * b.y - b.x * a.y;
	double delta = radius * radius * dr2 - D * D;
	int result = 0;
	if (delta > 0) {
		int sgn_dy = dy < 0 ? -1 : 1;
		double delta_sqrt = std::sqrt(double(delta));
		double x1 = (D * dy + sgn_dy * dx * delta_sqrt) / dr2;
		double y1 = (-D * dx + std::abs(dy) * delta_sqrt) / dr2;
		double x2 = (D * dy - sgn_dy * dx * delta_sqrt) / dr2;
		double y2 = (-D * dx - std::abs(dy) * delta_sqrt) / dr2;
		double t1;
		double t2;
		if (std::abs(dx) > std::abs(dy)) {
			t1 = (x1 - a.x) / dx;
			t2 = (x2 - a.x) / dx;
		} else {
			t1 = (y1 - a.y) / dy;
			t2 = (y2 - a.y) / dy;
		}
		t1 = clamp(0.0, t1, 1.0);
		t2 = clamp(0.0, t2, 1.0);
		x1 = (1.0 - t1) * a.x + t1 * b.x;
		y1 = (1.0 - t1) * a.y + t1 * b.y;
		x2 = (1.0 - t2) * a.x + t2 * b.x;
		y2 = (1.0 - t2) * a.y + t2 * b.y;
		double xx = x1 - x2;
		double yy = y1 - y2;
		double length = std::sqrt(xx * xx + yy * yy);
		result = int(length + 0.5);
	}
	return result;
}

Position rotate_around(Position center,Position position,double angle)
{
	double x_in = position.x - center.x;
	double y_in = position.y - center.y;
	double c = cos(angle);
	double s = sin(angle);
	double x_out = x_in * c - y_in * s;
	double y_out = x_in * s + y_in * c;
	return Position{ center.x + int(x_out + 0.5), center.y + int(y_out + 0.5) };
}

int point_to_line_segment_distance(Position a,Position b,Position x)
{
	Position ax = x - a;
	Position ab = b - a;
	int dot = ax.x * ab.x + ax.y * ab.y;
	int len_sq = ab.x * ab.x + ab.y * ab.y;
	double param = -1.0;
	if (len_sq > 0) param = double(dot) / double(len_sq);
	Position c;
	if (param <= 0.0) {
		c = a;
	} else if (param >= 1.0) {
		c = b;
	} else {
		c.x = int(a.x + param * ab.x + 0.5);
		c.y = int(a.y + param * ab.y + 0.5);
	}
	return int(x.getDistance(c) + 0.5);
}

double distance_to_bwcircle(Position delta,int radius)
{
	double distance = INFINITY;
	if (delta.isValid()) {
		int dx = std::abs(delta.x);
		int dy = std::abs(delta.y);
		double l = std::min(dx, dy);
		double h = std::max(dx, dy);
		
		double r = radius;
		double q = 0.25 * radius;
		double d = kBWCircle45DegreesFactor * radius;
		
		bool outside = (h > radius || l * (r - d) + h * (d - q) > d * (r - q));
		if (outside) {
			bool l1 = (l * (d - q) + h * (d - r) <= q * (d - q) + r * (d - r));
			bool l2 = (l <= q);
			bool l3 = (l * (d - q) + h * (d - r) <= d * (2 * d - q - r));
			if (l2) {
				distance = h - radius;
			} else if (l1) {
				distance = std::sqrt((l - q) * (l - q) + (h - r) * (h - r));
			} else if (l3) {
				distance = (l * (r - d) + h * (d - q) - (r * d - q * d)) / std::sqrt((r - d) * (r - d) + (d - q) * (d - q));
			} else {
				distance = std::sqrt((l - d) * (l - d) + (h - d) * (h - d));
			}
		} else {
			double distance1 = h - radius;
			double distance2 = (l * (r - d) + h * (d - q) - (r * d - q * d)) / std::sqrt((r - d) * (r - d) + (d - q) * (d - q));
			distance = std::max(distance1, distance2);
		}
	}
	return distance;
}

double distance_to_square(Position delta,int half_side)
{
	double distance = INFINITY;
	if (delta.isValid()) {
		double dx = std::abs(delta.x) - half_side;
		double dy = std::abs(delta.y) - half_side;
		if (dx > 0.0 && dy > 0.0) {
			distance = std::sqrt(dx * dx + dy * dy);
		} else if (std::abs(dx) <= std::abs(dy)) {
			distance = dx;
		} else {
			distance = dy;
		}
	}
	return distance;
}

int chebyshev_distance(Position a,Position b)
{
	return chebyshev_norm(a - b);
}

int chebyshev_norm(Position delta)
{
	return std::max(std::abs(delta.x), std::abs(delta.y));
}

Position edge_position(UnitType unit_type,Position unit_position,Position other_position)
{
	return Position(clamp(unit_position.x - unit_type.dimensionLeft(), other_position.x, unit_position.x + unit_type.dimensionRight()),
						clamp(unit_position.y - unit_type.dimensionUp(), other_position.y, unit_position.y + unit_type.dimensionDown()));
}

Position edge_to_point_delta(UnitType unit_type,Position unit_position,Position other_position)
{
	if (!unit_position.isValid() || !other_position.isValid()) return Positions::None;
	
	int left = unit_position.x - unit_type.dimensionLeft();
	int top = unit_position.y - unit_type.dimensionUp();
	int right = unit_position.x + unit_type.dimensionRight() + 1;	// @ Why the +1's? Does not seem logical, check this
	int bottom = unit_position.y + unit_type.dimensionDown() + 1;
	
	int x_dist = left - other_position.x;
	if (x_dist < 0) x_dist = std::max(0, other_position.x - right);
	
	int y_dist = top - other_position.y;
	if (y_dist < 0) y_dist = std::max(0, other_position.y - bottom);
	
	return Position{x_dist, y_dist};
}

int calculate_distance(UnitType unit_type,Position unit_position,Position other_position)
{
	if (!unit_position.isValid() || !other_position.isValid()) return std::numeric_limits<int>::max();
	return Position{0, 0}.getApproxDistance(edge_to_point_delta(unit_type, unit_position, other_position));
}

Position edge_to_edge_delta(UnitType unit_type1,Position unit_position1,UnitType unit_type2,Position unit_position2)
{
	if (!unit_position1.isValid() || !unit_position2.isValid()) return Positions::None;
	
	int left = unit_position2.x - unit_type2.dimensionLeft() - 1;
	int top = unit_position2.y - unit_type2.dimensionUp() - 1;
	int right = unit_position2.x + unit_type2.dimensionRight() + 1;
	int bottom = unit_position2.y + unit_type2.dimensionDown() + 1;
	
	int x_dist = unit_position1.x - unit_type1.dimensionLeft() - right;
	if (x_dist < 0) x_dist = std::max(0, left - unit_position1.x - unit_type1.dimensionRight());
	
	int y_dist = unit_position1.y - unit_type1.dimensionUp() - bottom;
	if (y_dist < 0) y_dist = std::max(0, top - unit_position1.y - unit_type1.dimensionDown());
	
	return Position(x_dist, y_dist);
}

int calculate_distance(UnitType unit_type1,Position unit_position1,UnitType unit_type2,Position unit_position2)
{
	if (!unit_position1.isValid() || !unit_position2.isValid()) return std::numeric_limits<int>::max();
	return Position{0, 0}.getApproxDistance(edge_to_edge_delta(unit_type1, unit_position1, unit_type2, unit_position2));
}

int manhattan_distance(TilePosition a,TilePosition b)
{
	return abs(a.x - b.x) + abs(a.y - b.y);
}

Rect::Rect(WalkPosition walk_position)
{
	left = walk_position.x * 8;
	right = left + 7;
	top = walk_position.y * 8;
	bottom = top + 7;
}

Rect::Rect(UnitType type,Position position)
{
	left = position.x - type.dimensionLeft();
	top = position.y - type.dimensionUp();
	right = position.x + type.dimensionRight();
	bottom = position.y + type.dimensionDown();
}

Rect::Rect(UnitType type,TilePosition tile_position,bool tile_size)
{
	if (!tile_size) {
		Position position = center_position_for(type, tile_position);
		left = position.x - type.dimensionLeft();
		top = position.y - type.dimensionUp();
		right = position.x + type.dimensionRight();
		bottom = position.y + type.dimensionDown();
	} else {
		Position position(tile_position);
		left = position.x;
		top = position.y;
		right = left + 32 * type.tileWidth() - 1;
		bottom = top + 32 * type.tileHeight() - 1;
	}
}

bool Rect::is_inside(Position position) const
{
	return (position.x >= left && position.x <= right &&
			position.y >= top && position.y <= bottom);
}

bool Rect::overlaps(const Rect& o) const
{
	return (ranges_overlap(left, right, o.left, o.right) &&
			ranges_overlap(top, bottom, o.top, o.bottom));
}

int Rect::distance(const Rect& o) const
{
	const auto component_distance = [](int a1,int a2,int b1,int b2) {
		if (a2 < b1) return b1 - a2 - 1;
		else if (a1 > b2) return b2 - a1 - 1;
		else return 0;
	};
	
	int dx = component_distance(left, right, o.left, o.right);
	int dy = component_distance(top, bottom, o.top, o.bottom);
	return Positions::Origin.getApproxDistance(Position{dx, dy});
}

void Rect::draw(Color color) const
{
	Broodwar->drawBoxMap(left, top, right + 1, bottom + 1, color);
}

void Rect::inset(int d)
{
	left += d;
	top += d;
	right -= d;
	bottom -= d;
}

bool Rect::in_range(int value,int low,int high)
{
	return value >= low && value <= high;
}

bool Rect::ranges_overlap(int low1,int high1,int low2,int high2)
{
	return in_range(low1, low2, high2) || in_range(high1, low2, high2) || in_range(low2, low1, high1) || in_range(high2, low1, high1);
}

Gap::Gap(const BWEM::ChokePoint* chokepoint)
{
	auto[wa, wb] = chokepoint_ends(chokepoint);
	
	if (wa.y == wb.y) {
		type_ = Type::Horizontal;
		if (wa.x > wb.x) std::swap(wa, wb);
		a_ = Position{ wa.x * 8, wa.y * 8 };
		b_ = Position{ wb.x * 8 + 7, wb.y * 8 + 7 };
	} else if (wa.x == wb.x) {
		type_ = Type::Vertical;
		if (wa.y > wb.y) std::swap(wa, wb);
		a_ = Position{ wa.x * 8, wa.y * 8 };
		b_ = { wb.x * 8 + 7, wb.y * 8 + 7 };
	} else {
		const auto pos = [](int c,int c_other){
			return c < c_other ? c * 8 : c * 8 + 7;
		};
		type_ = Type::Diagonal;
		a_ = Position{ pos(wa.x, wb.x), pos(wa.y, wb.y) };
		b_ = Position{ pos(wb.x, wa.x), pos(wb.y, wa.y) };
	}
}

Gap::Gap(const Rect& rect1,const Rect& rect2)
{
	const auto classify_interval = [](int a1,int a2,int b1,int b2) {
		if (a2 < b1) return -1;
		else if (a1 > b2) return 1;
		else return 0;
	};
	
	int h = classify_interval(rect1.left, rect1.right, rect2.left, rect2.right);
	int x1;
	int x2;
	if (h != 0) {
		x1 = (h < 0) ? rect1.right + 1 : rect1.left - 1;
		x2 = (h < 0) ? rect2.left - 1 : rect2.right + 1;
	} else {
		x1 = std::max(rect1.left, rect2.left);
		x2 = std::min(rect1.right, rect2.right);
	}
	bool h_none = (h < 0 && x1 > x2) || (h > 0 && x1 < x2);
	
	int v = classify_interval(rect1.top, rect1.bottom, rect2.top, rect2.bottom);
	int y1;
	int y2;
	if (v != 0) {
		y1 = (v < 0) ? rect1.bottom + 1 : rect1.top - 1;
		y2 = (v < 0) ? rect2.top - 1 : rect2.bottom + 1;
	} else {
		y1 = std::max(rect1.top, rect2.top);
		y2 = std::min(rect1.bottom, rect2.bottom);
	}
	bool v_none = (v < 0 && y1 > y2) || (v > 0 && y1 < y2);
	
	if (h == 0 && v == 0) type_ = Type::Invalid;
	else if (h != 0 && v != 0) type_ = (h_none && v_none) ? Type::None : Type::Diagonal;
	else if (h != 0) type_ = h_none ? Type::None : Type::Horizontal;
	else if (v != 0) type_ = v_none ? Type::None : Type::Vertical;
	else type_ = Type::Invalid;
	
	a_ = Position{x1, y1};
	b_ = Position{x2, y2};
}

int Gap::size() const
{
	switch (type_) {
		case Type::None:
			return 0;
		case Type::Horizontal:
			return std::abs(b_.x - a_.x) + 1;
		case Type::Vertical:
			return std::abs(b_.y - a_.y) + 1;
		case Type::Diagonal:
			return std::max(std::abs(b_.x - a_.x), std::abs(b_.y - a_.y)) + 1;
		default:
			return INT_MAX;
	}
}

bool Gap::fits_through(UnitType unit_type) const
{
	switch (type_) {
		case Type::None:
			return false;
		case Type::Horizontal:
			return std::abs(b_.x - a_.x) > unit_type.width();
		case Type::Vertical:
			return std::abs(b_.y - a_.y) > unit_type.height();
		case Type::Diagonal:
			return std::abs(b_.x - a_.x) > unit_type.width() || std::abs(b_.y - a_.y) > unit_type.height();
		default:
			return false;
	}
}

std::vector<Position> Gap::block_positions(UnitType unit_type,UnitType tight_for_unit_type) const
{
	std::vector<Position> result;
	
	const auto horizontal_count = [&](){
		int w = std::abs(b_.x - a_.x) + 1;
		int u = unit_type.width();
		int t = tight_for_unit_type.width() - 1;
		return (w + u - 1) / (u + t);
	};
	
	const auto horizontal_block_positions = [&](){
		int n = horizontal_count();
		int current = std::min(a_.x, b_.x);
		int gap_left = std::abs(b_.x - a_.x) + 1 - n * unit_type.width();
		int y = (a_.y + b_.y) / 2;
		for (int i = n; i > 0; i--) {
			int gap = gap_left / (i + 1);
			current += gap;
			gap_left -= gap;
			result.push_back(Position{ current + unit_type.dimensionLeft(), y });
			current += unit_type.width();
		}
	};
	
	const auto vertical_count = [&](){
		int h = std::abs(b_.y - a_.y) + 1;
		int u = unit_type.height();
		int t = tight_for_unit_type.height() - 1;
		return (h + u - 1) / (u + t);
	};
	
	const auto vertical_block_positions = [&](){
		int n = vertical_count();
		int current = std::min(a_.y, b_.y);
		int gap_left = std::abs(b_.y - a_.y) + 1 - n * unit_type.height();
		int x = (a_.x + b_.x) / 2;
		for (int i = n; i > 0; i--) {
			int gap = gap_left / (i + 1);
			current += gap;
			gap_left -= gap;
			result.push_back(Position{ x, current + unit_type.dimensionUp() });
			current += unit_type.height();
		}
	};
	
	switch (type_) {
		case Type::Horizontal:
			horizontal_block_positions();
			break;
		case Type::Vertical:
			vertical_block_positions();
			break;
		case Type::Diagonal: {
			int nh = horizontal_count();
			int nv = vertical_count();
			int x0 = a_.x;
			int x1 = b_.x;
			int y0 = a_.y;
			int y1 = b_.y;
			if (nh >= nv) {
				horizontal_block_positions();
				if (std::abs(y0 - y1) >= unit_type.width()) {
					for (auto& position : result) {
						double t = double(position.x - x0) / double(x1 - x0);
						position.y = int(y0 + t * (y1 - y0) + 0.5);
					}
				}
			} else {
				vertical_block_positions();
				if (std::abs(x0 - y1) >= unit_type.height()) {
					for (auto& position : result) {
						double t = double(position.y - y0) / double(y1 - y0);
						position.x = int(x0 + t * (x1 - x0) + 0.5);
					}
				}
			}
			break; }
		default:
			break;
	}
	
	return result;
}

std::vector<Position> Gap::block_positions(const std::vector<UnitType>& unit_types,UnitType tight_for_unit_type,bool use_minimum_number_of_units,bool require_block) const
{
	std::vector<Position> result;
	
	switch (type_) {
		case Type::Horizontal: {
			HorizontalPlacer horizontal_placer(a_, b_, unit_types, tight_for_unit_type, use_minimum_number_of_units);
			if (!require_block || horizontal_placer.is_blocked()) {
				horizontal_placer.place(result);
			}
			break; }
		case Type::Vertical: {
			VerticalPlacer vertical_placer(a_, b_, unit_types, tight_for_unit_type, use_minimum_number_of_units);
			if (!require_block || vertical_placer.is_blocked()) {
				vertical_placer.place(result);
			}
			break; }
		case Type::Diagonal: {
			HorizontalPlacer horizontal_placer(a_, b_, unit_types, tight_for_unit_type, use_minimum_number_of_units);
			VerticalPlacer vertical_placer(a_, b_, unit_types, tight_for_unit_type, use_minimum_number_of_units);
			if (!require_block || (horizontal_placer.is_blocked() && vertical_placer.is_blocked())) {
				if (horizontal_placer.n() > vertical_placer.n()) {
					horizontal_placer.place(result);
					for (auto& position : result) {
						double t = double(position.x - a_.x) / double(b_.x - a_.x);
						position.y = int(a_.y + t * (b_.y - a_.y) + 0.5);
					}
				} else {
					vertical_placer.place(result);
					for (auto& position : result) {
						double t = double(position.y - a_.y) / double(b_.y - a_.y);
						position.x = int(a_.x + t * (b_.x - a_.x) + 0.5);
					}
				}
			}
			break; }
		default:
			break;
	}
	
	return result;
}

std::pair<Position,Position> Gap::line() const
{
	switch (type_) {
		case Type::Horizontal: {
			int y = (a_.y + b_.y) / 2;
			return std::make_pair(Position(a_.x, y), Position(b_.x, y));
		}
		case Type::Vertical: {
			int x = (a_.x + b_.x) / 2;
			return std::make_pair(Position(x, a_.y), Position(x, b_.y));
		}
		case Type::Diagonal:
			return std::make_pair(a_, b_);
		default:
			return std::make_pair(Positions::None, Positions::None);
	}
}

void Gap::draw_box(Color color) const
{
	if (type_ == Type::None || type_ == Type::Invalid) return;
	Broodwar->drawLineMap(a_.x, a_.y, b_.x, a_.y, color);
	Broodwar->drawLineMap(a_.x, b_.y, b_.x, b_.y, color);
	Broodwar->drawLineMap(a_.x, a_.y, a_.x, b_.y, color);
	Broodwar->drawLineMap(b_.x, a_.y, b_.x, b_.y, color);
	draw_line(color);
}

void Gap::draw_line(Color color) const
{
	if (type_ == Type::None || type_ == Type::Invalid) return;
	auto line_val = line();
	if (line_val.first.isValid()) Broodwar->drawLineMap(line_val.first, line_val.second, color);
}

Gap::Placer::Placer(int a,int b,int middle,const std::vector<UnitType>& unit_types,int tight_dimension) : a_(a), b_(b), middle_(middle), unit_types_(unit_types), tight_dimension_(tight_dimension)
{
}

void Gap::Placer::init(bool use_minimum_number_of_units)
{
	int l = std::abs(b_ - a_) + 1;
	for (UnitType unit_type : unit_types_) {
		if (use_minimum_number_of_units && s_ + (n_ * 1) * (tight_dimension_ - 1) >= l) break;
		int s2 = s_ + unit_type_dimension(unit_type);
		if (s2 > l) break;
		s_ = s2;
		n_++;
	}
}

bool Gap::Placer::is_blocked()
{
	return determine_initial_gap_left() <= (n_ + 1) * (tight_dimension_ - 1);
}

void Gap::Placer::place(std::vector<Position>& result)
{
	int current = std::min(a_, b_);
	int gap_left = determine_initial_gap_left();
	for (int i = n_; i > 0; i--) {
		int gap = gap_left / (i + 1);
		current += gap;
		gap_left -= gap;
		UnitType unit_type = unit_types_[n_ - i];
		add_result(result, current, unit_type);
		current += unit_type_dimension(unit_type);
	}
	if (a_ > b_) std::reverse(result.begin(), result.end());
}

int Gap::Placer::determine_initial_gap_left()
{
	return std::abs(b_ - a_) + 1 - s_;
}

Gap::HorizontalPlacer::HorizontalPlacer(Position a,Position b,const std::vector<UnitType>& unit_types,UnitType tight_for_unit_type,bool use_minimum_number_of_units) : Placer(a.x, b.x, (a.y + b.y) / 2, unit_types, tight_for_unit_type.width())
{
	init(use_minimum_number_of_units);
}

int Gap::HorizontalPlacer::unit_type_dimension(UnitType unit_type)
{
	return unit_type.width();
}

void Gap::HorizontalPlacer::add_result(std::vector<Position>& result,int current,UnitType unit_type)
{
	result.push_back(Position{ current + unit_type.dimensionLeft(), middle_ });
}

Gap::VerticalPlacer::VerticalPlacer(Position a,Position b,const std::vector<UnitType>& unit_types,UnitType tight_for_unit_type,bool use_minimum_number_of_units) : Placer(a.y, b.y, (a.x + b.x) / 2, unit_types, tight_for_unit_type.height())
{
	init(use_minimum_number_of_units);
}

int Gap::VerticalPlacer::unit_type_dimension(UnitType unit_type)
{
	return unit_type.height();
}

void Gap::VerticalPlacer::add_result(std::vector<Position>& result,int current,UnitType unit_type)
{
	result.push_back(Position{ middle_, current + unit_type.dimensionLeft() });
}

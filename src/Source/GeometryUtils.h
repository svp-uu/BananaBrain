#pragma once

static constexpr double kBWCircle45DegreesFactor = 0.76316715428287563;

Position center_position(WalkPosition walk_position);
Position center_position(TilePosition tile_position);
Position lever(Position a,Position b,double t);
Position scale_line_segment(Position a,Position b,int requested_length);
int line_segment_length_within_circle(Position a,Position b,Position center,int radius);
int line_segment_length_within_circle(Position a,Position b,int radius);
Position rotate_around(Position center,Position position,double angle);
int point_to_line_segment_distance(Position a,Position b,Position x);
double distance_to_bwcircle(Position delta,int radius);
double distance_to_square(Position delta,int half_side);
int chebyshev_distance(Position a,Position b);
int chebyshev_norm(Position delta);
Position edge_position(UnitType unit_type,Position unit_position,Position other_position);
Position edge_to_point_delta(UnitType unit_type,Position unit_position,Position other_position);
int calculate_distance(UnitType unit_type,Position unit_position,Position other_position);
Position edge_to_edge_delta(UnitType unit_type1,Position unit_position1,UnitType unit_type2,Position unit_position2);
int calculate_distance(UnitType unit_type1,Position unit_position1,UnitType unit_type2,Position unit_position2);
int manhattan_distance(TilePosition a,TilePosition b);

template <typename InsidePred,typename SetFunc>
void floodfill(int xstart,int ystart,const InsidePred& inside,const SetFunc& set)
{
	if (!inside(xstart, ystart)) return;
	
	std::queue<std::pair<int,int>> queue;
	queue.emplace(xstart, ystart);
	
	const auto scan = [&](int lx,int rx,int y){
		bool span_added = false;
		for (int x = lx; x <= rx; x++) {
			if (!inside(x, y)) {
				span_added = false;
			} else if (!span_added) {
				queue.emplace(x, y);
				span_added = true;
			}
		}
	};
	
	while (!queue.empty()) {
		auto [x,y] = queue.front();
		queue.pop();
		int lx = x;
		while (inside(lx - 1, y)) {
			set(lx - 1, y);
			lx--;
		}
		while (inside(x, y)) {
			set(x, y);
			x++;
		}
		scan(lx, x - 1, y + 1);
		scan(lx, x - 1, y - 1);
	}
}

struct Rect
{
	int left;
	int top;
	int right;
	int bottom;
	
	Rect(int left,int top,int right,int bottom) : left(left), top(top), right(right), bottom(bottom) {}
	Rect(Position top_left,Position bottom_right) : left(top_left.x), top(top_left.y), right(bottom_right.x), bottom(bottom_right.y) {}
	Rect(WalkPosition walk_position);
	Rect(UnitType type,Position position);
	Rect(UnitType type,TilePosition tile_position,bool tile_size=false);
	
	Position top_left() const { return Position(left, top); }
	Position bottom_right() const { return Position(right, bottom); }
	
	bool is_inside(Position position) const;
	bool overlaps(const Rect& o) const;
	int distance(const Rect& o) const;
	
	void draw(Color color) const;
	
	void inset(int d);
	
private:
	static bool in_range(int value,int low,int high);
	static bool ranges_overlap(int low1,int high1,int low2,int high2);
};

template <typename T>
class Line
{
public:
	Line(T a,T b) : a_(a), b_(b) {
		int w = std::abs(a.x - b.x);
		int h = std::abs(a.y - b.y);
		if (w >= h) {
			horizontal = true;
			if (a_.x > b_.x) std::swap(a_, b_);
		} else {
			horizontal = false;
			if (a_.y > b_.y) std::swap(a_, b_);
		}
	}
	T a() const { return a_; }
	T b() const { return b_; }
	
	class Iterator
	{
	public:
		Iterator(const Line& line,int pos) : line_(line), pos_(pos) {}
		Iterator& operator++() { pos_++; return *this; }
		T operator*() {
			if (line_.horizontal) {
				double t = double(pos_ - line_.a_.x) / double(line_.b_.x - line_.a_.x);
				return T(pos_, int(line_.a_.y + t * (line_.b_.y - line_.a_.y) + 0.5));
			} else {
				double t = double(pos_ - line_.a_.y) / double(line_.b_.y - line_.a_.y);
				return T(int(line_.a_.x + t * (line_.b_.x - line_.a_.x) + 0.5), pos_);
			}
		}
		bool operator==(const Iterator& o) const { return pos_ == o.pos_; }
		bool operator!=(const Iterator& o) const { return pos_ != o.pos_; }
	private:
		const Line& line_;
		int pos_;
	};
	
	Iterator begin() { return Iterator(*this, horizontal ? a_.x : a_.y); }
	Iterator end() { return Iterator(*this, (horizontal ? b_.x : b_.y) + 1); }
private:
	T a_;
	T b_;
	bool horizontal;
};

class Gap
{
public:
	enum class Type
	{
		Invalid,
		None,
		Horizontal,
		Vertical,
		Diagonal
	};
	
	Gap() : type_(Type::Invalid) {}
	Gap(const BWEM::ChokePoint* chokepoint);
	Gap(const Rect& rect1,const Rect& rect2);
	
	bool is_valid() const { return type_ != Type::Invalid; }
	Type type() const { return type_; }
	Position a() const { return a_; }
	Position b() const { return b_; }
	
	int size() const;
	bool fits_through(UnitType unit_type) const;
	std::vector<Position> block_positions(UnitType unit_type,UnitType tight_for_unit_type) const;
	std::vector<Position> block_positions(const std::vector<UnitType>& unit_types,UnitType tight_for_unit_type,bool use_minimum_number_of_units=false,bool require_block=true) const;
	std::pair<Position,Position> line() const;
	
	void draw_box(Color color) const;
	void draw_line(Color color) const;
private:
	Type type_;
	Position a_;
	Position b_;
	
	class Placer
	{
	public:
		Placer(int a,int b,int middle,const std::vector<UnitType>& unit_types,int tight_dimension);
		virtual ~Placer() {}
		bool is_blocked();
		void place(std::vector<Position>& result);
		int n() { return n_; }
		
	protected:
		void init(bool use_minimum_number_of_units);
		virtual int unit_type_dimension(UnitType unit_type) = 0;
		virtual void add_result(std::vector<Position>& result,int current,UnitType unit_type) = 0;
		
		int a_;
		int b_;
		int middle_;
		const std::vector<UnitType>& unit_types_;
		int tight_dimension_;
		int n_ = 0;
		int s_ = 0;
		
	private:
		int determine_initial_gap_left();
	};
	
	class HorizontalPlacer final : public Placer
	{
	public:
		HorizontalPlacer(Position a,Position b,const std::vector<UnitType>& unit_types,UnitType tight_for_unit_type,bool use_minimum_number_of_units);
	protected:
		virtual int unit_type_dimension(UnitType unit_type) override;
		virtual void add_result(std::vector<Position>& result,int current,UnitType unit_type) override;
	};
	
	class VerticalPlacer final : public Placer
	{
	public:
		VerticalPlacer(Position a,Position b,const std::vector<UnitType>& unit_types,UnitType tight_for_unit_type,bool use_minimum_number_of_units);
	protected:
		virtual int unit_type_dimension(UnitType unit_type) override;
		virtual void add_result(std::vector<Position>& result,int current,UnitType unit_type) override;
	};
};

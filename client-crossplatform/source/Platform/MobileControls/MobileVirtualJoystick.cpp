#include "Platform/MobileControls/MobileVirtualJoystick.h"

#include <cmath>

namespace platform
{
namespace mobile
{
	namespace
	{
		constexpr float kDegToRad = 0.017453292519943295f;
		constexpr float kRadToDeg = 57.29577951308232f;
		constexpr float kHitMarginScale = 1.15f;

		float ClampFloat(float value, float min_v, float max_v)
		{
			if (value < min_v)
			{
				return min_v;
			}
			if (value > max_v)
			{
				return max_v;
			}
			return value;
		}
	} // namespace

	MobileVirtualJoystick::MobileVirtualJoystick(const JoystickConfig& config)
		: config_(config)
		, anchor_x_(config.center_x)
		, anchor_y_(config.center_y)
		, current_x_(config.center_x)
		, current_y_(config.center_y)
	{
	}

	void MobileVirtualJoystick::SetConfig(const JoystickConfig& config)
	{
		config_ = config;
		if (!active_)
		{
			anchor_x_ = config_.center_x;
			anchor_y_ = config_.center_y;
			current_x_ = config_.center_x;
			current_y_ = config_.center_y;
		}
	}

	const JoystickConfig& MobileVirtualJoystick::GetConfig() const
	{
		return config_;
	}

	bool MobileVirtualJoystick::ContainsPoint(float x, float y) const
	{
		const float radius = config_.outer_radius * kHitMarginScale;
		if (radius <= 0.0f)
		{
			return false;
		}
		const float dx = x - config_.center_x;
		const float dy = y - config_.center_y;
		return (dx * dx + dy * dy) <= (radius * radius);
	}

	bool MobileVirtualJoystick::OnPointerDown(int32_t pointer_id, float x, float y)
	{
		if (pointer_id < 0 || active_)
		{
			return false;
		}
		active_ = true;
		pointer_id_ = pointer_id;
		anchor_x_ = config_.floating_anchor ? x : config_.center_x;
		anchor_y_ = config_.floating_anchor ? y : config_.center_y;
		current_x_ = x;
		current_y_ = y;
		has_last_emit_ = false;
		last_target_x_ = -1;
		last_target_y_ = -1;
		had_moved_since_down_ = false;
		pending_stop_ = false;
		return true;
	}

	bool MobileVirtualJoystick::OnPointerMove(int32_t pointer_id, float x, float y)
	{
		if (!active_ || pointer_id != pointer_id_)
		{
			return false;
		}
		current_x_ = x;
		current_y_ = y;
		return true;
	}

	bool MobileVirtualJoystick::OnPointerUp(int32_t pointer_id)
	{
		if (!active_ || pointer_id != pointer_id_)
		{
			return false;
		}
		const bool should_stop = had_moved_since_down_;
		Reset();
		pending_stop_ = should_stop;
		return true;
	}

	void MobileVirtualJoystick::Reset()
	{
		active_ = false;
		pointer_id_ = -1;
		anchor_x_ = config_.center_x;
		anchor_y_ = config_.center_y;
		current_x_ = config_.center_x;
		current_y_ = config_.center_y;
		has_last_emit_ = false;
		last_emit_time_ms_ = 0;
		last_emit_dir_x_ = 0.0f;
		last_emit_dir_y_ = 0.0f;
		last_target_x_ = -1;
		last_target_y_ = -1;
		had_moved_since_down_ = false;
		pending_stop_ = false;
	}

	bool MobileVirtualJoystick::IsActive() const
	{
		return active_;
	}

	int32_t MobileVirtualJoystick::GetPointerId() const
	{
		return pointer_id_;
	}

	bool MobileVirtualJoystick::ConsumePendingStop()
	{
		if (!pending_stop_)
		{
			return false;
		}
		pending_stop_ = false;
		return true;
	}

	void MobileVirtualJoystick::ProjectScreenToWorld(float screen_dx, float screen_dy, float camera_angle_z_deg, float* out_wx, float* out_wy)
	{
		// OpenGL camera applies R_z(CameraAngle[2]), so mapping screen (+right, +up)
		// back into world XY requires the inverse rotation R_z(-CameraAngle[2]).
		const float sx = screen_dx;
		const float sy = -screen_dy;
		const float phi = -camera_angle_z_deg * kDegToRad;
		const float c = std::cos(phi);
		const float s = std::sin(phi);
		*out_wx = sx * c - sy * s;
		*out_wy = sx * s + sy * c;
	}

	int MobileVirtualJoystick::ClampTile(int tile)
	{
		if (tile < 1)
		{
			return 1;
		}
		if (tile > 254)
		{
			return 254;
		}
		return tile;
	}

	JoystickOutput MobileVirtualJoystick::GetOutput(float camera_angle_z_deg) const
	{
		JoystickOutput out;
		out.active = active_;
		out.anchor_x = active_ ? anchor_x_ : config_.center_x;
		out.anchor_y = active_ ? anchor_y_ : config_.center_y;
		out.knob_x = out.anchor_x;
		out.knob_y = out.anchor_y;

		if (!active_ || config_.outer_radius <= 0.0f)
		{
			return out;
		}

		const float raw_dx = current_x_ - anchor_x_;
		const float raw_dy = current_y_ - anchor_y_;
		const float raw_dist = std::sqrt(raw_dx * raw_dx + raw_dy * raw_dy);
		const float clamped_dist = (raw_dist > config_.outer_radius) ? config_.outer_radius : raw_dist;

		if (raw_dist > 0.0001f)
		{
			const float nx = raw_dx / raw_dist;
			const float ny = raw_dy / raw_dist;
			out.knob_x = out.anchor_x + nx * clamped_dist;
			out.knob_y = out.anchor_y + ny * clamped_dist;

			const float raw_ratio = ClampFloat((raw_dist / config_.outer_radius) * config_.sensitivity, 0.0f, 1.0f);
			const float deadzone = ClampFloat(config_.deadzone_ratio, 0.0f, 0.9f);
			if (raw_ratio >= deadzone)
			{
				const float denom = 1.0f - deadzone;
				const float scaled_mag = (denom > 0.0001f) ? ClampFloat((raw_ratio - deadzone) / denom, 0.0f, 1.0f) : 1.0f;
				out.moving = true;
				out.magnitude = scaled_mag;
				out.screen_dx = nx * scaled_mag;
				out.screen_dy = ny * scaled_mag;
				ProjectScreenToWorld(nx, ny, camera_angle_z_deg, &out.world_dx, &out.world_dy);
			}
		}

		return out;
	}

	JoystickMoveTarget MobileVirtualJoystick::ComputeMoveTarget(
		int hero_tile_x,
		int hero_tile_y,
		bool hero_is_moving,
		float camera_angle_z_deg,
		int64_t now_ms,
		TileWalkablePredicate is_walkable,
		void* user_data)
	{
		JoystickMoveTarget result;
		const JoystickOutput out = GetOutput(camera_angle_z_deg);
		if (!out.active || !out.moving)
		{
			if (out.active && had_moved_since_down_)
			{
				pending_stop_ = true;
				had_moved_since_down_ = false;
				has_last_emit_ = false;
				last_target_x_ = -1;
				last_target_y_ = -1;
			}
			return result;
		}

		const float dir_len = std::sqrt(out.world_dx * out.world_dx + out.world_dy * out.world_dy);
		if (dir_len <= 0.0001f)
		{
			return result;
		}
		const float dir_x = out.world_dx / dir_len;
		const float dir_y = out.world_dy / dir_len;

		if (has_last_emit_ && hero_is_moving)
		{
			const int64_t elapsed = now_ms - last_emit_time_ms_;
			if (elapsed >= 0 && elapsed < config_.min_direction_reemit_ms)
			{
				return result;
			}
			const float dot = ClampFloat(dir_x * last_emit_dir_x_ + dir_y * last_emit_dir_y_, -1.0f, 1.0f);
			const float angle_diff_deg = std::acos(dot) * kRadToDeg;
			if (elapsed >= 0 && elapsed < config_.move_emit_interval_ms && angle_diff_deg < config_.direction_change_reemit_deg)
			{
				return result;
			}
		}

		const int min_steps = config_.step_tiles_min >= 1 ? config_.step_tiles_min : 1;
		const int max_steps = config_.step_tiles_max >= min_steps ? config_.step_tiles_max : min_steps;
		const int desired_steps = min_steps + static_cast<int>(std::lround(out.magnitude * static_cast<float>(max_steps - min_steps)));

		auto is_segment_walkable = [&](int tx, int ty) -> bool
		{
			if (is_walkable == nullptr)
			{
				return true;
			}
			const int dx = tx - hero_tile_x;
			const int dy = ty - hero_tile_y;
			const int adx = dx < 0 ? -dx : dx;
			const int ady = dy < 0 ? -dy : dy;
			const int steps = adx > ady ? adx : ady;
			if (steps <= 0)
			{
				return false;
			}
			for (int k = 1; k <= steps; ++k)
			{
				const float t = static_cast<float>(k) / static_cast<float>(steps);
				const int sx = ClampTile(hero_tile_x + static_cast<int>(std::lround(static_cast<float>(dx) * t)));
				const int sy = ClampTile(hero_tile_y + static_cast<int>(std::lround(static_cast<float>(dy) * t)));
				if (!is_walkable(sx, sy, user_data))
				{
					return false;
				}
			}
			return true;
		};

		static const float kSlideAnglesDeg[] = { 0.0f, 35.0f, -35.0f, 60.0f, -60.0f };
		for (int a = 0; a < 5; ++a)
		{
			const float rad = kSlideAnglesDeg[a] * kDegToRad;
			const float ca = std::cos(rad);
			const float sa = std::sin(rad);
			const float rdx = dir_x * ca - dir_y * sa;
			const float rdy = dir_x * sa + dir_y * ca;

			for (int step = desired_steps; step >= 1; --step)
			{
				const int tx = ClampTile(hero_tile_x + static_cast<int>(std::lround(rdx * static_cast<float>(step))));
				const int ty = ClampTile(hero_tile_y + static_cast<int>(std::lround(rdy * static_cast<float>(step))));
				if (tx == hero_tile_x && ty == hero_tile_y)
				{
					continue;
				}
				if (is_segment_walkable(tx, ty))
				{
					if (hero_is_moving && has_last_emit_ && tx == last_target_x_ && ty == last_target_y_
						&& (now_ms - last_emit_time_ms_) < config_.move_emit_interval_ms)
					{
						return result;
					}
					result.should_emit = true;
					result.target_x = tx;
					result.target_y = ty;
					has_last_emit_ = true;
					had_moved_since_down_ = true;
					pending_stop_ = false;
					last_emit_time_ms_ = now_ms;
					last_emit_dir_x_ = dir_x;
					last_emit_dir_y_ = dir_y;
					last_target_x_ = tx;
					last_target_y_ = ty;
					return result;
				}
			}
		}

		return result;
	}
} // namespace mobile
} // namespace platform

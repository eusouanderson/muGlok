#pragma once

#include <cstdint>

namespace platform
{
namespace mobile
{
	struct JoystickConfig
	{
		float center_x = 88.0f;
		float center_y = 376.0f;
		float outer_radius = 52.0f;
		float knob_radius = 20.0f;
		float deadzone_ratio = 0.14f;
		float sensitivity = 1.0f;
		int step_tiles_min = 1;
		int step_tiles_max = 3;
		int64_t move_emit_interval_ms = 180;
		int64_t min_direction_reemit_ms = 70;
		float direction_change_reemit_deg = 16.0f;
		bool floating_anchor = false;
	};

	struct JoystickOutput
	{
		bool active = false;
		bool moving = false;
		float screen_dx = 0.0f;
		float screen_dy = 0.0f;
		float magnitude = 0.0f;
		float anchor_x = 0.0f;
		float anchor_y = 0.0f;
		float knob_x = 0.0f;
		float knob_y = 0.0f;
		float world_dx = 0.0f;
		float world_dy = 0.0f;
	};

	struct JoystickMoveTarget
	{
		bool should_emit = false;
		int target_x = 0;
		int target_y = 0;
	};

	using TileWalkablePredicate = bool(*)(int tile_x, int tile_y, void* user_data);

	class MobileVirtualJoystick
	{
	public:
		explicit MobileVirtualJoystick(const JoystickConfig& config = JoystickConfig{});

		void SetConfig(const JoystickConfig& config);
		const JoystickConfig& GetConfig() const;

		bool ContainsPoint(float x, float y) const;
		bool OnPointerDown(int32_t pointer_id, float x, float y);
		bool OnPointerMove(int32_t pointer_id, float x, float y);
		bool OnPointerUp(int32_t pointer_id);
		void Reset();

		bool IsActive() const;
		int32_t GetPointerId() const;
		bool ConsumePendingStop();

		JoystickOutput GetOutput(float camera_angle_z_deg = -45.0f) const;
		JoystickMoveTarget ComputeMoveTarget(
			int hero_tile_x,
			int hero_tile_y,
			bool hero_is_moving,
			float camera_angle_z_deg,
			int64_t now_ms,
			TileWalkablePredicate is_walkable,
			void* user_data);

	private:
		static void ProjectScreenToWorld(float screen_dx, float screen_dy, float camera_angle_z_deg, float* out_wx, float* out_wy);
		static int ClampTile(int tile);

		JoystickConfig config_;
		bool active_ = false;
		int32_t pointer_id_ = -1;
		float anchor_x_ = 0.0f;
		float anchor_y_ = 0.0f;
		float current_x_ = 0.0f;
		float current_y_ = 0.0f;

		bool has_last_emit_ = false;
		int64_t last_emit_time_ms_ = 0;
		float last_emit_dir_x_ = 0.0f;
		float last_emit_dir_y_ = 0.0f;
		int last_target_x_ = -1;
		int last_target_y_ = -1;
		bool had_moved_since_down_ = false;
		bool pending_stop_ = false;
	};
} // namespace mobile
} // namespace platform

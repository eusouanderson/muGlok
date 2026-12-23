#pragma once

#include "Platform/MobileControls/MobileControlsTypes.h"

#include <cmath>

namespace platform
{
namespace mobile
{
	struct CameraTouchConfig
	{
		float zoom_sensitivity = 0.08f;
		float rotation_sensitivity = 0.75f;
		float min_zoom = -15.0f;
		float max_zoom = 12.0f;
		float min_pitch_y = -15.0f;
		float max_pitch_y = 10.0f;
		float default_angle_z = -45.0f;
		float pinch_deadzone_px = 1.0f;
		float rotation_deadzone_deg = 0.5f;
	};

	struct CameraTouchState
	{
		float zoom = 0.0f;
		float angle_z = -45.0f;
		float angle_y_3d = 0.0f;
		float angle_z_3d = 0.0f;
	};

	class MobileCameraTouchController
	{
	public:
		explicit MobileCameraTouchController(const CameraTouchConfig& config = CameraTouchConfig{})
			: config_(config)
		{
		}

		void SetConfig(const CameraTouchConfig& config)
		{
			config_ = config;
		}

		const CameraTouchConfig& GetConfig() const
		{
			return config_;
		}

		bool ApplyTwoFingerDelta(const TwoFingerGestureDelta& delta, CameraTouchState* state) const
		{
			if (!delta.active || state == nullptr)
			{
				return false;
			}

			bool changed = false;

			if (std::fabs(delta.pinch_scale_delta) >= config_.pinch_deadzone_px)
			{
				// Pinch out (+delta) zooms in (decreases CameraZoom toward min_zoom).
				const float zoom_step = -delta.pinch_scale_delta * config_.zoom_sensitivity;
				const float next_zoom = ClampFloat(state->zoom + zoom_step, config_.min_zoom, config_.max_zoom);
				const float applied = next_zoom - state->zoom;
				if (std::fabs(applied) > 0.0001f)
				{
					state->zoom = next_zoom;
					state->angle_y_3d = ClampFloat(state->angle_y_3d + applied * 0.5f, config_.min_pitch_y, config_.max_pitch_y);
					state->angle_z_3d += applied * 12.0f;
					changed = true;
				}
			}

			if (std::fabs(delta.rotation_deg_delta) >= config_.rotation_deadzone_deg)
			{
				state->angle_z = NormalizeAngleDeg(state->angle_z + delta.rotation_deg_delta * config_.rotation_sensitivity);
				changed = true;
			}

			return changed;
		}

		void ResetToDefault(CameraTouchState* state) const
		{
			if (state == nullptr)
			{
				return;
			}
			state->zoom = 0.0f;
			state->angle_z = config_.default_angle_z;
			state->angle_y_3d = 0.0f;
			state->angle_z_3d = 0.0f;
		}

	private:
		static float ClampFloat(float v, float min_v, float max_v)
		{
			if (v < min_v) return min_v;
			if (v > max_v) return max_v;
			return v;
		}

		static float NormalizeAngleDeg(float deg)
		{
			while (deg > 180.0f) deg -= 360.0f;
			while (deg < -180.0f) deg += 360.0f;
			return deg;
		}

		CameraTouchConfig config_;
	};
} // namespace mobile
} // namespace platform

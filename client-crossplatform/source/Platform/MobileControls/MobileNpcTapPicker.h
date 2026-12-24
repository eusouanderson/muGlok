#pragma once

namespace platform
{
namespace mobile
{
	struct ProjectedNpcCandidate
	{
		int index = -1;
		float screen_x = 0.0f;
		float screen_y = 0.0f;
		float camera_dist_sq = 0.0f;
		bool valid = false;
	};

	inline int PickClosestProjectedNpc(
		float tap_x,
		float tap_y,
		float max_radius_virtual,
		const ProjectedNpcCandidate* candidates,
		int count)
	{
		if (candidates == nullptr || count <= 0 || max_radius_virtual <= 0.0f)
		{
			return -1;
		}

		const float max_dist_sq = max_radius_virtual * max_radius_virtual;
		int best_index = -1;
		float best_screen_dist_sq = max_dist_sq + 1.0f;
		float best_cam_dist_sq = 0.0f;

		for (int i = 0; i < count; ++i)
		{
			const ProjectedNpcCandidate& c = candidates[i];
			if (!c.valid || c.index < 0)
			{
				continue;
			}
			const float dx = c.screen_x - tap_x;
			const float dy = c.screen_y - tap_y;
			const float dist_sq = dx * dx + dy * dy;
			if (dist_sq > max_dist_sq)
			{
				continue;
			}
			if (best_index < 0 ||
				dist_sq < best_screen_dist_sq - 1e-3f ||
				(dist_sq <= best_screen_dist_sq + 1e-3f && c.camera_dist_sq < best_cam_dist_sq))
			{
				best_index = c.index;
				best_screen_dist_sq = dist_sq;
				best_cam_dist_sq = c.camera_dist_sq;
			}
		}

		return best_index;
	}
} // namespace mobile
} // namespace platform

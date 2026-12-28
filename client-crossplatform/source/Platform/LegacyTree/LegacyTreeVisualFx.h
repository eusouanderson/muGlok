#pragma once

#include <cmath>
#include <cstdint>

namespace platform
{
namespace legacy_tree
{
	struct LegacyUiParticle
	{
		bool active = false;
		float x = 0.0f;
		float y = 0.0f;
		float vx = 0.0f;
		float vy = 0.0f;
		float life = 0.0f;
		float max_life = 0.5f;
		float size = 3.0f;
		float r = 1.0f;
		float g = 0.85f;
		float b = 0.35f;
	};

	class LegacyTreeVisualFx
	{
	public:
		static constexpr int kMaxParticles = 64;

		void Clear()
		{
			for (int i = 0; i < kMaxParticles; ++i)
			{
				m_particles[i].active = false;
			}
			m_active_count = 0;
		}

		int GetActiveCount() const { return m_active_count; }
		const LegacyUiParticle& GetParticle(int i) const { return m_particles[i]; }

		static int ResolveCapForQuality(int quality_enum)
		{
			// Mirrors EnhancedParticlesQuality: 0=Off, 1=Low, 2=Medium, 3=High
			if (quality_enum <= 0) return 0;
			if (quality_enum == 1) return 8;
			if (quality_enum == 2) return 32;
			return kMaxParticles;
		}

		void EmitUnlockBurst(float cx, float cy, float r, float g, float b, int quality_enum)
		{
			const int cap = ResolveCapForQuality(quality_enum);
			if (cap <= 0) return;

			const int burst = (cap < 16) ? cap : 16;
			static constexpr float kTwoPi = 6.2831853f;
			for (int i = 0; i < burst; ++i)
			{
				const float ang = (static_cast<float>(i) / static_cast<float>(burst)) * kTwoPi;
				const float speed = 38.0f + static_cast<float>(i % 3) * 18.0f;
				Spawn(cx, cy, std::cos(ang) * speed, std::sin(ang) * speed, 0.55f, 3.2f, r, g, b, cap);
			}
		}

		void Update(float dt_sec)
		{
			if (m_active_count <= 0 || dt_sec <= 0.0f) return;
			if (dt_sec > 0.1f) dt_sec = 0.1f;

			int live = 0;
			for (int i = 0; i < kMaxParticles; ++i)
			{
				LegacyUiParticle& p = m_particles[i];
				if (!p.active) continue;
				p.life -= dt_sec;
				if (p.life <= 0.0f)
				{
					p.active = false;
					continue;
				}
				p.x += p.vx * dt_sec;
				p.y += p.vy * dt_sec;
				p.vx *= 0.94f;
				p.vy *= 0.94f;
				++live;
			}
			m_active_count = live;
		}

	private:
		void Spawn(float x, float y, float vx, float vy, float life, float size, float r, float g, float b, int cap)
		{
			if (m_active_count >= cap) return;
			for (int i = 0; i < kMaxParticles; ++i)
			{
				if (!m_particles[i].active)
				{
					LegacyUiParticle& p = m_particles[i];
					p.active = true;
					p.x = x;
					p.y = y;
					p.vx = vx;
					p.vy = vy;
					p.life = life;
					p.max_life = life;
					p.size = size;
					p.r = r;
					p.g = g;
					p.b = b;
					++m_active_count;
					return;
				}
			}
		}

		LegacyUiParticle m_particles[kMaxParticles];
		int m_active_count = 0;
	};
} // namespace legacy_tree
} // namespace platform

#include "stdafx.h"
#include "EnhancedEquipmentFx.h"
#include "EnhancedConfig.h"
#include "ZzzBMD.h"
#include "ZzzEffect.h"
#include "ZzzObject.h"
#include "ZzzOpenglUtil.h"

#include <cstdlib>

namespace platform
{
namespace enhanced
{
	void ApplyEnhancedEquipmentOverlay(
		void* bmd_ptr,
		void* object_ptr,
		int model_type,
		int item_level,
		int option1,
		int ext_option,
		float alpha,
		int render_type)
	{
		if (!IsEnhancedEquipmentGlowActive() || bmd_ptr == nullptr || object_ptr == nullptr)
		{
			return;
		}

		const EquipmentCategory cat = ClassifyEquipmentModel(model_type, MODEL_ITEM);
		if (cat == EquipmentCategory::Other)
		{
			return;
		}

		const bool isExc = ((option1 & 63) > 0);
		const bool isAnc = ((ext_option % 0x04) == 0x01 || (ext_option % 0x04) == 0x02);
#if defined(__ANDROID__)
		const bool isAndroid = true;
#else
		const bool isAndroid = false;
#endif
		const EquipmentGlowParams params = ComputeEquipmentGlowParams(
			cat, item_level, isExc, isAnc, static_cast<float>(WorldTime), isAndroid);
		if (!params.apply || params.pass_count <= 0)
		{
			return;
		}

		BMD* b = static_cast<BMD*>(bmd_ptr);
		OBJECT* o = static_cast<OBJECT*>(object_ptr);

		const float savedR = b->BodyLight[0];
		const float savedG = b->BodyLight[1];
		const float savedB = b->BodyLight[2];

		b->BodyLight[0] = params.tint[0] * params.chrome_alpha;
		b->BodyLight[1] = params.tint[1] * params.chrome_alpha;
		b->BodyLight[2] = params.tint[2] * params.chrome_alpha;

		const int extraFlag = (render_type & RENDER_EXTRA);
		b->RenderBody(
			RENDER_CHROME | RENDER_BRIGHT | extraFlag,
			alpha,
			o->BlendMesh,
			o->BlendMeshLight,
			o->BlendMeshTexCoordU,
			o->BlendMeshTexCoordV,
			o->HiddenMesh);

		if (params.pass_count >= 2)
		{
			b->BodyLight[0] = params.tint[0] * params.chrome_alpha * 0.55f;
			b->BodyLight[1] = params.tint[1] * params.chrome_alpha * 0.55f;
			b->BodyLight[2] = params.tint[2] * params.chrome_alpha * 0.55f;
			b->RenderBody(
				RENDER_METAL | RENDER_BRIGHT | extraFlag,
				alpha,
				o->BlendMesh,
				o->BlendMeshLight,
				o->BlendMeshTexCoordU,
				o->BlendMeshTexCoordV,
				o->HiddenMesh);
		}

		b->BodyLight[0] = savedR;
		b->BodyLight[1] = savedG;
		b->BodyLight[2] = savedB;

		// ENH-019: Occasional subtle wing/cape glint when ambient particles are active.
		if (cat == EquipmentCategory::WingOrCape
			&& IsEnhancedParticlesActive()
			&& ShouldSpawnWingSpark(static_cast<float>(WorldTime), isAndroid)
			&& (std::rand() % 6) == 0)
		{
			vec3_t glintPos;
			glintPos[0] = o->Position[0] + static_cast<float>((std::rand() % 50) - 25);
			glintPos[1] = o->Position[1] + static_cast<float>((std::rand() % 50) - 25);
			glintPos[2] = o->Position[2] + 95.0f + static_cast<float>(std::rand() % 45);
			vec3_t glintLight = { 0.72f, 0.62f, 0.36f };
			CreateParticle(BITMAP_SHINY, glintPos, o->Angle, glintLight, 0, 0.25f);
		}
	}
} // namespace enhanced
} // namespace platform

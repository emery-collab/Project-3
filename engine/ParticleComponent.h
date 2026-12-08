#pragma once

namespace ECSEngine {

struct ParticleComponent {
    float lifeLeftToLive = 0.0f;
    float lifeStart = 0.0f;
    float startWidth;
    float startHeight;
};

}  
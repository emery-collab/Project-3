#include "ShaderManager.h"
#include <iostream>
#include <cassert>

namespace ECSEngine {

void ShaderManager::RegisterShader(const std::string &shaderPath, const std::string &shaderName) {
    sf::Shader& newShader = mShaders[shaderName];
    bool didItLoad = newShader.loadFromFile(shaderPath, sf::Shader::Type::Fragment);
    if(!didItLoad){
        std::cerr << "Failed to load shader: " << shaderPath << "\n";
    }
    assert(didItLoad && "LoadTricks failed");

}

sf::Shader *ShaderManager::GetShader(const std::string &shaderName) {
    auto desiredShader = mShaders.find(shaderName);

    if(desiredShader == mShaders.end()) return nullptr;

    return &desiredShader->second;

    return nullptr;
}

}  // namespace ECSEngine

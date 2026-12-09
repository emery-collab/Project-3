#pragma once

#include <unordered_map>
#include <vector>
#include <string>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {
// One ShaderManager per scene (owned by the scene). It owns every shader it loads; they are
// destroyed with the scene. Shaders are found by the name given to RegisterShader.
class ShaderManager
{
public:
    ShaderManager() = default;
    ~ShaderManager() = default;
    void RegisterShader(const std::string &shaderPath, const std::string &shaderName);
    // additional overload for bird vertex + fragment shader
    void RegisterShader(const std::string& vertexShaderPath,const std::string& fragmentShaderPath,const std::string& shaderName);
    // Pointer into this manager's storage, or nullptr for an unknown name. Valid while the scene
    // that owns this manager is alive; do not keep it after the scene is popped and released.
    sf::Shader *GetShader(const std::string &shaderName);
private:
    std::unordered_map<std::string, sf::Shader> mShaders;
};
}
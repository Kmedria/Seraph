#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

struct ShaderData {
    glm::mat4 projection;
    glm::mat4 view;
    glm::mat4 model[4];
    glm::vec4 lightPos{ 0.0f, 50.0f, -700.0f, 1.0f };
    glm::vec3 camPos{0.0, 0.0, 0.0};
};
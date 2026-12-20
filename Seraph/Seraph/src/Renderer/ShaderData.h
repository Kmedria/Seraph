#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

struct ShaderData {
    glm::mat4 projection;
    glm::mat4 view;
    glm::mat4 model[4];
    glm::int32_t isTextured[4];
    glm::vec4 lightPos{ 800.0f, 2000.0f, 125.0f, 1.0f };
    glm::vec3 camPos{0.0, 0.0, 0.0};
};
#include <glm/common.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp> // For glm::quat and mat4_cast

#include "Renderer/Vertex.h"

struct Entity {
	uint32_t entityID;
};

// transform obj that holds the obj mesh ID,  scale, rot, transform.
struct Transform {
	float scale = 1.0f;
	glm::vec3  rotation{ 0,0,0 };
	glm::vec3 position{ 0,0,0 };
};

// physics object that holds the poosition, velocity, mass. (and maybe other stuff like elastic coefficient).
struct PhysicsBody {
	glm::vec3 velocity{0,0,0};
};

// a mesh obj that manages a collection of verts and owns some ID.
struct Mesh {
	//binary blob of mesh.
	uint32_t meshID;
	
};
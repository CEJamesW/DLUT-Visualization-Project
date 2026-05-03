#include "ObjLoader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

struct ObjIndex {
    int position = -1;
    int texcoord = -1;
    int normal = -1;
};

bool operator==(const ObjIndex& lhs, const ObjIndex& rhs) {
    return lhs.position == rhs.position && lhs.texcoord == rhs.texcoord && lhs.normal == rhs.normal;
}

ObjIndex parseFaceVertex(const std::string& token) {
    ObjIndex index;
    std::stringstream stream(token);
    std::string part;

    if (std::getline(stream, part, '/') && !part.empty()) {
        index.position = std::stoi(part) - 1;
    }
    if (std::getline(stream, part, '/') && !part.empty()) {
        index.texcoord = std::stoi(part) - 1;
    }
    if (std::getline(stream, part, '/') && !part.empty()) {
        index.normal = std::stoi(part) - 1;
    }

    return index;
}

template <typename T>
const T& checkedAt(const std::vector<T>& values, int index, const std::string& label) {
    if (index < 0 || static_cast<std::size_t>(index) >= values.size()) {
        throw std::runtime_error("OBJ references missing " + label + " index");
    }
    return values[static_cast<std::size_t>(index)];
}

} // namespace

Mesh loadObj(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Failed to open OBJ model: " + path);
    }

    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> texcoords;
    Mesh mesh;
    int triangleId = 0;

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream lineStream(line);
        std::string tag;
        lineStream >> tag;

        if (tag == "v") {
            glm::vec3 position{};
            lineStream >> position.x >> position.y >> position.z;
            positions.push_back(position);
        } else if (tag == "vn") {
            glm::vec3 normal{};
            lineStream >> normal.x >> normal.y >> normal.z;
            normals.push_back(normal);
        } else if (tag == "vt") {
            glm::vec2 texcoord{};
            lineStream >> texcoord.x >> texcoord.y;
            texcoords.push_back(texcoord);
        } else if (tag == "f") {
            std::vector<ObjIndex> face;
            std::string vertexToken;
            while (lineStream >> vertexToken) {
                face.push_back(parseFaceVertex(vertexToken));
            }

            if (face.size() < 3) {
                continue;
            }

            for (std::size_t i = 1; i + 1 < face.size(); ++i) {
                const ObjIndex tri[3] = {face[0], face[i], face[i + 1]};
                for (const ObjIndex& index : tri) {
                    Vertex vertex{};
                    vertex.position = checkedAt(positions, index.position, "position");
                    vertex.normal = index.normal >= 0 ? checkedAt(normals, index.normal, "normal") : glm::vec3(0.0f, 0.0f, 1.0f);
                    vertex.texcoord = index.texcoord >= 0 ? checkedAt(texcoords, index.texcoord, "texcoord") : glm::vec2(0.0f, 0.0f);
                    vertex.triangleId = triangleId;

                    const unsigned int newIndex = static_cast<unsigned int>(mesh.vertices.size());
                    mesh.vertices.push_back(vertex);
                    mesh.indices.push_back(newIndex);
                }
                ++triangleId;
            }
        }
    }

    if (mesh.vertices.empty() || mesh.indices.empty()) {
        throw std::runtime_error("OBJ model contains no drawable triangles: " + path);
    }

    return mesh;
}

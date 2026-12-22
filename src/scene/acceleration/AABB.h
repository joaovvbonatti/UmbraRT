#pragma once
#include "glm/common.hpp"
#include "glm/vec3.hpp"
#include "glm/gtc/constants.hpp"

class AABB {
    public:
    glm::vec3 min;
    glm::vec3 max;

    AABB() {
        const float inf = std::numeric_limits<float>::infinity();

        min = glm::vec3(inf, inf, inf);
        max = glm::vec3(-inf, -inf, -inf);
    }

    AABB(const glm::vec3& min, const glm::vec3& max) : min(min), max(max) {}

    glm::vec3 center() const {
        return (min + max) * 0.5f;
    }

    glm::vec3 size() const {
        return max - min;
    }

    void expand(const glm::vec3& point) {
        min = glm::min(min, point);
        max = glm::max(max, point);
    }

    void expand(const AABB& box) {
        expand(box.min);
        expand(box.max);
    }

    float surfaceArea() const {
        glm::vec3 s = size();

        return 2.0f * (s.x * s.y + s.x * s.z + s.y * s.z);
    }

    int longestAxis() const {
        glm::vec3 s = size();

        if (s.x > s.y && s.x > s.z)
            return 0;

        if (s.y > s.x && s.y > s.z)
            return 1;

        return 2;
    }

    bool isValid() {
        return min.x < max.x && min.y < max.y && min.z < max.z;
    }
};

#ifndef INTERIOR_CONTROLLER_H
#define INTERIOR_CONTROLLER_H

#include "shader.h"
#include "admin_interior.h"
#include "cse_interior.h"
#include "dsw_interior.h"
#include "medical_interior.h"
#include "mosque_interior.h"
#include "fhh_interior.h"
#include <glm/glm.hpp>

// Central dispatch for interior draws (bases match existing campus placement).
enum class InteriorBuildingId {
    Admin,
    CSE,
    DSW,
    Medical,
    FHH,
    MosqueOpen
};

inline void renderInterior(Shader& shader, InteriorBuildingId id, const glm::vec3& base, int texMode) {
    switch (id) {
    case InteriorBuildingId::Admin:
        drawAdminInterior(shader, base);
        break;
    case InteriorBuildingId::CSE:
        drawCSEInterior(shader, base);
        break;
    case InteriorBuildingId::DSW:
        drawDSWInterior(shader, base);
        break;
    case InteriorBuildingId::Medical:
        drawMedicalInterior(shader, base);
        break;
    case InteriorBuildingId::FHH:
        drawFHHInterior(shader, base);
        break;
    case InteriorBuildingId::MosqueOpen:
        drawMosqueInterior(shader, base, texMode);
        break;
    }
}

#endif

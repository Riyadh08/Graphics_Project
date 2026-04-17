#ifndef PROJECTION_H
#define PROJECTION_H

#include <glm/glm.hpp>
#include <cmath>


inline glm::mat4 myPerspective(float theta, float a, float n, float f)
{
    // theta = fovy (radians)
    // a     = aspect ratio (w / h)
    // n     = near plane (> 0)
    // f     = far plane  (> n)

    // --- Step 1: Compute frustum boundaries (slide notation) ---
    float t = n * tan(theta * 0.5f);
    float b = -t;
    float r = a * t;
    float l = -r;

    glm::mat4 M(0.0f);  // all zeros

    // --- Step 2: Fill matrix exactly as in slide ---
    M[0][0] = 2.0f * n / (r - l);   // = n / r
    M[1][1] = 2.0f * n / (t - b);   // = n / t

    M[2][2] = -(f + n) / (f - n);
    M[2][3] = -1.0f;

    M[3][2] = -(2.0f * f * n) / (f - n);

    return M;
}


inline glm::mat4 myOrtho(float l, float r, float b, float t, float n, float f)
{
    // --- Translation matrix T ---
    glm::mat4 T(1.0f);
    T[3][0] = -(r + l) / 2.0f;
    T[3][1] = -(t + b) / 2.0f;
    T[3][2] = -(f + n) / 2.0f;

    // --- Scaling matrix S ---
    glm::mat4 S(1.0f);
    S[0][0] = 2.0f / (r - l);
    S[1][1] = 2.0f / (t - b);
    S[2][2] = -2.0f / (f - n);  // OpenGL depth convention

    // --- Final normalization matrix ---
    return S * T;   // EXACTLY like the slide
}


#endif

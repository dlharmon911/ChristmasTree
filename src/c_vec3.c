#include "c_common.h"

c_vec3_t c_vec3_add(c_vec3_t a, c_vec3_t b)
{
    return (c_vec3_t) { a.m_x + b.m_x, a.m_y + b.m_y, a.m_z + b.m_z };
}

c_vec3_t c_vec3_scale(c_vec3_t a, float s)
{
    return (c_vec3_t) { a.m_x* s, a.m_y* s, a.m_z* s };
}

c_vec3_t c_vec3_normalize(c_vec3_t a)
{
    float length = sqrtf(c_vec3_dot(a, a));
    if (length < 1e-6f)
    {
        return (c_vec3_t) { 0.0f, 1.0f, 0.0f };
    }
    return c_vec3_scale(a, 1.0f / length);
}

c_vec3_t c_vec3_sub(c_vec3_t a, c_vec3_t b) 
{
    return (c_vec3_t) 
    { 
        a.m_x - b.m_x, 
        a.m_y - b.m_y, 
        a.m_z - b.m_z
    };
}

c_vec3_t c_vec3_cross(c_vec3_t a, c_vec3_t b) 
{
    return (c_vec3_t) 
    {
        a.m_y* b.m_z - a.m_z * b.m_y,
        a.m_z* b.m_x - a.m_x * b.m_z,
        a.m_x* b.m_y - a.m_y * b.m_x
    };
}

float c_vec3_dot(c_vec3_t a, c_vec3_t b) 
{
    return a.m_x * b.m_x + a.m_y * b.m_y + a.m_z * b.m_z;
}

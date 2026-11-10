#include "collisions.h"
#include <cmath>

static float Dot3(const glm::vec3& a, const glm::vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static float Length3(const glm::vec3& v) {
    return std::sqrt(Dot3(v, v));
}

// Matriz Identidade 4x4 explícita
static glm::mat4 Local_Matrix_Identity() {
    return glm::mat4(
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    );
}

// Matriz de Rotação em torno de eixo arbitrário (Fórmula de Rodrigues - FONTE: matrices.h da UFRGS)
static glm::mat4 Local_Matrix_Rotate(float angle, const glm::vec3& axis) {
    float len = Length3(axis);
    if (len < 1e-6f) return Local_Matrix_Identity();
    glm::vec3 u = axis * (1.0f / len);

    float c = std::cos(angle);
    float s = std::sin(angle);
    float C = 1.0f - c;

    return glm::mat4(
        u.x*u.x*C + c,     u.x*u.y*C + u.z*s, u.x*u.z*C - u.y*s, 0.0f,
        u.x*u.y*C - u.z*s, u.y*u.y*C + c,     u.y*u.z*C + u.x*s, 0.0f,
        u.x*u.z*C + u.y*s, u.y*u.z*C - u.x*s, u.z*u.z*C + c,     0.0f,
        0.0f,              0.0f,              0.0f,              1.0f
    );
}

void InitPoolBalls(std::vector<Ball>& balls) {
    balls.clear();
    balls.resize(16);

    // Bola 0: Bola Branca posicionada na marca da casa
    balls[0].id = 0;
    balls[0].position = glm::vec3(0.0f, TABLE_SURFACE_Y + BALL_RADIUS, 1.15f);
    balls[0].velocity = glm::vec3(0.0f);
    balls[0].rotation = Local_Matrix_Identity();
    balls[0].active = true;

    // Bolas 1 a 15: Organizadas em triângulo (5 fileiras)
    float start_z = -0.95f;
    float spacing = BALL_RADIUS * 2.02f;
    float row_dz = spacing * std::sqrt(3.0f) * 0.5f;

    int ball_idx = 1;
    for (int row = 0; row < 5; ++row) {
        float z = start_z - row * row_dz;
        float start_x = -row * (spacing * 0.5f);
        for (int col = 0; col <= row; ++col) {
            if (ball_idx >= 16) break;
            balls[ball_idx].id = ball_idx;
            balls[ball_idx].position = glm::vec3(start_x + col * spacing, TABLE_SURFACE_Y + BALL_RADIUS, z);
            balls[ball_idx].velocity = glm::vec3(0.0f);
            balls[ball_idx].rotation = Local_Matrix_Identity();
            balls[ball_idx].active = true;
            ball_idx++;
        }
    }
}

void ApplyCueStrike(Ball& cue_ball, float azimuth_angle, float elevation_angle, float power) {
    if (!cue_ball.active) return;

    float dir_x = -std::sin(azimuth_angle);
    float dir_z = -std::cos(azimuth_angle);

    float cos_phi = std::cos(elevation_angle);
    cue_ball.velocity.x = dir_x * power * cos_phi;
    cue_ball.velocity.z = dir_z * power * cos_phi;

    // Jogada vertical ("Cabrito"): inclinação vertical acima de ~5 graus gera componente Vy > 0
    if (elevation_angle > 0.08f) {
        cue_ball.velocity.y = power * std::sin(elevation_angle) * 0.75f;
    } else {
        cue_ball.velocity.y = 0.0f;
    }
}

bool AreAllBallsStopped(const std::vector<Ball>& balls) {
    for (size_t i = 0; i < balls.size(); ++i) {
        if (!balls[i].active) continue;
        if (Length3(balls[i].velocity) > 0.01f || balls[i].position.y > TABLE_SURFACE_Y + BALL_RADIUS + 0.005f) {
            return false;
        }
    }
    return true;
}

bool CheckAndResolveBallCollision(Ball& a, Ball& b) {
    if (!a.active || !b.active) return false;

    glm::vec3 diff = a.position - b.position;
    float dist_sq = Dot3(diff, diff);
    float min_dist = 2.0f * BALL_RADIUS;

    if (dist_sq >= min_dist * min_dist || dist_sq < 1e-8f) {
        return false;
    }

    float dist = std::sqrt(dist_sq);
    glm::vec3 normal = diff * (1.0f / dist);

    float overlap = min_dist - dist;
    a.position += normal * (overlap * 0.5f);
    b.position -= normal * (overlap * 0.5f);

    glm::vec3 rel_vel = a.velocity - b.velocity;
    float vel_along_normal = Dot3(rel_vel, normal);

    if (vel_along_normal > 0.0f) return true;

    const float restitution = 0.94f;
    float impulse_scalar = -(1.0f + restitution) * vel_along_normal * 0.5f;

    glm::vec3 impulse = normal * impulse_scalar;
    a.velocity += impulse;
    b.velocity -= impulse;

    return true;
}

bool CheckAndResolveObstacleCollision(Ball& b, const glm::vec3& obs_pos, float obs_radius) {
    if (!b.active) return false;

    glm::vec3 diff = b.position - obs_pos;
    float dist_sq = Dot3(diff, diff);
    float min_dist = BALL_RADIUS + obs_radius;

    if (dist_sq >= min_dist * min_dist || dist_sq < 1e-8f) {
        return false;
    }

    float dist = std::sqrt(dist_sq);
    glm::vec3 normal = diff * (1.0f / dist);

    b.position += normal * (min_dist - dist);

    float vel_along_normal = Dot3(b.velocity, normal);
    if (vel_along_normal < 0.0f) {
        b.velocity -= normal * (1.8f * vel_along_normal);
    }
    return true;
}

void CheckAndResolveTableCollision(Ball& b) {
    if (!b.active) return;

    const float cushion_restitution = 0.78f;
    const float slate_restitution = 0.52f;

    // Colisão vertical com o feltro da mesa (quiques do "cabrito")
    float min_y = TABLE_SURFACE_Y + BALL_RADIUS;
    if (b.position.y < min_y) {
        b.position.y = min_y;
        if (b.velocity.y < 0.0f) {
            b.velocity.y = -b.velocity.y * slate_restitution;
            if (std::fabs(b.velocity.y) < 0.15f) {
                b.velocity.y = 0.0f;
            }
        }
    }

    // Colisão com as 4 tabelas
    if (b.position.x - BALL_RADIUS < -TABLE_HALF_WIDTH) {
        b.position.x = -TABLE_HALF_WIDTH + BALL_RADIUS;
        b.velocity.x = -b.velocity.x * cushion_restitution;
    } else if (b.position.x + BALL_RADIUS > TABLE_HALF_WIDTH) {
        b.position.x = TABLE_HALF_WIDTH - BALL_RADIUS;
        b.velocity.x = -b.velocity.x * cushion_restitution;
    }

    if (b.position.z - BALL_RADIUS < -TABLE_HALF_LENGTH) {
        b.position.z = -TABLE_HALF_LENGTH + BALL_RADIUS;
        b.velocity.z = -b.velocity.z * cushion_restitution;
    } else if (b.position.z + BALL_RADIUS > TABLE_HALF_LENGTH) {
        b.position.z = TABLE_HALF_LENGTH - BALL_RADIUS;
        b.velocity.z = -b.velocity.z * cushion_restitution;
    }
}

bool CheckPocketIntersection(Ball& b) {
    if (!b.active) return false;

    const float px = TABLE_HALF_WIDTH - 0.02f;
    const float pz = TABLE_HALF_LENGTH - 0.02f;
    const float pockets[6][2] = {
        { -px, -pz }, { px, -pz },
        { -px, 0.0f }, { px, 0.0f },
        { -px,  pz }, { px,  pz }
    };

    if (b.position.y > TABLE_SURFACE_Y + BALL_RADIUS * 1.7f) {
        return false;
    }

    for (int i = 0; i < 6; ++i) {
        float dx = b.position.x - pockets[i][0];
        float dz = b.position.z - pockets[i][1];
        if ((dx * dx + dz * dz) < (POCKET_RADIUS * POCKET_RADIUS)) {
            if (b.id == 0) {
                b.position = glm::vec3(0.0f, TABLE_SURFACE_Y + BALL_RADIUS, 1.15f);
                b.velocity = glm::vec3(0.0f);
            } else {
                b.active = false;
                b.velocity = glm::vec3(0.0f);
            }
            return true;
        }
    }
    return false;
}

void UpdatePhysics(std::vector<Ball>& balls, float delta_t, bool challenge_mode, const glm::vec3& obstacle_pos, float obstacle_radius) {
    if (delta_t > 0.05f) delta_t = 0.05f;

    const float rolling_friction = 0.60f;

    for (size_t i = 0; i < balls.size(); ++i) {
        Ball& b = balls[i];
        if (!b.active) continue;

        if (b.position.y > TABLE_SURFACE_Y + BALL_RADIUS + 0.001f || b.velocity.y != 0.0f) {
            b.velocity.y -= GRAVITY * delta_t;
        }

        glm::vec3 displacement = b.velocity * delta_t;
        b.position += displacement;

        glm::vec3 disp_xz(displacement.x, 0.0f, displacement.z);
        float dist_rolled = Length3(disp_xz);
        if (dist_rolled > 1e-5f) {
            glm::vec3 roll_axis(disp_xz.z, 0.0f, -disp_xz.x);
            float angle = dist_rolled / BALL_RADIUS;
            b.rotation = Local_Matrix_Rotate(angle, roll_axis) * b.rotation;
        }

        if (b.position.y <= TABLE_SURFACE_Y + BALL_RADIUS + 0.002f) {
            glm::vec3 vel_xz(b.velocity.x, 0.0f, b.velocity.z);
            float speed_xz = Length3(vel_xz);
            if (speed_xz > 0.0f) {
                float new_speed = speed_xz - rolling_friction * delta_t;
                if (new_speed < 0.015f) new_speed = 0.0f;
                b.velocity.x = (vel_xz.x / speed_xz) * new_speed;
                b.velocity.z = (vel_xz.z / speed_xz) * new_speed;
            }
        }

        CheckAndResolveTableCollision(b);
        CheckPocketIntersection(b);

        if (challenge_mode) {
            CheckAndResolveObstacleCollision(b, obstacle_pos, obstacle_radius);
        }
    }

    for (size_t i = 0; i < balls.size(); ++i) {
        for (size_t j = i + 1; j < balls.size(); ++j) {
            CheckAndResolveBallCollision(balls[i], balls[j]);
        }
    }
}
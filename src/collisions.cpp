#include "collisions.h"
#include <cmath>

static float Dot3(const glm::vec3& a, const glm::vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static float Length3(const glm::vec3& v) {
    return std::sqrt(Dot3(v, v));
}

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

// Posições das 6 caçapas encrustadas nas quinas e no meio das tabelas laterais
void GetPocketPositions(float pockets[6][2]) {
    const float corner_x = TABLE_HALF_WIDTH + 0.015f;
    const float corner_z = TABLE_HALF_LENGTH + 0.015f;
    const float side_x   = TABLE_HALF_WIDTH + 0.045f;

    pockets[0][0] = -corner_x; pockets[0][1] = -corner_z; // Canto Superior Esquerdo
    pockets[1][0] =  corner_x; pockets[1][1] = -corner_z; // Canto Superior Direito
    pockets[2][0] = -side_x;   pockets[2][1] =  0.0f;     // Meio Esquerda
    pockets[3][0] =  side_x;   pockets[3][1] =  0.0f;     // Meio Direita
    pockets[4][0] = -corner_x; pockets[4][1] =  corner_z; // Canto Inferior Esquerdo
    pockets[5][0] =  corner_x; pockets[5][1] =  corner_z; // Canto Inferior Direito
}

// Verifica se uma coordenada (x, z) está dentro da abertura de alguma das 6 caçapas
static int FindOverlappingPocket(float x, float z, float* out_dist) {
    float pockets[6][2];
    GetPocketPositions(pockets);

    for (int i = 0; i < 6; ++i) {
        float dx = x - pockets[i][0];
        float dz = z - pockets[i][1];
        float dist_sq = dx * dx + dz * dz;
        if (dist_sq < POCKET_RADIUS * POCKET_RADIUS) {
            if (out_dist) *out_dist = std::sqrt(dist_sq);
            return i;
        }
    }
    return -1;
}

void InitPoolBalls(std::vector<Ball>& balls) {
    balls.clear();
    balls.resize(16);

    balls[0].id = 0;
    balls[0].position = glm::vec3(0.0f, TABLE_SURFACE_Y + BALL_RADIUS, 1.15f);
    balls[0].velocity = glm::vec3(0.0f);
    balls[0].rotation = Local_Matrix_Identity();
    balls[0].active = true;
    balls[0].falling_in_pocket = false;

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
            balls[ball_idx].falling_in_pocket = false;
            ball_idx++;
        }
    }
}

void ApplyCueStrike(Ball& cue_ball, float azimuth_angle, float elevation_angle, float power) {
    if (!cue_ball.active || cue_ball.falling_in_pocket) return;

    float dir_x = -std::sin(azimuth_angle);
    float dir_z = -std::cos(azimuth_angle);

    float cos_phi = std::cos(elevation_angle);
    cue_ball.velocity.x = dir_x * power * cos_phi;
    cue_ball.velocity.z = dir_z * power * cos_phi;

    if (elevation_angle > 0.08f) {
        cue_ball.velocity.y = power * std::sin(elevation_angle) * 0.75f;
    } else {
        cue_ball.velocity.y = 0.0f;
    }
}

bool AreAllBallsStopped(const std::vector<Ball>& balls) {
    for (size_t i = 0; i < balls.size(); ++i) {
        if (!balls[i].active) continue;
        if (balls[i].falling_in_pocket) return false;
        if (Length3(balls[i].velocity) > 0.01f || balls[i].position.y > TABLE_SURFACE_Y + BALL_RADIUS + 0.005f) {
            return false;
        }
    }
    return true;
}

bool CheckAndResolveBallCollision(Ball& a, Ball& b) {
    if (!a.active || !b.active) return false;
    // Bolas já afundando dentro da caçapa não colidem com bolas na superfície
    if (a.falling_in_pocket || b.falling_in_pocket) return false;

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
    if (!b.active || b.falling_in_pocket) return false;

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
    if (!b.active || b.falling_in_pocket) return;

    const float cushion_restitution = 0.78f;
    const float slate_restitution = 0.52f;

    int pocket_idx = FindOverlappingPocket(b.position.x, b.position.z, nullptr);

    // 1. Piso de feltro: sustenta a bola apenas se o centro dela NÃO estiver sobre o buraco de uma caçapa
    float min_y = TABLE_SURFACE_Y + BALL_RADIUS;
    if (pocket_idx == -1) {
        if (b.position.y < min_y) {
            b.position.y = min_y;
            if (b.velocity.y < 0.0f) {
                b.velocity.y = -b.velocity.y * slate_restitution;
                if (std::fabs(b.velocity.y) < 0.15f) {
                    b.velocity.y = 0.0f;
                }
            }
        }
    }

    // 2. Colisão com as Tabelas Retangulares (com vãos abertos nas bocas das 6 caçapas)
    const float corner_gap = POCKET_RADIUS * 1.15f;
    const float side_gap   = POCKET_RADIUS * 1.05f;

    bool in_z_rail_segment = (std::fabs(b.position.z) > side_gap) &&
                              (std::fabs(b.position.z) < (TABLE_HALF_LENGTH - corner_gap));

    bool in_x_rail_segment  = (std::fabs(b.position.x) < (TABLE_HALF_WIDTH - corner_gap));

    // Tabelas Laterais (Esquerda e Direita)
    if (in_z_rail_segment) {
        if (b.position.x - BALL_RADIUS < -TABLE_HALF_WIDTH) {
            b.position.x = -TABLE_HALF_WIDTH + BALL_RADIUS;
            b.velocity.x = -b.velocity.x * cushion_restitution;
        } else if (b.position.x + BALL_RADIUS > TABLE_HALF_WIDTH) {
            b.position.x = TABLE_HALF_WIDTH - BALL_RADIUS;
            b.velocity.x = -b.velocity.x * cushion_restitution;
        }
    }

    // Tabelas de Fundo e Boca (Superior e Inferior)
    if (in_x_rail_segment) {
        if (b.position.z - BALL_RADIUS < -TABLE_HALF_LENGTH) {
            b.position.z = -TABLE_HALF_LENGTH + BALL_RADIUS;
            b.velocity.z = -b.velocity.z * cushion_restitution;
        } else if (b.position.z + BALL_RADIUS > TABLE_HALF_LENGTH) {
            b.position.z = TABLE_HALF_LENGTH - BALL_RADIUS;
            b.velocity.z = -b.velocity.z * cushion_restitution;
        }
    }
}

bool CheckPocketIntersection(Ball& b, float delta_t) {
    if (!b.active) return false;

    float pockets[6][2];
    GetPocketPositions(pockets);

    for (int i = 0; i < 6; ++i) {
        float dx = b.position.x - pockets[i][0];
        float dz = b.position.z - pockets[i][1];
        float dist_sq = dx * dx + dz * dz;
        float dist = std::sqrt(dist_sq);

        // Verifica se o centro da bola entrou no perímetro da caçapa (e não está voando alto num "cabrito")
        if (dist < POCKET_RADIUS && b.position.y <= TABLE_SURFACE_Y + BALL_RADIUS * 1.4f) {
            glm::vec3 vel_xz(b.velocity.x, 0.0f, b.velocity.z);
            float speed_xz = Length3(vel_xz);

            // Direção radial do centro da caçapa até a bola
            glm::vec3 radial_dir = (dist > 1e-5f) ? glm::vec3(dx / dist, 0.0f, dz / dist) : glm::vec3(0.0f);

            // Se a bola bate na borda oposta/quina da caçapa enquanto ainda está na altura da boca:
            if (dist + BALL_RADIUS * 0.65f > POCKET_RADIUS && b.position.y > TABLE_SURFACE_Y + BALL_RADIUS * 0.35f) {
                float radial_vel = Dot3(vel_xz, radial_dir); // Velocidade contra a parede externa da caçapa

                // MECÂNICA DE FORÇA (Lip-out / Rejeição):
                // Se a tacada for muito forte (speed_xz > 2.3 m/s) ou muito descentralizada na quina,
                // a borda da caçapa "cospe" a bola de volta para a mesa com um pequeno salto!
                if (radial_vel > 0.0f && (speed_xz > 2.3f || (dist > POCKET_RADIUS * 0.55f && speed_xz > 1.55f))) {
                    // Rebate nas "mandíbulas" (jaws) da caçapa de volta para o centro da mesa
                    b.velocity.x = -b.velocity.x * 0.55f - radial_dir.x * 0.4f;
                    b.velocity.z = -b.velocity.z * 0.55f - radial_dir.z * 0.4f;
                    b.velocity.y = 0.45f; // Pequeno quique ao bater na quina da caçapa
                    b.position.y = TABLE_SURFACE_Y + BALL_RADIUS;
                    b.position.x = pockets[i][0] - radial_dir.x * (POCKET_RADIUS + 0.01f);
                    b.position.z = pockets[i][1] - radial_dir.z * (POCKET_RADIUS + 0.01f);
                    b.falling_in_pocket = false;
                    return false;
                }
            }

            // Se a velocidade era adequada, a bola inicia/continua a queda física dentro do copo da caçapa
            b.falling_in_pocket = true;

            // Contenção cilíndrica dentro do tubo da caçapa enquanto a bola cai
            float max_cup_radius = POCKET_RADIUS - BALL_RADIUS * 0.75f;
            if (dist > max_cup_radius && dist > 1e-5f) {
                b.position.x = pockets[i][0] + radial_dir.x * max_cup_radius;
                b.position.z = pockets[i][1] + radial_dir.z * max_cup_radius;

                // Bate na parede interna do copo da caçapa e amortece a velocidade horizontal
                float radial_vel = Dot3(vel_xz, radial_dir);
                if (radial_vel > 0.0f) {
                    b.velocity.x -= 1.35f * radial_vel * radial_dir.x;
                    b.velocity.z -= 1.35f * radial_vel * radial_dir.z;
                    b.velocity.x *= 0.5f;
                    b.velocity.z *= 0.5f;
                }
            }

            // Só desativa/some quando a bola já caiu totalmente para o fundo da caçapa (Y < -0.18m)
            if (b.position.y < TABLE_SURFACE_Y - 0.18f) {
                if (b.id == 0) {
                    // Falta: Bola branca retorna para a mesa após terminar de cair no buraco
                    b.position = glm::vec3(0.0f, TABLE_SURFACE_Y + BALL_RADIUS, 1.15f);
                    b.velocity = glm::vec3(0.0f);
                    b.falling_in_pocket = false;
                } else {
                    b.active = false;
                    b.velocity = glm::vec3(0.0f);
                    b.falling_in_pocket = false;
                }
                return true;
            }
            return false;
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

        int pocket_idx = FindOverlappingPocket(b.position.x, b.position.z, nullptr);

        // Gravidade atua tanto no salto ("cabrito") quanto quando a bola entra no buraco da caçapa
        if (b.falling_in_pocket || pocket_idx != -1 || b.position.y > TABLE_SURFACE_Y + BALL_RADIUS + 0.001f || b.velocity.y != 0.0f) {
            b.velocity.y -= GRAVITY * delta_t;

            // Se a bola está na borda da caçapa começando a afundar, a quina inclina a velocidade para o centro do buraco
            if (pocket_idx != -1 && b.position.y < TABLE_SURFACE_Y + BALL_RADIUS) {
                float pockets[6][2];
                GetPocketPositions(pockets);
                float dx = pockets[pocket_idx][0] - b.position.x;
                float dz = pockets[pocket_idx][1] - b.position.z;
                b.velocity.x += dx * 6.0f * delta_t;
                b.velocity.z += dz * 6.0f * delta_t;
            }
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

        // Atrito com o feltro apenas se estiver no nível da mesa e fora das caçapas
        if (!b.falling_in_pocket && pocket_idx == -1 && b.position.y <= TABLE_SURFACE_Y + BALL_RADIUS + 0.002f) {
            glm::vec3 vel_xz(b.velocity.x, 0.0f, b.velocity.z);
            float speed_xz = Length3(vel_xz);
            if (speed_xz > 0.0f) {
                float new_speed = speed_xz - rolling_friction * delta_t;
                if (new_speed < 0.015f) new_speed = 0.0f;
                b.velocity.x = (vel_xz.x / speed_xz) * new_speed;
                b.velocity.z = (vel_xz.z / speed_xz) * new_speed;
            }
        }

        CheckPocketIntersection(b, delta_t);
        CheckAndResolveTableCollision(b);

        if (challenge_mode && !b.falling_in_pocket) {
            CheckAndResolveObstacleCollision(b, obstacle_pos, obstacle_radius);
        }
    }

    for (size_t i = 0; i < balls.size(); ++i) {
        for (size_t j = i + 1; j < balls.size(); ++j) {
            CheckAndResolveBallCollision(balls[i], balls[j]);
        }
    }
}
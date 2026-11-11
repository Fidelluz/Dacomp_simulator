#ifndef COLLISIONS_H
#define COLLISIONS_H

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <glm/mat4x4.hpp>
#include <vector>

// Dimensões físicas e geométricas da mesa de sinuca (unidades em metros)
const float BALL_RADIUS = 0.057f;       // Raio da bola de sinuca
const float TABLE_HALF_WIDTH = 1.12f;   // Metade da largura útil (eixo X)
const float TABLE_HALF_LENGTH = 2.24f;  // Metade do comprimento útil (eixo Z)
const float TABLE_SURFACE_Y = 0.0f;     // Altura do feltro da mesa (plano Y = 0)
const float GRAVITY = 9.81f;            // Aceleração da gravidade
const float POCKET_RADIUS = 0.125f;     // Raio da cavidade das 6 caçapas

struct Ball {
    int id;                 // 0 = bola branca, 1..15 = bolas coloridas/numeradas
    glm::vec3 position;     // Posição 3D do centro da esfera
    glm::vec3 velocity;     // Velocidade linear 3D
    glm::mat4 rotation;     // Matriz de rotação acumulada (rolamento visual)
    bool active;            // false somente após cair completamente dentro da caçapa
    bool falling_in_pocket; // true enquanto está afundando na cavidade da caçapa
};

void GetPocketPositions(float pockets[6][2]);
void InitPoolBalls(std::vector<Ball>& balls);
void UpdatePhysics(std::vector<Ball>& balls, float delta_t, bool challenge_mode, const glm::vec3& obstacle_pos, float obstacle_radius);

bool CheckAndResolveBallCollision(Ball& a, Ball& b);
bool CheckAndResolveObstacleCollision(Ball& b, const glm::vec3& obs_pos, float obs_radius);
void CheckAndResolveTableCollision(Ball& b);
bool CheckPocketIntersection(Ball& b, float delta_t);

void ApplyCueStrike(Ball& cue_ball, float azimuth_angle, float elevation_angle, float power);
bool AreAllBallsStopped(const std::vector<Ball>& balls);

#endif // COLLISIONS_H
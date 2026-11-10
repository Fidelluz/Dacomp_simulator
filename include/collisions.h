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
const float GRAVITY = 9.81f;            // Aceleração da gravidade para o "cabrito"
const float POCKET_RADIUS = 0.115f;     // Raio de captura das 6 caçapas

struct Ball {
    int id;                 // 0 = bola branca, 1..15 = bolas coloridas/numeradas
    glm::vec3 position;     // Posição 3D do centro da esfera
    glm::vec3 velocity;     // Velocidade linear 3D
    glm::mat4 rotation;     // Matriz de rotação acumulada (rolamento visual)
    bool active;            // false se já foi encaçapada
};

// Inicializa o triângulo de 15 bolas + bola branca na mesa
void InitPoolBalls(std::vector<Ball>& balls);

// Atualiza física (integração com delta_t, atrito de rolamento, gravidade e colisões)
void UpdatePhysics(std::vector<Ball>& balls, float delta_t, bool challenge_mode, const glm::vec3& obstacle_pos, float obstacle_radius);

// TESTE 1: Colisão Esfera-Esfera 3D (Bola vs Bola e Bola vs Obstáculo)
bool CheckAndResolveBallCollision(Ball& a, Ball& b);
bool CheckAndResolveObstacleCollision(Ball& b, const glm::vec3& obs_pos, float obs_radius);

// TESTE 2: Colisão Esfera-Plano / AABB (Tabelas laterais e quique vertical no feltro)
void CheckAndResolveTableCollision(Ball& b);

// TESTE 3: Intersecção Esfera-Cilindro (Queda nas 6 caçapas da mesa)
bool CheckPocketIntersection(Ball& b);

// Aplica o impulso do taco na bola branca (incluindo elevação para "cabrito")
void ApplyCueStrike(Ball& cue_ball, float azimuth_angle, float elevation_angle, float power);

// Verifica se todas as bolas na mesa estão paradas
bool AreAllBallsStopped(const std::vector<Ball>& balls);

#endif // COLLISIONS_H
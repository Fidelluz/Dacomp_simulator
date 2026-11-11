//     Universidade Federal do Rio Grande do Sul
//             Instituto de Informática
//       Departamento de Informática Aplicada
//
//    INF01047 Computação Gráfica e Visualização I
//               Prof. Eduardo Gastal
//
//     CÓDIGO BASE PARA O TRABALHO FINAL
//
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <stack>
#include <string>
#include <vector>
#include <limits>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <tiny_obj_loader.h>
#include <stb_image.h>

#include "utils.h"
#include "matrices.h"
#include "collisions.h"
struct ObjModel
{
    tinyobj::attrib_t                 attrib;
    std::vector<tinyobj::shape_t>     shapes;
    std::vector<tinyobj::material_t>  materials;

    ObjModel(const char* filename, const char* basepath = NULL, bool triangulate = true)
    {
        printf("Carregando modelo \"%s\"... ", filename);
        std::string fullpath(filename);
        std::string dirname;
        if (basepath == NULL)
        {
            auto i = fullpath.find_last_of("/");
            if (i != std::string::npos)
            {
                dirname = fullpath.substr(0, i+1);
                basepath = dirname.c_str();
            }
        }
        std::string warn;
        std::string err;
        bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filename, basepath, triangulate);
        if (!err.empty())
            fprintf(stderr, "\n%s\n", err.c_str());
        if (!ret)
            throw std::runtime_error("Erro ao carregar modelo.");
        printf("OK.\n");
    }
};

struct SceneObject
{
    std::string  name;
    size_t       first_index;
    size_t       num_indices;
    GLenum       rendering_mode;
    GLuint       vertex_array_object_id;
    glm::vec3    bbox_min;
    glm::vec3    bbox_max;
};

// Declarações de funções auxiliares
void BuildTrianglesAndAddToVirtualScene(ObjModel*);
void ComputeNormals(ObjModel* model);
void LoadShadersFromFiles();
void DrawVirtualObject(const char* object_name);
GLuint LoadShader_Vertex(const char* filename);
GLuint LoadShader_Fragment(const char* filename);
void LoadShader(const char* filename, GLuint shader_id);
GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id);

void TextRendering_Init();
void TextRendering_PrintString(GLFWwindow* window, const std::string &str, float x, float y, float scale = 1.0f);

void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
void ErrorCallback(int error, const char* description);
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mode);
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);
void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);

// Variáveis globais da cena e GPU
std::map<std::string, SceneObject> g_VirtualScene;
GLuint g_GpuProgramID = 0;
GLint g_model_uniform;
GLint g_view_uniform;
GLint g_projection_uniform;
GLint g_object_id_uniform;
GLint g_ball_number_uniform;

float g_ScreenRatio = 1.0f;
bool g_LeftMouseButtonPressed = false;

// Estado das Câmeras (0 = Look-At Orbital na Bola Branca, 1 = Câmera Livre WASD, 2 = Replay Bézier)
int g_CameraMode = 0;
float g_CameraTheta = 0.0f;       // Azimute da câmera/taco
float g_CameraPhi = 0.45f;        // Elevação da câmera
float g_CameraDistance = 1.85f;   // Distância da câmera Look-At à bola branca

// Estado da Câmera Livre
glm::vec4 g_FreeCamPosition = glm::vec4(0.0f, 1.8f, 2.8f, 1.0f);
float g_FreeCamTheta = 0.0f;
float g_FreeCamPhi = -0.5f;
bool g_KeyW = false, g_KeyS = false, g_KeyA = false, g_KeyD = false;
bool g_KeyUp = false, g_KeyDown = false, g_KeyLeft = false, g_KeyRight = false;
bool g_KeySpace = false;

// Estado do Taco e Física da Sinuca
std::vector<Ball> g_Balls;
float g_CueElevation = 0.0f;      // Ângulo vertical do taco (para fazer o "cabrito")
float g_CuePower = 0.0f;          // Força acumulada da tacada
bool g_CueCharging = false;
bool g_ChallengeMode = false;     // Modo Desafio (adiciona o Coelho obstáculo no centro da mesa)
glm::vec3 g_ObstaclePos = glm::vec3(0.0f, TABLE_SURFACE_Y + 0.12f, 0.0f);
float g_ObstacleRadius = 0.14f;

// Parâmetro t para a Câmera em Curva de Bézier Cúbica
float g_BezierT = 0.0f;

// Calcula um ponto sobre uma curva de Bézier Cúbica B(t)
glm::vec4 EvaluateCubicBezier(float t, const glm::vec4& p0, const glm::vec4& p1, const glm::vec4& p2, const glm::vec4& p3)
{
    float u = 1.0f - t;
    float b0 = u * u * u;
    float b1 = 3.0f * u * u * t;
    float b2 = 3.0f * u * t * t;
    float b3 = t * t * t;
    glm::vec4 pt = b0 * p0 + b1 * p1 + b2 * p2 + b3 * p3;
    pt.w = 1.0f;
    return pt;
}

// Matriz de Projeção de Sombra Planar no feltro (Y = 0.002f) a partir de uma luz pontual L
glm::mat4 Matrix_PlanarShadow(const glm::vec4& light_pos, float plane_y)
{
    float ly = light_pos.y - plane_y;
    return Matrix(
        ly,   -light_pos.x, 0.0f,         0.0f,
        0.0f,  0.0f,        0.0f,         plane_y * ly,
        0.0f, -light_pos.z, ly,           0.0f,
        0.0f, -1.0f,        0.0f,         light_pos.y
    );
}
// Gera malhas poligonais de Cubo ("the_cube") e Cilindro ("the_cylinder") para construir a mesa retangular, caçapas e tacos
void BuildProceduralMeshes()
{
    // 1. CUBO UNITÁRIO [-1, 1]^3 com normais ortogonais exatas por face (36 vértices)
    {
        GLuint vao;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        std::vector<float> pos;
        std::vector<float> norm;
        std::vector<GLuint> idx;

        struct Face { glm::vec3 n; glm::vec3 v[4]; };
        Face faces[6] = {
            { { 0, 0, 1}, { {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1} } }, // Frente
            { { 0, 0,-1}, { { 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1} } }, // Trás
            { { 0, 1, 0}, { {-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1} } }, // Topo
            { { 0,-1, 0}, { {-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1} } }, // Base
            { { 1, 0, 0}, { { 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1} } }, // Direita
            { {-1, 0, 0}, { {-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1} } }  // Esquerda
        };

        for (int f = 0; f < 6; ++f) {
            GLuint base = (GLuint)(pos.size() / 4);
            for (int v = 0; v < 4; ++v) {
                pos.push_back(faces[f].v[v].x);
                pos.push_back(faces[f].v[v].y);
                pos.push_back(faces[f].v[v].z);
                pos.push_back(1.0f);

                norm.push_back(faces[f].n.x);
                norm.push_back(faces[f].n.y);
                norm.push_back(faces[f].n.z);
                norm.push_back(0.0f);
            }
            idx.push_back(base + 0); idx.push_back(base + 1); idx.push_back(base + 2);
            idx.push_back(base + 0); idx.push_back(base + 2); idx.push_back(base + 3);
        }

        GLuint vbo_pos, vbo_norm, ebo;
        glGenBuffers(1, &vbo_pos);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_pos);
        glBufferData(GL_ARRAY_BUFFER, pos.size() * sizeof(float), pos.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(0);

        glGenBuffers(1, &vbo_norm);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_norm);
        glBufferData(GL_ARRAY_BUFFER, norm.size() * sizeof(float), norm.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1);

        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(GLuint), idx.data(), GL_STATIC_DRAW);
        glBindVertexArray(0);

        SceneObject cube_obj;
        cube_obj.name = "the_cube";
        cube_obj.first_index = 0;
        cube_obj.num_indices = idx.size();
        cube_obj.rendering_mode = GL_TRIANGLES;
        cube_obj.vertex_array_object_id = vao;
        cube_obj.bbox_min = glm::vec3(-1.0f);
        cube_obj.bbox_max = glm::vec3( 1.0f);
        g_VirtualScene["the_cube"] = cube_obj;
    }

    // 2. CILINDRO UNITÁRIO (Raio 1 em XZ, Altura Y em [-1, 1]) para as caçapas encrustadas e o taco
    {
        GLuint vao;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        std::vector<float> pos;
        std::vector<float> norm;
        std::vector<GLuint> idx;
        const int slices = 32;

        // Parede lateral cilíndrica + tampas
        for (int i = 0; i <= slices; ++i) {
            float ang = (2.0f * 3.14159265f * i) / slices;
            float c = std::cos(ang), s = std::sin(ang);
            // Vértice inferior e superior da lateral
            pos.insert(pos.end(), { c, -1.0f, s, 1.0f,  c, 1.0f, s, 1.0f });
            norm.insert(norm.end(), { c, 0.0f, s, 0.0f, c, 0.0f, s, 0.0f });
        }
        for (int i = 0; i < slices; ++i) {
            GLuint b = i * 2;
            idx.insert(idx.end(), { b, b+2, b+3,  b, b+3, b+1 });
        }

        // Tampa superior (Y = 1)
        GLuint top_center = (GLuint)(pos.size() / 4);
        pos.insert(pos.end(), { 0.0f, 1.0f, 0.0f, 1.0f });
        norm.insert(norm.end(), { 0.0f, 1.0f, 0.0f, 0.0f });
        for (int i = 0; i <= slices; ++i) {
            float ang = (2.0f * 3.14159265f * i) / slices;
            pos.insert(pos.end(), { std::cos(ang), 1.0f, std::sin(ang), 1.0f });
            norm.insert(norm.end(), { 0.0f, 1.0f, 0.0f, 0.0f });
        }
        for (int i = 0; i < slices; ++i) {
            idx.insert(idx.end(), { top_center, top_center + 1 + i + 1, top_center + 1 + i });
        }

        GLuint vbo_pos, vbo_norm, ebo;
        glGenBuffers(1, &vbo_pos);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_pos);
        glBufferData(GL_ARRAY_BUFFER, pos.size() * sizeof(float), pos.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(0);

        glGenBuffers(1, &vbo_norm);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_norm);
        glBufferData(GL_ARRAY_BUFFER, norm.size() * sizeof(float), norm.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1);

        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(GLuint), idx.data(), GL_STATIC_DRAW);
        glBindVertexArray(0);

        SceneObject cyl_obj;
        cyl_obj.name = "the_cylinder";
        cyl_obj.first_index = 0;
        cyl_obj.num_indices = idx.size();
        cyl_obj.rendering_mode = GL_TRIANGLES;
        cyl_obj.vertex_array_object_id = vao;
        cyl_obj.bbox_min = glm::vec3(-1.0f);
        cyl_obj.bbox_max = glm::vec3( 1.0f);
        g_VirtualScene["the_cylinder"] = cyl_obj;
    }
}


int main(int argc, char* argv[])
{
    int success = glfwInit();
    if (!success)
    {
        fprintf(stderr, "ERROR: glfwInit() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    glfwSetErrorCallback(ErrorCallback);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    #ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    #endif
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1024, 768, "Dacomp Simulator - Sinuca 3D (INF01047)", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        fprintf(stderr, "ERROR: glfwCreateWindow() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    glfwSetKeyCallback(window, KeyCallback);
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    glfwSetCursorPosCallback(window, CursorPosCallback);
    glfwSetScrollCallback(window, ScrollCallback);
    glfwMakeContextCurrent(window);
    gladLoadGLLoader((GLADloadproc) glfwGetProcAddress);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    FramebufferSizeCallback(window, 1024, 768);

    LoadShadersFromFiles();

   const char* sphere_path = nullptr;
    const char* plane_path = nullptr;
    const char* bunny_path = nullptr;
    const char* s_candidates[] = { "data/sphere.obj", "../../data/sphere.obj", "../data/sphere.obj" };
    const char* p_candidates[] = { "data/plane.obj", "../../data/plane.obj", "../data/plane.obj" };
    const char* b_candidates[] = { "data/bunny.obj", "../../data/bunny.obj", "../data/bunny.obj" };

    for (int i = 0; i < 3; ++i) {
        std::ifstream f(s_candidates[i]);
        if (f.good()) {
            sphere_path = s_candidates[i];
            plane_path = p_candidates[i];
            bunny_path = b_candidates[i];
            break;
        }
    }

    if (!sphere_path) {
        fprintf(stderr, "ERRO: Nao foi possivel encontrar a pasta data/ com sphere.obj.\n");
        std::exit(EXIT_FAILURE);
    }

    ObjModel spheremodel(sphere_path);
    ComputeNormals(&spheremodel);
    BuildTrianglesAndAddToVirtualScene(&spheremodel);

    ObjModel planemodel(plane_path);
    ComputeNormals(&planemodel);
    BuildTrianglesAndAddToVirtualScene(&planemodel);

    ObjModel bunnymodel(bunny_path);
    ComputeNormals(&bunnymodel);
    BuildTrianglesAndAddToVirtualScene(&bunnymodel);
    BuildProceduralMeshes();

    TextRendering_Init();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // Inicializa as 16 bolas na mesa
    InitPoolBalls(g_Balls);

    double prev_time = glfwGetTime();

    while (!glfwWindowShouldClose(window))
    {
        // Cálculo de Delta t para física e animações independentes de hardware
        double current_time = glfwGetTime();
        float delta_t = (float)(current_time - prev_time);
        prev_time = current_time;

        glClearColor(0.12f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(g_GpuProgramID);

        bool balls_stopped = AreAllBallsStopped(g_Balls);

        // Controle de inclinação do taco (Cabrito) ou movimentação da Câmera Livre
        if (g_CameraMode == 1)
        {
            // Vetores de direção da Câmera Livre
            glm::vec4 view_dir = glm::vec4(
                -std::cos(g_FreeCamPhi) * std::sin(g_FreeCamTheta),
                 std::sin(g_FreeCamPhi),
                -std::cos(g_FreeCamPhi) * std::cos(g_FreeCamTheta),
                 0.0f
            );
            glm::vec4 up_vec = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
            glm::vec4 right_dir = crossproduct(view_dir, up_vec);
            right_dir = right_dir / norm(right_dir);

            float cam_speed = 2.2f * delta_t;
            if (g_KeyW) g_FreeCamPosition += view_dir * cam_speed;
            if (g_KeyS) g_FreeCamPosition -= view_dir * cam_speed;
            if (g_KeyD) g_FreeCamPosition += right_dir * cam_speed;
            if (g_KeyA) g_FreeCamPosition -= right_dir * cam_speed;
            g_FreeCamPosition.w = 1.0f;
        }
        else
        {
            // No modo Look-At, W e S inclinam o taco verticalmente para executar o "cabrito"
            if (g_KeyW) g_CueElevation = std::min(0.75f, g_CueElevation + 0.8f * delta_t);
            if (g_KeyS) g_CueElevation = std::max(0.00f, g_CueElevation - 0.8f * delta_t);
        }

        // Transformação controlada pelo usuário: Movimentação da bola branca com as setas (Ball-in-Hand)
        if (balls_stopped && g_Balls[0].active)
        {
            float move_speed = 0.9f * delta_t;
            if (g_KeyUp)    g_Balls[0].position.z -= move_speed;
            if (g_KeyDown)  g_Balls[0].position.z += move_speed;
            if (g_KeyLeft)  g_Balls[0].position.x -= move_speed;
            if (g_KeyRight) g_Balls[0].position.x += move_speed;
            CheckAndResolveTableCollision(g_Balls[0]);
        }

        // Carregamento da força do taco com ESPAÇO
        if (balls_stopped && g_KeySpace)
        {
            g_CueCharging = true;
            g_CuePower = std::min(6.5f, g_CuePower + 4.0f * delta_t);
        }
        else if (g_CueCharging && !g_KeySpace)
        {
            if (g_CuePower > 0.15f)
            {
                ApplyCueStrike(g_Balls[0], g_CameraTheta, g_CueElevation, g_CuePower);
            }
            g_CueCharging = false;
            g_CuePower = 0.0f;
        }

        // Atualização física das 16 bolas e colisões (collisions.cpp)
        UpdatePhysics(g_Balls, delta_t, g_ChallengeMode, g_ObstaclePos, g_ObstacleRadius);

        // Definição da View Matrix de acordo com a câmera ativa
        glm::mat4 view;
        glm::vec4 up_vector = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);

        if (g_CameraMode == 0)
        {
            // CÂMERA 1: Look-At Orbital focada na Bola Branca
            glm::vec3 target = g_Balls[0].position;
            glm::vec4 lookat_point = glm::vec4(target.x, target.y, target.z, 1.0f);
            float r = g_CameraDistance;
            float y = target.y + r * std::sin(g_CameraPhi);
            float z = target.z + r * std::cos(g_CameraPhi) * std::cos(g_CameraTheta);
            float x = target.x + r * std::cos(g_CameraPhi) * std::sin(g_CameraTheta);
            glm::vec4 camera_position = glm::vec4(x, y, z, 1.0f);
            glm::vec4 view_vector = lookat_point - camera_position;
            view = Matrix_Camera_View(camera_position, view_vector, up_vector);
        }
        else if (g_CameraMode == 1)
        {
            // CÂMERA 2: Câmera Livre (1ª pessoa com WASD + Mouse)
            glm::vec4 view_vector = glm::vec4(
                -std::cos(g_FreeCamPhi) * std::sin(g_FreeCamTheta),
                 std::sin(g_FreeCamPhi),
                -std::cos(g_FreeCamPhi) * std::cos(g_FreeCamTheta),
                 0.0f
            );
            view = Matrix_Camera_View(g_FreeCamPosition, view_vector, up_vector);
        }
        else
        {
            // CÂMERA 3: Voo Cinematográfico sobre Curva de Bézier Cúbica (Requisito Bézier)
            g_BezierT += 0.18f * delta_t;
            if (g_BezierT > 1.0f) g_BezierT -= 1.0f;

            glm::vec4 p0(-2.2f, 1.9f,  2.6f, 1.0f);
            glm::vec4 p1( 2.8f, 2.5f,  1.2f, 1.0f);
            glm::vec4 p2(-2.8f, 2.2f, -1.5f, 1.0f);
            glm::vec4 p3( 2.0f, 1.7f, -2.6f, 1.0f);

            glm::vec4 cam_pos = EvaluateCubicBezier(g_BezierT, p0, p1, p2, p3);
            glm::vec4 center_table(0.0f, 0.0f, 0.0f, 1.0f);
            view = Matrix_Camera_View(cam_pos, center_table - cam_pos, up_vector);
        }

        glm::mat4 projection = Matrix_Perspective(3.141592f / 3.0f, g_ScreenRatio, -0.05f, -30.0f);
        glUniformMatrix4fv(g_view_uniform, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(g_projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));

       // 1. Desenha o Tampo de Feltro Verde Retangular (object_id = 1)
        glm::mat4 model = Matrix_Translate(0.0f, TABLE_SURFACE_Y - 0.02f, 0.0f)
                        * Matrix_Scale(TABLE_HALF_WIDTH + 0.09f, 0.02f, TABLE_HALF_LENGTH + 0.09f);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(g_object_id_uniform, 1);
        DrawVirtualObject("the_cube");

        // 2. Desenha as 6 Tabelas Internas de Feltro Verde (com recortes para as 6 caçapas)
        const float c_gap = POCKET_RADIUS * 1.15f;
        const float s_gap = POCKET_RADIUS * 1.05f;
        float side_seg_len = (TABLE_HALF_LENGTH - c_gap - s_gap) * 0.5f;
        float side_seg_z   = s_gap + side_seg_len;
        float end_seg_len  = TABLE_HALF_WIDTH - c_gap;

        // 4 Segmentos de tabela nas laterais longas (Esquerda Superior/Inferior e Direita Superior/Inferior)
        float x_rails[2] = { -TABLE_HALF_WIDTH - 0.03f, TABLE_HALF_WIDTH + 0.03f };
        float z_rails[2] = { -side_seg_z, side_seg_z };
        for (int ix = 0; ix < 2; ++ix) {
            for (int iz = 0; iz < 2; ++iz) {
                model = Matrix_Translate(x_rails[ix], 0.035f, z_rails[iz])
                      * Matrix_Scale(0.03f, 0.035f, side_seg_len);
                glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
                DrawVirtualObject("the_cube");
            }
        }
        // 2 Segmentos de tabela nas cabeceiras (Topo e Base)
        model = Matrix_Translate(0.0f, 0.035f, -TABLE_HALF_LENGTH - 0.03f) * Matrix_Scale(end_seg_len, 0.035f, 0.03f);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
        DrawVirtualObject("the_cube");

        model = Matrix_Translate(0.0f, 0.035f, TABLE_HALF_LENGTH + 0.03f) * Matrix_Scale(end_seg_len, 0.035f, 0.03f);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
        DrawVirtualObject("the_cube");

        // 3. Desenha a Moldura Externa Retangular de Madeira Escura + Saia + 4 Pernas (object_id = 2)
        glUniform1i(g_object_id_uniform, 2);
        const float frame_w = 0.09f;
        const float outer_x = TABLE_HALF_WIDTH + 0.06f + frame_w;
        const float outer_z = TABLE_HALF_LENGTH + 0.06f + frame_w;

        // Bordas longas de madeira (Esquerda e Direita)
        model = Matrix_Translate(-TABLE_HALF_WIDTH - 0.06f - frame_w * 0.5f, 0.04f, 0.0f) * Matrix_Scale(frame_w * 0.5f, 0.05f, outer_z);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
        DrawVirtualObject("the_cube");

        model = Matrix_Translate(TABLE_HALF_WIDTH + 0.06f + frame_w * 0.5f, 0.04f, 0.0f) * Matrix_Scale(frame_w * 0.5f, 0.05f, outer_z);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
        DrawVirtualObject("the_cube");

        // Bordas curtas de madeira (Topo e Base)
        model = Matrix_Translate(0.0f, 0.04f, -TABLE_HALF_LENGTH - 0.06f - frame_w * 0.5f) * Matrix_Scale(outer_x, 0.05f, frame_w * 0.5f);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
        DrawVirtualObject("the_cube");

        model = Matrix_Translate(0.0f, 0.04f, TABLE_HALF_LENGTH + 0.06f + frame_w * 0.5f) * Matrix_Scale(outer_x, 0.05f, frame_w * 0.5f);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
        DrawVirtualObject("the_cube");

        // Caixa inferior (Saia da mesa) e 4 Pernas retangulares robustas (como na Imagem 1 do SPEC.md)
        model = Matrix_Translate(0.0f, -0.18f, 0.0f) * Matrix_Scale(TABLE_HALF_WIDTH + 0.08f, 0.14f, TABLE_HALF_LENGTH + 0.08f);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
        DrawVirtualObject("the_cube");

        float leg_x[2] = { -TABLE_HALF_WIDTH * 0.75f, TABLE_HALF_WIDTH * 0.75f };
        float leg_z[2] = { -TABLE_HALF_LENGTH * 0.75f, TABLE_HALF_LENGTH * 0.75f };
        for (int lx = 0; lx < 2; ++lx) {
            for (int lz = 0; lz < 2; ++lz) {
                model = Matrix_Translate(leg_x[lx], -0.55f, leg_z[lz]) * Matrix_Scale(0.16f, 0.35f, 0.16f);
                glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
                DrawVirtualObject("the_cube");
            }
        }

        // 4. Desenha as 6 Caçapas Cilíndricas Encrustadas + Acabamento Dourado nas Quinas
        float pockets[6][2];
        GetPocketPositions(pockets);
        for (int i = 0; i < 6; ++i)
        {
            // Cavidade escura encrustada na borda (object_id = 4)
            glUniform1i(g_object_id_uniform, 4);
            model = Matrix_Translate(pockets[i][0], 0.005f, pockets[i][1])
                  * Matrix_Scale(POCKET_RADIUS, 0.042f, POCKET_RADIUS);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            DrawVirtualObject("the_cylinder");

            // Protetor metálico dourado na borda externa da caçapa (object_id = 7, como na Imagem 1)
            glUniform1i(g_object_id_uniform, 7);
            float placa_x = pockets[i][0] + ((pockets[i][0] < 0) ? -0.045f : 0.045f);
            float placa_z = pockets[i][1] + ((pockets[i][1] < -0.5f) ? -0.045f : ((pockets[i][1] > 0.5f) ? 0.045f : 0.0f));
            model = Matrix_Translate(placa_x, 0.055f, placa_z)
                  * Matrix_Scale(0.095f, 0.040f, 0.095f);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
            DrawVirtualObject("the_cube");
        }

        // 5. Desenha as 16 Bolas Instanciadas (object_id = 0) + Sombras Planares (object_id = 6)
        glm::vec4 light_pos(0.0f, 2.8f, 0.0f, 1.0f);
        glm::mat4 shadow_proj = Matrix_PlanarShadow(light_pos, TABLE_SURFACE_Y + 0.0015f);

        for (size_t i = 0; i < g_Balls.size(); ++i)
        {
            if (!g_Balls[i].active) continue;

            glm::mat4 ball_model = Matrix_Translate(g_Balls[i].position.x, g_Balls[i].position.y, g_Balls[i].position.z)
                                 * g_Balls[i].rotation
                                 * Matrix_Scale(BALL_RADIUS, BALL_RADIUS, BALL_RADIUS);

            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(ball_model));
            glUniform1i(g_object_id_uniform, 0);
            glUniform1i(g_ball_number_uniform, g_Balls[i].id);
            DrawVirtualObject("the_sphere");

            // Só projeta sombra planar no feltro se a bola estiver acima do tampo da mesa
            if (!g_Balls[i].falling_in_pocket && g_Balls[i].position.y >= TABLE_SURFACE_Y + BALL_RADIUS * 0.9f)
            {
                glm::mat4 shadow_model = shadow_proj * ball_model;
                glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(shadow_model));
                glUniform1i(g_object_id_uniform, 6);
                DrawVirtualObject("the_sphere");
            }
        }

        // 6. Desenha o Obstáculo do Modo Desafio (Coelho Dourado no centro da mesa)
        if (g_ChallengeMode)
        {
            glm::mat4 bunny_model = Matrix_Translate(g_ObstaclePos.x, g_ObstaclePos.y, g_ObstaclePos.z)
                                  * Matrix_Scale(0.14f, 0.14f, 0.14f);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(bunny_model));
            glUniform1i(g_object_id_uniform, 5);
            DrawVirtualObject("the_bunny");
        }

        // 7. Desenha os Tacos de Sinuca usando a malha cilíndrica ("the_cylinder")
        glUniform1i(g_object_id_uniform, 3);
        if (balls_stopped && g_Balls[0].active)
        {
            float pullback = 0.58f + g_CuePower * 0.08f;
            glm::vec3 bp = g_Balls[0].position;
            glm::mat4 cue_model = Matrix_Translate(bp.x, bp.y, bp.z)
                                * Matrix_Rotate_Y(g_CameraTheta)
                                * Matrix_Rotate_X(-g_CueElevation)
                                * Matrix_Translate(0.0f, 0.0f, pullback)
                                * Matrix_Rotate_X(3.14159265f * 0.5f)
                                * Matrix_Scale(0.011f, 0.48f, 0.011f);
            glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(cue_model));
            DrawVirtualObject("the_cylinder");
        }

        // Segundo taco decorativo apoiado sobre a mesa
        glm::mat4 deco_cue = Matrix_Translate(-0.35f, 0.085f, -1.55f)
                           * Matrix_Rotate_Y(1.15f)
                           * Matrix_Rotate_X(3.14159265f * 0.5f)
                           * Matrix_Scale(0.011f, 0.48f, 0.011f);
        glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(deco_cue));
        DrawVirtualObject("the_cylinder");

        // Segundo taco decorativo apoiado na borda da mesa (como na Imagem 1 do SPEC.md)
        // glm::mat4 deco_cue = Matrix_Translate(-0.4f, 0.09f, -1.8f)
        //                   * Matrix_Rotate_Y(1.2f)
        //                   * Matrix_Scale(0.012f, 0.012f, 0.48f);
        // glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(deco_cue));
        //DrawVirtualObject("the_sphere");

        // HUD Informativo na tela
        char hud[256];
        const char* cam_names[] = { "Look-At (Mira)", "Livre (WASD)", "Replay Bezier" };
        snprintf(hud, sizeof(hud), "Camera [C]: %s | Elevacao Cabrito [W/S]: %.0f graus | Forca [ESPACO]: %.1f | Desafio [M]: %s | Reset [R]",
                 cam_names[g_CameraMode], g_CueElevation * (180.0f / 3.14159f), g_CuePower, g_ChallengeMode ? "ON" : "OFF");
        TextRendering_PrintString(window, hud, -0.95f, -0.92f, 0.85f);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void LoadShadersFromFiles()
{
    // Testa os possíveis caminhos relativos dependendo de onde o binário foi disparado
    const char* v_paths[] = { "src/shader_vertex.glsl", "../../src/shader_vertex.glsl", "../src/shader_vertex.glsl" };
    const char* f_paths[] = { "src/shader_fragment.glsl", "../../src/shader_fragment.glsl", "../src/shader_fragment.glsl" };

    const char* vertex_file = nullptr;
    const char* fragment_file = nullptr;

    for (int i = 0; i < 3; ++i) {
        std::ifstream f(v_paths[i]);
        if (f.good()) {
            vertex_file = v_paths[i];
            break;
        }
    }

    for (int i = 0; i < 3; ++i) {
        std::ifstream f(f_paths[i]);
        if (f.good()) {
            fragment_file = f_paths[i];
            break;
        }
    }

    if (!vertex_file || !fragment_file) {
        fprintf(stderr, "ERRO CRITICO: Nao foi possivel encontrar shader_vertex.glsl ou shader_fragment.glsl em nenhum caminho relativo.\n");
        std::exit(EXIT_FAILURE);
    }

    printf("Carregando shaders de: %s e %s\n", vertex_file, fragment_file);

    GLuint vertex_shader_id = LoadShader_Vertex(vertex_file);
    GLuint fragment_shader_id = LoadShader_Fragment(fragment_file);

    if (g_GpuProgramID != 0)
        glDeleteProgram(g_GpuProgramID);

    g_GpuProgramID = CreateGpuProgram(vertex_shader_id, fragment_shader_id);
    g_model_uniform       = glGetUniformLocation(g_GpuProgramID, "model");
    g_view_uniform        = glGetUniformLocation(g_GpuProgramID, "view");
    g_projection_uniform  = glGetUniformLocation(g_GpuProgramID, "projection");
    g_object_id_uniform   = glGetUniformLocation(g_GpuProgramID, "object_id");
    g_ball_number_uniform = glGetUniformLocation(g_GpuProgramID, "ball_number");
}

void DrawVirtualObject(const char* object_name)
{
    glBindVertexArray(g_VirtualScene[object_name].vertex_array_object_id);
    glDrawElements(
        g_VirtualScene[object_name].rendering_mode,
        g_VirtualScene[object_name].num_indices,
        GL_UNSIGNED_INT,
        (void*)(g_VirtualScene[object_name].first_index * sizeof(GLuint))
    );
    glBindVertexArray(0);
}

GLuint LoadShader_Vertex(const char* filename)
{
    GLuint vertex_shader_id = glCreateShader(GL_VERTEX_SHADER);
    LoadShader(filename, vertex_shader_id);
    return vertex_shader_id;
}

GLuint LoadShader_Fragment(const char* filename)
{
    GLuint fragment_shader_id = glCreateShader(GL_FRAGMENT_SHADER);
    LoadShader(filename, fragment_shader_id);
    return fragment_shader_id;
}

void LoadShader(const char* filename, GLuint shader_id)
{
    std::ifstream file;
    try {
        file.exceptions(std::ifstream::failbit);
        file.open(filename);
    } catch ( std::exception& e ) {
        fprintf(stderr, "ERROR: Cannot open file \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }
    std::stringstream shader;
    shader << file.rdbuf();
    std::string str = shader.str();
    const GLchar* shader_string = str.c_str();
    const GLint   shader_string_length = static_cast<GLint>( str.length() );
    glShaderSource(shader_id, 1, &shader_string, &shader_string_length);
    glCompileShader(shader_id);

    GLint compiled_ok;
    glGetShaderiv(shader_id, GL_COMPILE_STATUS, &compiled_ok);
    GLint log_length = 0;
    glGetShaderiv(shader_id, GL_INFO_LOG_LENGTH, &log_length);
    GLchar* log = new GLchar[log_length];
    glGetShaderInfoLog(shader_id, log_length, &log_length, log);
    if ( log_length != 0 )
    {
        if ( !compiled_ok )
        {
            fprintf(stderr, "ERROR: OpenGL compilation of \"%s\" failed.\n%s\n", filename, log);
            std::exit(EXIT_FAILURE);
        }
    }
    delete [] log;
}

void ComputeNormals(ObjModel* model)
{
    if ( !model->attrib.normals.empty() )
        return;

    size_t num_vertices = model->attrib.vertices.size() / 3;
    std::vector<int> num_triangles_per_vertex(num_vertices, 0);
    std::vector<glm::vec4> vertex_normals(num_vertices, glm::vec4(0.0f,0.0f,0.0f,0.0f));

    for (size_t shape = 0; shape < model->shapes.size(); ++shape)
    {
        size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();
        for (size_t triangle = 0; triangle < num_triangles; ++triangle)
        {
            assert(model->shapes[shape].mesh.num_face_vertices[triangle] == 3);
            glm::vec4  vertices[3];
            for (size_t vertex = 0; vertex < 3; ++vertex)
            {
                tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                const float vx = model->attrib.vertices[3*idx.vertex_index + 0];
                const float vy = model->attrib.vertices[3*idx.vertex_index + 1];
                const float vz = model->attrib.vertices[3*idx.vertex_index + 2];
                vertices[vertex] = glm::vec4(vx,vy,vz,1.0);
            }
            const glm::vec4 a = vertices[0];
            const glm::vec4 b = vertices[1];
            const glm::vec4 c = vertices[2];
            const glm::vec4 n = crossproduct(b-a,c-a);
            for (size_t vertex = 0; vertex < 3; ++vertex)
            {
                tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                num_triangles_per_vertex[idx.vertex_index] += 1;
                vertex_normals[idx.vertex_index] += n;
                model->shapes[shape].mesh.indices[3*triangle + vertex].normal_index = idx.vertex_index;
            }
        }
    }
    model->attrib.normals.resize( 3*num_vertices );
    for (size_t i = 0; i < vertex_normals.size(); ++i)
    {
        glm::vec4 n = vertex_normals[i] / (float)num_triangles_per_vertex[i];
        n /= norm(n);
        model->attrib.normals[3*i + 0] = n.x;
        model->attrib.normals[3*i + 1] = n.y;
        model->attrib.normals[3*i + 2] = n.z;
    }
}

void BuildTrianglesAndAddToVirtualScene(ObjModel* model)
{
    GLuint vertex_array_object_id;
    glGenVertexArrays(1, &vertex_array_object_id);
    glBindVertexArray(vertex_array_object_id);

    std::vector<GLuint> indices;
    std::vector<float>  model_coefficients;
    std::vector<float>  normal_coefficients;
    std::vector<float>  texture_coefficients;

    for (size_t shape = 0; shape < model->shapes.size(); ++shape)
    {
        size_t first_index = indices.size();
        size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

        const float minval = std::numeric_limits<float>::min();
        const float maxval = std::numeric_limits<float>::max();
        glm::vec3 bbox_min = glm::vec3(maxval,maxval,maxval);
        glm::vec3 bbox_max = glm::vec3(minval,minval,minval);

        for (size_t triangle = 0; triangle < num_triangles; ++triangle)
        {
            assert(model->shapes[shape].mesh.num_face_vertices[triangle] == 3);
            for (size_t vertex = 0; vertex < 3; ++vertex)
            {
                tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                indices.push_back(first_index + 3*triangle + vertex);

                const float vx = model->attrib.vertices[3*idx.vertex_index + 0];
                const float vy = model->attrib.vertices[3*idx.vertex_index + 1];
                const float vz = model->attrib.vertices[3*idx.vertex_index + 2];
                model_coefficients.push_back( vx );
                model_coefficients.push_back( vy );
                model_coefficients.push_back( vz );
                model_coefficients.push_back( 1.0f );

                bbox_min.x = std::min(bbox_min.x, vx);
                bbox_min.y = std::min(bbox_min.y, vy);
                bbox_min.z = std::min(bbox_min.z, vz);
                bbox_max.x = std::max(bbox_max.x, vx);
                bbox_max.y = std::max(bbox_max.y, vy);
                bbox_max.z = std::max(bbox_max.z, vz);

                if ( idx.normal_index != -1 )
                {
                    const float nx = model->attrib.normals[3*idx.normal_index + 0];
                    const float ny = model->attrib.normals[3*idx.normal_index + 1];
                    const float nz = model->attrib.normals[3*idx.normal_index + 2];
                    normal_coefficients.push_back( nx );
                    normal_coefficients.push_back( ny );
                    normal_coefficients.push_back( nz );
                    normal_coefficients.push_back( 0.0f );
                }
                if ( idx.texcoord_index != -1 )
                {
                    const float u = model->attrib.texcoords[2*idx.texcoord_index + 0];
                    const float v = model->attrib.texcoords[2*idx.texcoord_index + 1];
                    texture_coefficients.push_back( u );
                    texture_coefficients.push_back( v );
                }
            }
        }

        size_t last_index = indices.size() - 1;
        SceneObject theobject;
        theobject.name           = model->shapes[shape].name;
        theobject.first_index    = first_index;
        theobject.num_indices    = last_index - first_index + 1;
        theobject.rendering_mode = GL_TRIANGLES;
        theobject.vertex_array_object_id = vertex_array_object_id;
        theobject.bbox_min = bbox_min;
        theobject.bbox_max = bbox_max;
        g_VirtualScene[model->shapes[shape].name] = theobject;
    }

    GLuint VBO_model_coefficients_id;
    glGenBuffers(1, &VBO_model_coefficients_id);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_model_coefficients_id);
    glBufferData(GL_ARRAY_BUFFER, model_coefficients.size() * sizeof(float), model_coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if ( !normal_coefficients.empty() )
    {
        GLuint VBO_normal_coefficients_id;
        glGenBuffers(1, &VBO_normal_coefficients_id);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_normal_coefficients_id);
        glBufferData(GL_ARRAY_BUFFER, normal_coefficients.size() * sizeof(float), normal_coefficients.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    if ( !texture_coefficients.empty() )
    {
        GLuint VBO_texture_coefficients_id;
        glGenBuffers(1, &VBO_texture_coefficients_id);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_texture_coefficients_id);
        glBufferData(GL_ARRAY_BUFFER, texture_coefficients.size() * sizeof(float), texture_coefficients.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(2);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    GLuint indices_id;
    glGenBuffers(1, &indices_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices_id);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
    glBindVertexArray(0);
}

GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id)
{
    GLuint program_id = glCreateProgram();
    glAttachShader(program_id, vertex_shader_id);
    glAttachShader(program_id, fragment_shader_id);
    glLinkProgram(program_id);
    GLint linked_ok = GL_FALSE;
    glGetProgramiv(program_id, GL_LINK_STATUS, &linked_ok);
    if ( linked_ok == GL_FALSE )
    {
        GLint log_length = 0;
        glGetProgramiv(program_id, GL_INFO_LOG_LENGTH, &log_length);
        GLchar* log = new GLchar[log_length];
        glGetProgramInfoLog(program_id, log_length, &log_length, log);
        fprintf(stderr, "ERROR: OpenGL linking of program failed.\n%s\n", log);
        delete [] log;
        std::exit(EXIT_FAILURE);
    }
    return program_id;
}

void FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    g_ScreenRatio = (float)width / height;
}

double g_LastCursorPosX, g_LastCursorPosY;

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_LeftMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        g_LeftMouseButtonPressed = false;
    }
}

void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (!g_LeftMouseButtonPressed)
        return;

    float dx = (float)(xpos - g_LastCursorPosX);
    float dy = (float)(ypos - g_LastCursorPosY);

    if (g_CameraMode == 0)
    {
        g_CameraTheta -= 0.008f * dx;
        g_CameraPhi   += 0.008f * dy;
        g_CameraPhi = std::max(0.10f, std::min(1.45f, g_CameraPhi));
    }
    else if (g_CameraMode == 1)
    {
        g_FreeCamTheta -= 0.006f * dx;
        g_FreeCamPhi   -= 0.006f * dy;
        g_FreeCamPhi = std::max(-1.45f, std::min(1.45f, g_FreeCamPhi));
    }

    g_LastCursorPosX = xpos;
    g_LastCursorPosY = ypos;
}

void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    g_CameraDistance -= 0.12f * (float)yoffset;
    g_CameraDistance = std::max(0.5f, std::min(4.5f, g_CameraDistance));
}

void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mod)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);

    bool pressed = (action != GLFW_RELEASE);
    if (key == GLFW_KEY_W)     g_KeyW = pressed;
    if (key == GLFW_KEY_S)     g_KeyS = pressed;
    if (key == GLFW_KEY_A)     g_KeyA = pressed;
    if (key == GLFW_KEY_D)     g_KeyD = pressed;
    if (key == GLFW_KEY_UP)    g_KeyUp = pressed;
    if (key == GLFW_KEY_DOWN)  g_KeyDown = pressed;
    if (key == GLFW_KEY_LEFT)  g_KeyLeft = pressed;
    if (key == GLFW_KEY_RIGHT) g_KeyRight = pressed;
    if (key == GLFW_KEY_SPACE) g_KeySpace = pressed;

    if (action == GLFW_PRESS)
    {
        // Alterna entre Câmera Look-At (0), Câmera Livre (1) e Replay Bézier (2)
        if (key == GLFW_KEY_C)
            g_CameraMode = (g_CameraMode + 1) % 3;

        // Alterna o Modo Desafio (coloca o Coelho no centro da mesa para pular com "cabrito")
        if (key == GLFW_KEY_M)
            g_ChallengeMode = !g_ChallengeMode;

        // Reinicia a mesa de sinuca
        if (key == GLFW_KEY_R)
            InitPoolBalls(g_Balls);

        // Recarrega os shaders em tempo real
        if (key == GLFW_KEY_H)
            LoadShadersFromFiles();
    }
}

void ErrorCallback(int error, const char* description)
{
    fprintf(stderr, "ERROR: GLFW: %s\n", description);
}
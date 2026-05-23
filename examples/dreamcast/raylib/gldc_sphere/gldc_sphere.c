#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <GL/gl.h>
#include <stdlib.h>
#include <string.h>

#define WAVE_FILE "/rd/electronebl_22k_mono_pcm16.wav"
#ifndef AUDIO_DEVICE_PERIOD_SIZE_IN_FRAMES
#define AUDIO_DEVICE_PERIOD_SIZE_IN_FRAMES 2048
#endif

typedef unsigned int Flags;

#define LIGHTS (1u << 0)
#define INDEXED (1u << 1)
#define WIRES (1u << 2)
#define POINTS (1u << 3)

static Flags flags = LIGHTS;

static const int sizes[] = {6, 8, 10, 22, 23, 24, 45, 53, 55};
static const int size_count = sizeof(sizes) / sizeof(sizes[0]);
static int size_index = 0;

static Mesh mesh = {0};
static Mesh flat_mesh = {0};

static Model model = {0};
static Model flat_model = {0};

static inline void fill_mesh_colors(Color* colors, const float* vertices, int vertex_count);
static Mesh index_mesh(const Mesh* src);
static void update_mesh_normals_flat(float* normals, const float* vertices, int triangle_count);

int main(void) {
    InitWindow(640, 480, "sphere test");

    InitAudioDevice();
    SetAudioStreamBufferSizeDefault(AUDIO_DEVICE_PERIOD_SIZE_IN_FRAMES);
    Wave wave = LoadWave(WAVE_FILE);
    AudioStream audio_stream = LoadAudioStream(wave.sampleRate, wave.sampleSize, wave.channels);
    int audio_cursor = 0;
    PlayAudioStream(audio_stream);

    Camera3D camera = {
        .position = (Vector3){0.0, 0.0f, 2.0f},
        .target = (Vector3){0.0f, 0.0f, 0.0f},
        .up = (Vector3){0.0f, 1.0f, 0.0f},
        .fovy = 4.66f,
        .projection = CAMERA_ORTHOGRAPHIC,
    };

    flat_mesh = GenMeshSphere(1.0f, sizes[size_index], sizes[size_index]);
    flat_mesh.colors = RL_CALLOC(flat_mesh.vertexCount, sizeof(Color));
    fill_mesh_colors((Color*)flat_mesh.colors, flat_mesh.vertices, flat_mesh.vertexCount);
    update_mesh_normals_flat(flat_mesh.normals, flat_mesh.vertices, flat_mesh.triangleCount);
    flat_model = LoadModelFromMesh(flat_mesh);
    mesh = index_mesh(&flat_mesh);
    model = LoadModelFromMesh(mesh);
    
    while (!WindowShouldClose()) {
        if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_MIDDLE_RIGHT) && IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) {
            break;
        }

        int ring_slice_n_cycle_step = IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT) - IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT);
        if (ring_slice_n_cycle_step) {
            size_index = (size_index + size_count + ring_slice_n_cycle_step) % size_count;
            UnloadModel(flat_model);
            UnloadModel(model);
            flat_mesh = GenMeshSphere(1.0f, sizes[size_index], sizes[size_index]);
            flat_mesh.colors = RL_CALLOC(flat_mesh.vertexCount, sizeof(Color));
            fill_mesh_colors((Color*)flat_mesh.colors, flat_mesh.vertices, flat_mesh.vertexCount);
            update_mesh_normals_flat(flat_mesh.normals, flat_mesh.vertices, flat_mesh.triangleCount);
            flat_model = LoadModelFromMesh(flat_mesh);
            mesh = index_mesh(&flat_mesh);
            model = LoadModelFromMesh(mesh);
        }
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) {
            flags ^= LIGHTS;
        }
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)) {
            flags ^= INDEXED;
        }
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_LEFT)) {
            flags ^= WIRES;
        }
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_UP)) {
            flags ^= POINTS;
        }

        while (IsAudioStreamProcessed(audio_stream)) {
            if (audio_cursor + AUDIO_DEVICE_PERIOD_SIZE_IN_FRAMES > wave.frameCount) {
                audio_cursor = 0;
            }
            UpdateAudioStream(audio_stream, (unsigned char*)wave.data + audio_cursor * wave.channels * (wave.sampleSize / 8), AUDIO_DEVICE_PERIOD_SIZE_IN_FRAMES);
            audio_cursor += AUDIO_DEVICE_PERIOD_SIZE_IN_FRAMES;
        }

        BeginDrawing();
        rlSetLineWidth(1.0f);
        rlSetPointSize(3.0f);
        ClearBackground(BLACK);
        BeginMode3D(camera);

        Model draw_model = ((flags & INDEXED) ? model : flat_model);
        if (flags & LIGHTS) {
            glEnable(GL_COLOR_MATERIAL);
            glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
            glEnable(GL_LIGHTING);
            glEnable(GL_LIGHT0);
            glShadeModel(GL_SMOOTH);
            glLightModelfv(GL_LIGHT_MODEL_AMBIENT, (const GLfloat[]){0.05f, 0.05f, 0.05f, 1.0f});
            glLightfv(GL_LIGHT0, GL_AMBIENT, (const GLfloat[]){0.0f, 0.0f, 0.0f, 1.0f});
            glLightfv(GL_LIGHT0, GL_DIFFUSE, (const GLfloat[]){1.0f, 1.0f, 1.0f, 1.0f});
            glLightfv(GL_LIGHT0, GL_POSITION, (const GLfloat[]){1.5f, 2.0f, 3.0f, 1.0f});
        }

        DrawModelEx(draw_model, (Vector3){0.0f, 0.0f, 0.0f}, (Vector3){0.0f, 1.0f, 0.0f}, (float)GetTime() * 40.0f, (Vector3){1.0f, 1.0f, 1.0f}, WHITE);

        glDisable(GL_LIGHTING);
        glDisable(GL_LIGHT0);
        glDisable(GL_COLOR_MATERIAL);

        if (flags & POINTS) {
            unsigned char* saved_colors = draw_model.meshes[0].colors;
            draw_model.meshes[0].colors = NULL;
            rlEnablePointMode();
            rlDisableDepthTest();

            DrawModelEx(draw_model, (Vector3){0.0f, 0.0f, 0.0f}, (Vector3){0.0f, 1.0f, 0.0f}, (float)GetTime() * 40.0f, (Vector3){1.0f, 1.0f, 1.0f}, BLUE);

            rlEnableDepthTest();
            rlDisablePointMode();
            draw_model.meshes[0].colors = saved_colors;
        }

        if (flags & WIRES) {
            unsigned char* saved_colors = draw_model.meshes[0].colors;
            draw_model.meshes[0].colors = NULL;

            DrawModelWiresEx(
                draw_model, (Vector3){0.0f, 0.0f, 0.0f}, (Vector3){0.0f, 1.0f, 0.0f}, (float)GetTime() * 40.0f, (Vector3){1.0f, 1.0f, 1.0f}, MAGENTA);

            draw_model.meshes[0].colors = saved_colors;
        }

        EndMode3D();

        DrawText("RING/SLICES:", 10, 13, 20, WHITE);
        DrawText(TextFormat("%d", sizes[size_index]), 190, 13, 20, WHITE);
        DrawText("LIGHTS [ A ]:", 10, 41, 20, WHITE);
        DrawText((flags & LIGHTS) ? "ON" : "OFF", 190, 41, 20, WHITE);
        DrawText("TOPOLOGY [ B ]:", 10, 69, 20, WHITE);
        DrawText((flags & INDEXED) ? "INDEXED" : "UNINDEXED", 190, 69, 20, WHITE);
        DrawText("WIRES [ X ]:", 10, 97, 20, WHITE);
        DrawText((flags & WIRES) ? "ON" : "OFF", 190, 97, 20, WHITE);
        DrawText("POINTS [ Y ]:", 10, 125, 20, WHITE);
        DrawText((flags & POINTS) ? "ON" : "OFF", 190, 125, 20, WHITE);
        DrawFPS(10, 153);

        DrawText(TextFormat("TRIANGLES: %d", draw_model.meshes[0].triangleCount), 10, 324, 20, WHITE);
        DrawText(TextFormat("SUBMITTED VERTICES: %d", draw_model.meshes[0].vertexCount), 10, 348, 20, WHITE);
        int approx_vertex_size = 32; //64; //<- could perhaps find the exact GLdc struct sizeof here actually...
        DrawText(TextFormat("VERTEX BYTES: %d", draw_model.meshes[0].vertexCount * approx_vertex_size), 10, 372, 20, WHITE);
        EndDrawing();
    }

    UnloadModel(flat_model);
    UnloadModel(model);
    UnloadAudioStream(audio_stream);
    UnloadWave(wave);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}

static inline void fill_mesh_colors(Color* colors, const float* vertices, int vertex_count) {
    for (int i = 0; i < vertex_count; i++) {
        int vertex = i * 3;
        colors[i] = (Color){
            (unsigned char)((vertices[vertex + 0] + 1.0f) * 127.5f),
            (unsigned char)((vertices[vertex + 1] + 1.0f) * 127.5f),
            (unsigned char)((vertices[vertex + 2] + 1.0f) * 127.5f),
            255,
        };
    }
}

static Mesh index_mesh(const Mesh* src) {
    Mesh dst = {0};
    int index_count = src->triangleCount * 3;
    dst.triangleCount = src->triangleCount;
    dst.vertices = RL_CALLOC(src->vertexCount * 3, sizeof(float));
    dst.normals = RL_CALLOC(src->vertexCount * 3, sizeof(float));
    dst.colors = RL_CALLOC(src->vertexCount, sizeof(Color));
    dst.indices = RL_CALLOC(index_count, sizeof(unsigned short));
    for (int i = 0; i < index_count; i++) {
        int src_vertex = i * 3;
        int dst_index = -1;
        for (int j = 0; j < dst.vertexCount; j++) {
            int dst_vertex = j * 3;
            if (dst.vertices[dst_vertex + 0] == src->vertices[src_vertex + 0] && dst.vertices[dst_vertex + 1] == src->vertices[src_vertex + 1] &&
                dst.vertices[dst_vertex + 2] == src->vertices[src_vertex + 2]) {
                dst_index = j;
                break;
            }
        }

        if (dst_index < 0) {
            dst_index = dst.vertexCount++;
            int dst_vertex = dst_index * 3;
            dst.vertices[dst_vertex + 0] = src->vertices[src_vertex + 0];
            dst.vertices[dst_vertex + 1] = src->vertices[src_vertex + 1];
            dst.vertices[dst_vertex + 2] = src->vertices[src_vertex + 2];

            Vector3 normal = Vector3Normalize((Vector3){
                dst.vertices[dst_vertex + 0],
                dst.vertices[dst_vertex + 1],
                dst.vertices[dst_vertex + 2],
            });
            dst.normals[dst_vertex + 0] = normal.x;
            dst.normals[dst_vertex + 1] = normal.y;
            dst.normals[dst_vertex + 2] = normal.z;
        }

        dst.indices[i] = (unsigned short)dst_index;
    }

    fill_mesh_colors((Color*)dst.colors, dst.vertices, dst.vertexCount);
    return dst;
}

static void update_mesh_normals_flat(float* normals, const float* vertices, int triangle_count) {
    for (int i = 0; i < triangle_count; i++) {
        int tri_vertex = i * 9;
        Vector3 p0 = {vertices[tri_vertex + 0], vertices[tri_vertex + 1], vertices[tri_vertex + 2]};
        Vector3 p1 = {vertices[tri_vertex + 3], vertices[tri_vertex + 4], vertices[tri_vertex + 5]};
        Vector3 p2 = {vertices[tri_vertex + 6], vertices[tri_vertex + 7], vertices[tri_vertex + 8]};
        Vector3 e1 = Vector3Subtract(p1, p0);
        Vector3 e2 = Vector3Subtract(p2, p0);
        Vector3 normal = Vector3Normalize(Vector3CrossProduct(e1, e2));

        for (int j = 0; j < 3; j++) {
            int normal_vertex = tri_vertex + j * 3;
            normals[normal_vertex + 0] = normal.x;
            normals[normal_vertex + 1] = normal.y;
            normals[normal_vertex + 2] = normal.z;
        }
    }
}

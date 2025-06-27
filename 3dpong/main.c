#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include <stdlib.h>
#include <stdio.h>

#define RECTANGLE_RADIUS 4
#define RECTANGLE_WIDTH 6
#define RECTANGLE_HEIGHT 4
#define BALL_RADIUS 0.25
#define PADDLE_WIDTH 1.5
#define PADDLE_HEIGHT (3./3.)
#define DELTA (1./60.) * 6
#define GRAVITY (0.3)
#define P2_SPEED 0.8

typedef struct GameState {
    int p1_score;
    int p2_score;
    float bx, by, bz;
    float bvx, bvy, bvz;
    float spin_x, spin_y;
    float p1x, p1y;
    float p1x_prev, p1y_prev;
    float p2x, p2y;
    float p2x_prev, p2y_prev;
    bool paused;
    bool round_fin;
    int cur_round;
    int reset_confirm_cnt;
} GameState;

void initialize_gs(GameState *gs) {
    *gs = (GameState){
        .bx = 0,
        .by = 0,
        .bz = 0,
        .bvx = 0,
        .bvy = 0,
        .bvz = 0,
        .p1x = 0,
        .p1y = 0,
        .p1x_prev = 0,
        .p1y_prev = 0,
        .p2x_prev = 0,
        .p2y_prev = 0,
        .p2x = 0,
        .p2y = 0,
        .p1_score = 0,
        .p2_score = 0,
        .paused = true,
        .round_fin = true,
        .cur_round = 0,
        .reset_confirm_cnt = 0
    };
}

void start_round(GameState *gs) {
    if (gs->round_fin == true) {
        gs->bx = gs->by = gs->bz = 0;
        gs->bvx = 1./2.;
        gs->bvy = sqrt(3) / 2.;
        gs->bvz = GetRandomValue(0, 1) < 0.5 ? 1 : -1;
        gs->paused = false;
        gs->cur_round++;
        gs->round_fin = false;
    }
}

void drawPaddle(float x, float y, float z) {
    DrawCubeWires((Vector3){x, y, z}, PADDLE_WIDTH, PADDLE_HEIGHT, 0.1f, BLUE);
}

void render(GameState *gs) {
    drawPaddle(gs->p1x, gs->p1y, RECTANGLE_RADIUS + BALL_RADIUS);
    drawPaddle(gs->p2x, gs->p2y, -RECTANGLE_RADIUS - BALL_RADIUS);
    // containing field
    DrawCubeWires((Vector3){0,0,0}, RECTANGLE_WIDTH, RECTANGLE_HEIGHT, 2*RECTANGLE_RADIUS, BLACK);

    DrawSphereWires((Vector3){gs->bx, gs->by, gs->bz}, BALL_RADIUS, 10, 10, RED);
    DrawCubeWires((Vector3){0,0,gs->bz}, RECTANGLE_WIDTH, RECTANGLE_HEIGHT, 0, RED);
}

bool step(GameState *gs) {
    bool end = false;

    float dx = gs->bx - gs->p2x;
    float dy = gs->by - gs->p2y;
    float dd = sqrtf(dx*dx + dy*dy);
    
    if (dd != 0) {
        dx /= dd;
        dy /= dd;
        dx *= P2_SPEED;
        dy *= P2_SPEED;
    } else {
        dx = dy = 0;
    }

    gs->bvy -= DELTA * GRAVITY;
    gs->bvx += gs->spin_x * DELTA;
    gs->bvy += gs->spin_y * DELTA;
    gs->spin_x *= 0.98f;
    gs->spin_y *= 0.98f;

    gs->bx += DELTA * gs->bvx;
    gs->by += DELTA * gs->bvy;
    gs->bz += DELTA * gs->bvz;

    float halfW = RECTANGLE_WIDTH / 2.0f;
    float halfH = RECTANGLE_HEIGHT / 2.0f;
    float halfD = RECTANGLE_RADIUS;

    if (gs->bx <= -halfW + BALL_RADIUS || gs->bx >= halfW - BALL_RADIUS) {
        gs->bvx *= -1;
        gs->bx = Clamp(gs->bx, -halfW + BALL_RADIUS, halfW - BALL_RADIUS);
    }

    if (gs->by <= -halfH + BALL_RADIUS || gs->by >= halfH - BALL_RADIUS) {
        gs->bvy *= -1;
        gs->by = Clamp(gs->by, -halfH + BALL_RADIUS, halfH - BALL_RADIUS);
    }

    gs->bz = Clamp(gs->bz, -halfD, halfD);

    // back (p1) side
    if (gs->bz <= -halfD) {
        float dx = gs->bx - gs->p2x;
        float dy = gs->by - gs->p2y;
        if (fabsf(dx) > PADDLE_WIDTH/2 || fabsf(dy) > PADDLE_HEIGHT/2) {
            end = true;
        } else {
            // apply crazy bounce
            float nx = Clamp(dx / (PADDLE_WIDTH/2), -1.0f, 1.0f);
            float ny = Clamp(dy / (PADDLE_HEIGHT/2), -1.0f, 1.0f);
            Vector3 dir = Vector3Normalize((Vector3){ nx, ny, 0 });

            float speed = Vector3Length((Vector3){ gs->bvx, gs->bvy, 0 });
            gs->bvx = dir.x * speed;
            gs->bvy = dir.y * speed;
            gs->bvz *= -1;
            gs->bz = -halfD;

            // p1 side example
            float paddle_vx = (gs->p2x - gs->p2x_prev);
            float paddle_vy = (gs->p2y - gs->p2y_prev);

            gs->spin_x = -paddle_vx * 0.5f;  // tune 0.5f to taste
            gs->spin_y = -paddle_vy * 0.5f;

        }
    }

    // front (p2) side
    if (gs->bz >= halfD) {
        float dx = gs->bx - gs->p1x;
        float dy = gs->by - gs->p1y;
        if (fabsf(dx) > PADDLE_WIDTH/2 || fabsf(dy) > PADDLE_HEIGHT/2) {
            end = true;
        } else {
            float nx = Clamp(dx / (PADDLE_WIDTH/2), -1.0f, 1.0f);
            float ny = Clamp(dy / (PADDLE_HEIGHT/2), -1.0f, 1.0f);
            Vector3 dir = Vector3Normalize((Vector3){ nx, ny, 0 });

            float speed = Vector3Length((Vector3){ gs->bvx, gs->bvy, 0 });
            gs->bvx = dir.x * speed;
            gs->bvy = dir.y * speed;
            gs->bvz *= -1;
            gs->bz = halfD;

            // p1 side example
            float paddle_vx = (gs->p1x - gs->p1x_prev);
            float paddle_vy = (gs->p1y - gs->p1y_prev);

            gs->spin_x = -paddle_vx * 0.5f;  // tune 0.5f to taste
            gs->spin_y = -paddle_vy * 0.5f;
        }
    }

    gs->p2x += DELTA * dx;
    gs->p2y += DELTA * dy;

    gs->p1x_prev = gs->p1x;
    gs->p1y_prev = gs->p1y;
    gs->p2x_prev = gs->p2x;
    gs->p2y_prev = gs->p2y;

    return end;
}

/*
bool RayIntersectPlane(Ray ray, Vector3 planePoint, Vector3 planeNormal, Vector3 *hitOut) {
    float denom = Vector3DotProduct(planeNormal, ray.direction);
    if (fabsf(denom) < 1e-6f) return false;  // parallel

    float t = Vector3DotProduct(Vector3Subtract(planePoint, ray.position), planeNormal) / denom;
    if (t < 0) return false;  // behind camera

    *hitOut = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
    return true;
}
*/

bool RayIntersectPlane(Ray ray, Vector3 planePoint, Vector3 planeNormal, Vector3 *hitOut) {
    float denom = Vector3DotProduct(planeNormal, ray.direction);
    if (fabsf(denom) < 1e-6f) return false;  // ray parallel to plane

    Vector3 diff = Vector3Subtract(planePoint, ray.position);
    float t = Vector3DotProduct(diff, planeNormal) / denom;
    if (t < 0) return false; // intersection behind camera

    *hitOut = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
    return true;
}

int main() {
    InitWindow(800, 600, "3D Pong");
    SetTargetFPS(60);

    GameState gs;
    initialize_gs(&gs);

    Camera3D camera = { 0 };
    camera.position = (Vector3){ 0.0f, 0.0f, 10.0f };   // behind and above
    camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };      // look at center
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };          // y up
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) {
            start_round(&gs);
        }

        if (!gs.paused) {
            if (step(&gs)) {
                gs.round_fin = true;
                if (gs.bz > 0) gs.p1_score++;
                else           gs.p2_score++;
                gs.paused = true;
            }
        }

        Ray ray = GetMouseRay(GetMousePosition(), camera);

        Vector3 hit;
        float z_plane = RECTANGLE_RADIUS + BALL_RADIUS;

        Vector3 planePoint  = (Vector3){ 0, 0, z_plane };
        Vector3 planeNormal = (Vector3){ 0, 0, 1 };

        bool ok = RayIntersectPlane(ray, planePoint, planeNormal, &hit);

        if (ok) {
            gs.p1x = hit.x;
            gs.p1y = hit.y;
        }

        BeginDrawing();
            HideCursor();

            ClearBackground(RAYWHITE);
            BeginMode3D(camera);
                render(&gs);
            EndMode3D();

            if (gs.round_fin) {
                DrawText("press SPACE to start", 10, 10, 20, DARKGRAY);
            }

            char scoreText[64];
            snprintf(scoreText, sizeof(scoreText), "%d - %d", gs.p2_score, gs.p1_score);

            int fontSize = 30;
            int textWidth = MeasureText(scoreText, fontSize);
            int margin = 10;

            DrawText(
                scoreText,
                GetScreenWidth() - textWidth - margin,
                margin,
                fontSize,
                DARKGRAY
            );


            /*
            ok = RayIntersectPlane(ray, planePoint, planeNormal, &hit);
            DrawText(TextFormat("Intersect ok: %d", ok), 10, 40, 20, RED);
            if (ok) {
                DrawText(TextFormat("Hit: %.2f %.2f %.2f", hit.x, hit.y, hit.z), 10, 60, 20, RED);
                DrawSphere(hit, 0.1f, RED);
            }
            */
            /*
            if (RayIntersectPlane(ray, (Vector3){0, 0, z_plane}, (Vector3){0, 0, 1}, &hit)) {
                // hit.x and hit.y are now your 3D mouse coordinates on the back paddle plane
                DrawSphere(hit, 10., RED); // optional debug
            }
            */

        EndDrawing();
    }

    CloseWindow();
}

/*
int main() {
    InitWindow(800, 600, "3D Pong");
    SetTargetFPS(60);

    GameState gs;
    initialize_gs(&gs);

    while (!WindowShouldClose()) {

        if (IsKeyPressed(KEY_SPACE)) {
            start_round(&gs);
        }

        if (IsKeyPressed(KEY_P)) {
            pause_game(&gs);
        }

        if (IsKeyPressed(KEY_R)) {
            // guard -- game must be paused
            // guard -- reset_confirm_cnt must be >= 2 (increment first)
            reset_game(&gs);
        }

        render(&gs);

    }

    CloseWindow();


}
*/

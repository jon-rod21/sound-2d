#include "raylib.h"
#include <stdio.h>

#include "rlgl.h"
#include "raymath.h"


void createGraph();
void fft();

int main ()
{
	const int screenWidth = 800;
	const int screenHeight = 600;

	SetConfigFlags(FLAG_WINDOW_RESIZABLE);

	// Create the window and OpenGL context
	InitWindow(screenWidth, screenHeight, "Hello Raylib");
	InitAudioDevice();

	Sound blip = LoadSound("src/blip.wav");

	Wave blipWav = LoadWave("src/blip.wav");
	float *ampArray = LoadWaveSamples(blipWav);
	unsigned int sampleCount = blipWav.frameCount * blipWav.channels;


	Camera2D camera = { 0 };
	camera.zoom = 1.0f;

	int zoomMode = 0;
	SetTargetFPS(60);

	float offset = 0.0f;

	// game loop
	while (!WindowShouldClose())
	{

		float dt = GetFrameTime();
		offset += dt * 100;
		 

		if (IsKeyPressed(KEY_SPACE)) PlaySound(blip);

		if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
		{
			Vector2 delta = GetMouseDelta();
			delta = Vector2Scale(delta, -1.0f/camera.zoom);
			camera.target = Vector2Add(camera.target, delta);
		}

		float wheel = GetMouseWheelMove();
		if (wheel != 0)
		{
			Vector2 mouseWorldPos = GetScreenToWorld2D(GetMousePosition(), camera);
			camera.offset = GetMousePosition();
			camera.target = mouseWorldPos;
			
			float scale = 0.2f * wheel;
			camera.zoom = Clamp(expf(logf(camera.zoom) + scale), 0.125f, 64.0f);
		}


		// drawing
		BeginDrawing();

			ClearBackground(BLACK);
		
			BeginMode2D(camera);
				createGraph();

				for (int i = 0; i < sampleCount - 1 ; i++)
				{
					int y1 = 200 + (int)(ampArray[i] * 150);
					int y2 = 200 + (int)(ampArray[i + 1] * 150);
					DrawLine((10 + i) - offset, y1, (11 + i) - offset, y2, WHITE);
				}

			EndMode2D();

			// Mouse reference
			DrawCircleV(GetMousePosition(), 4, DARKGRAY);
		EndDrawing();


	}
	UnloadSound(blip);
	CloseAudioDevice();

	CloseWindow();
	return 0;
}

// x, y, width, height
void createGraph()
{
	DrawRectangle(10, GetScreenHeight() - 20, GetScreenWidth(), 10, RED);
	DrawRectangle(10, 10, 10, GetScreenHeight(), RED);
}



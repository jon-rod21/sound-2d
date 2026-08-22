#include "raylib.h"
#include <stdio.h>

#include "rlgl.h"
#include "raymath.h"

int main ()
{
	const int screenWidth = 800;
	const int screenHeight = 600;

	// Create the window and OpenGL context
	InitWindow(screenWidth, screenHeight, "Hello Raylib");
	InitAudioDevice();

	Sound blip = LoadSound("src/blip.wav");

	Wave blipWav = LoadWave("src/blip.wav");
	float *ampArray = LoadWaveSamples(blipWav);
	unsigned int sampleCount = blipWav.frameCount * blipWav.channels;

//	for (unsigned int i = 0; i < sampleCount; i++)
//	{
//		printf("\n%f", ampArray[i]);
//	}


	Camera2D camera = { 0 };
	camera.zoom = 1.0f;

	int zoomMode = 0;
	SetTargetFPS(60);


	// game loop
	while (!WindowShouldClose())
	{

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

			ClearBackground(RAYWHITE);
		
			BeginMode2D(camera);
//				rlPushMatrix();
//					rlTranslatef(0, 25 * 50, 0);
//					rlRotatef(90, 1, 0, 0);
//					DrawGrid(100, 50);
//				rlPopMatrix();
				
				for (int i = 0; i < sampleCount - 1 ; i++)
				{
//					DrawPixel(i, (GetScreenHeight() / 2) - (ampArray[i] * 100), BLACK);
					DrawLine(i, (GetScreenHeight() / 2) - (ampArray[i] * 100), i + 1, (GetScreenHeight() / 2) - (ampArray[i + 1] * 100), BLACK);
				}

				DrawPixel(GetScreenWidth() / 2, GetScreenHeight() / 2, BLACK);
			EndMode2D();

			// Mouse reference
			DrawCircleV(GetMousePosition(), 4, DARKGRAY);
			DrawTextEx(GetFontDefault(), TextFormat("[%i, %i]", GetMouseX(), GetMouseY()), Vector2Add(GetMousePosition(), (Vector2) { -44, -24}), 20, 2, BLACK);
		EndDrawing();


	}
	UnloadSound(blip);
	CloseAudioDevice();

	CloseWindow();
	return 0;
}

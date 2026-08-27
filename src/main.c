#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "rlgl.h"
#include "raymath.h"
#include "kiss_fft.h"

typedef struct
{
    float **magnitudesDb;
    int numHops;
    int numBins;
    int nfft;
    int hop;

} Spectrogram;


void createGraph();
int nearestPowerOf2(int n);
Spectrogram computeSpec(float *ampArray, unsigned int frameCount, int sampleRate, float targetWindowMs);
void freeSpec(Spectrogram *spec);
Image generateSpecImage(Spectrogram spec);

float minDb = 1e9f;
float maxDb = 1e-9f;

int main ()
{
	const int screenWidth = 800;
	const int screenHeight = 600;
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	InitWindow(screenWidth, screenHeight, "Hello Raylib");
	InitAudioDevice();

	Sound blip = LoadSound("src/air_raid.wav");
	Wave blipWav = LoadWave("src/air_raid.wav");
	float *ampArray = LoadWaveSamples(blipWav);
	unsigned int sampleCount = blipWav.frameCount * blipWav.channels;

	Camera2D camera = { 0 };
	camera.zoom = 1.0f;
	SetTargetFPS(60);
	float offset = 0.0f;

    float targetWindowMs = 25.0f;
    Spectrogram spec = computeSpec(ampArray, blipWav.frameCount, blipWav.sampleRate, targetWindowMs);

    for (int h = 0; h < spec.numHops; h++)
    {
        for (int k = 0; k < spec.numBins; k++)
        {
            int db = spec.magnitudesDb[h][k];
            if (db < minDb) minDb = db;
            if (db > maxDb) maxDb = db;
        }
    }

    Image img = generateSpecImage(spec);

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);

    


    

	// game loop
	while (!WindowShouldClose())
	{
        //printf("nfft: %d, hop: %d, numHops: %d, numBins: %d", spec.nfft, spec.hop, spec.numHops, spec.numBins);
		//float dt = GetFrameTime();
		//offset += dt * 100;
		 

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
                DrawTexturePro(
                        tex,
                        (Rectangle) {0, 0, tex.width, tex.height},
                        (Rectangle) {0, 0, tex.width * 10, tex.height * 10},
                        (Vector2) {0, 0},
                        0.0f,
                        WHITE
                        );

//				for (int i = 0; i < sampleCount - 1 ; i++)
//				{
//					int y1 = 200 + (int)(ampArray[i] * 150);
//					int y2 = 200 + (int)(ampArray[i + 1] * 150);
//					DrawLine((10 + i) - offset, y1, (11 + i) - offset, y2, WHITE);
//				}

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

int nearestPowerOf2(int n)
{
    int lower = 1;
    while (lower * 2 <= n) lower *= 2;
    int upper = lower * 2;
    return (n - lower < upper - n) ? lower : upper;
}

Spectrogram computeSpec(float *ampArray, unsigned int frameCount, int sampleRate, float targetWindowMs)
{
    Spectrogram spec = { 0 };


    int nfft = (int)((targetWindowMs / 1000.0f) * sampleRate);
    nfft = nearestPowerOf2(nfft);
    int hop = nfft / 4;
    int numBins = nfft / 2 + 1;
    int numHops = (frameCount - nfft) / hop + 1;

    spec.nfft = nfft;
    spec.hop = hop;
    spec.numBins = numBins;
    spec.numHops = numHops;
    

    spec.magnitudesDb = (float **)malloc(sizeof(float *) * numHops);
    for (int h = 0; h < numHops; h++)
    {
        spec.magnitudesDb[h] = (float *)malloc(sizeof(float) * numBins);
    }

    float *hann = (float *)malloc(sizeof(float) * nfft);
    for (int k = 0; k < nfft; k++)
    {
        hann[k] = 0.5f * (1.0f - cosf(2.0f * PI * k / (nfft - 1)));
    } 

    kiss_fft_cfg cfg = kiss_fft_alloc(nfft, 0, NULL, NULL);
    kiss_fft_cpx *cx_in = (kiss_fft_cpx *)malloc(sizeof(kiss_fft_cpx) * nfft);
    kiss_fft_cpx *cx_out = (kiss_fft_cpx *)malloc(sizeof(kiss_fft_cpx) * nfft);

    // multiplying the windows by the hann windowing to 
    for (int h = 0; h < numHops; h++)
    {
        int hopStart = h * hop;
        for (int k = 0; k < nfft; k++)
        {
            cx_in[k].r = ampArray[hopStart + k] * hann[k];
            cx_in[k].i = 0.0f;
        }
        kiss_fft(cfg, cx_in, cx_out);

        for (int k = 0; k < numBins; k++)
        {
            float re = cx_out[k].r;
            float im = cx_out[k].i;
            float mag = sqrtf(re * re + im * im);
            spec.magnitudesDb[h][k] = 20.0f * log10f(mag + 1e-6f);
        }

    }

    

    kiss_fft_free(cfg);
    free(cx_in);
    free(cx_out);
    free(hann);

    return spec;
}




Image generateSpecImage(Spectrogram spec)
{
    
    Image img = GenImageColor(spec.numBins, spec.numHops, BLACK);

    for (int h = 0; h < spec.numHops; h++)
    {
        for (int k = 0; k < spec.numBins; k++)
        {
            float db = spec.magnitudesDb[h][k];
            float normalized = (db - minDb) / (maxDb - minDb);
            
            // clamp
            if (normalized < 0.0f) normalized = 0.0f;
            if (normalized > 1.0f) normalized = 1.0f;

            unsigned char brightness = (unsigned char)(normalized * 255.0f);

            Color c = {brightness, brightness, brightness, 255};
            ImageDrawPixel(&img, k, h, c);
        }
    }
    return img;
}







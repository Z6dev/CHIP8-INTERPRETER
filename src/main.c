#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "raylib.h"

#ifdef PLATFORM_WEB
#include "emscripten.h"
#endif

#include "chip8.h"
//-----------------s---------------------------------------------------------------------
// Module Functions Declaration
//--------------------------------------------------------------------------------------
static int IsChipKeyDown(uint8_t ley);
static void LoadRom(const char *fileName);

static void UpdateDrawFrame(void); // Update and Draw (one frame)

//--------------------------------------------------------------------------------------
// Global Variables Definition (local)
//--------------------------------------------------------------------------------------
static const int screenWidth = 640;
static const int screenHeight = 360;

static uint32_t pixels[2048] = {0};
static Texture chip8Tex = {0};

// ----- CHIP-8 -----
static Chip8 machine = {0};
static int keymaps[16] = {
	KEY_X,	   // 0
	KEY_ONE,   // 1
	KEY_TWO,   // 2
	KEY_THREE, // 3
	KEY_Q,	   // 4
	KEY_W,	   // 5
	KEY_E,	   // 6
	KEY_A,	   // 7
	KEY_S,	   // 8
	KEY_D,	   // 9
	KEY_Z,	   // A
	KEY_C,	   // B
	KEY_FOUR,  // C
	KEY_R,	   // D
	KEY_F,	   // E
	KEY_V	   // F
};
//--------------------------------------------------------------------------------------
// Module Functions Definition
//--------------------------------------------------------------------------------------
static int IsChipKeyDown(uint8_t key) {
	return (IsKeyDown(keymaps[key]));
}

static void LoadRom(const char *fileName) {
	int romSize = 0;
	unsigned char *romData = LoadFileData(fileName, &romSize);
	if (!romData) {
		CloseWindow();
	}

	if (romSize > 3584) {
		TraceLog(LOG_ERROR, "ROM file %s is more than 3584 bytes!", fileName);
		CloseWindow();
		return;
	}

	memcpy(machine.memory + 0x200, romData, romSize);

	UnloadFileData(romData);
}

// Update and Draw (one frame)
static void UpdateDrawFrame(void) {
	// Update
	//--------------------------------------------------------------------------------------

	// Check for dropped files and load it to CHIP-8
	if (IsFileDropped()) {
		FilePathList droppedFiles = LoadDroppedFiles();

		InitChip8(&machine);
		machine.keyDown = IsChipKeyDown;

		LoadRom(droppedFiles.paths[0]);

		UnloadDroppedFiles(droppedFiles);
	}

	// Step CHIP-8
	UpdateChip8Time(&machine, (int)(GetFrameTime() * 1000.0f));
	for (int i = 0; i < 12; i++) {
		StepChip8(&machine);
	}

	if (machine.shouldDraw) {
		for (unsigned i = 0; i < 2048; i++) {
			pixels[i] = machine.screen[i] == 1 ? 0xFFFFFFFF : 0xFF000000;
		}
		UpdateTexture(chip8Tex, pixels);

		machine.shouldDraw = false;
	}
	//--------------------------------------------------------------------------------------

	// Draw
	//--------------------------------------------------------------------------------------
	BeginDrawing();
	ClearBackground(RAYWHITE);

	DrawTextureEx(chip8Tex, (Vector2){192, 116}, 0.0f, 4.0f, WHITE);

	DrawFPS(10, 10);
	EndDrawing();
	//--------------------------------------------------------------------------------------
}

//--------------------------------------------------------------------------------------
// Program Main Entry Point
//--------------------------------------------------------------------------------------
int main(void) {
	// Initialization
	//--------------------------------------------------------------------------------------
	InitWindow(screenWidth, screenHeight, "CHIP8-INTERPRETER");
	srand(time(NULL));

	Image tempImg = GenImageColor(64, 32, DARKBLUE);
	chip8Tex = LoadTextureFromImage(tempImg);
	UnloadImage(tempImg);

	InitChip8(&machine);
	machine.keyDown = IsChipKeyDown;

	LoadRom("resources/PONG");
	//--------------------------------------------------------------------------------------

	// Main game loop
	//--------------------------------------------------------------------------------------
#ifdef PLATFORM_WEB
	emscripten_set_main_loop(UpdateDrawFrame, 60, true);
#else
	while (!WindowShouldClose()) {
		UpdateDrawFrame();
	}
#endif
	//--------------------------------------------------------------------------------------

	// De-Initialization
	//--------------------------------------------------------------------------------------
	CloseWindow();
	//--------------------------------------------------------------------------------------

	return 0;
}
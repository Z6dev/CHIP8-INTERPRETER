#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "chip8.h"

//--------------------------------------------------------------------------------------
// Some Defines
//--------------------------------------------------------------------------------------

// for extracting nibbles, i hate writing bitwise operations btw
#define OPCODE_NNN(opcode) (opcode & 0xFFF)
#define OPCODE_NN(opcode) (opcode & 0xFF)
#define OPCODE_N(opcode) (opcode & 0xF)
#define OPCODE_X(opcode) ((opcode >> 8) & 0xF)
#define OPCODE_Y(opcode) ((opcode >> 4) & 0xF)
#define OPCODE_P(opcode) (opcode >> 12)

#define ERROR_UNKNOWN_OPCODE(NibbleFuncNum, opcode)                                 \
	do {                                                                            \
		printf("[ERROR] Nibble%s: Unkown OPCODE 0x%X\n", #NibbleFuncNum, (opcode)); \
	} while (0)

//--------------------------------------------------------------------------------------
// Global Variables Definition (local)
//--------------------------------------------------------------------------------------

// font set for rendering
const uint8_t fontset[80] = {
	0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
	0x20, 0x60, 0x20, 0x20, 0x70, // 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
	0x90, 0x90, 0xF0, 0x10, 0x10, // 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
	0xF0, 0x10, 0x20, 0x40, 0x40, // 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
	0xF0, 0x90, 0xF0, 0x90, 0x90, // A
	0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
	0xF0, 0x80, 0x80, 0x80, 0xF0, // C
	0xE0, 0x90, 0x90, 0x90, 0xE0, // D
	0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
	0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

static int globalDelta = 0;

//--------------------------------------------------------------------------------------
// Module Internal Functions Definition
//--------------------------------------------------------------------------------------
static void Nibble0(Chip8 *machine, uint16_t opcode) {
	if (opcode == 0x0000) {
		// Do nothing, 0NNN is not needed
	} else if (opcode == 0x00E0) {
		// 0x00E0: Clear screen
		// clear_screen()
		memset(machine->screen, 0, 2048);
	} else if (opcode == 0X00EE) {
		// 0x00EE: Return from subroutine
		if (machine->SP > 0) {
			machine->SP--;
			machine->PC = machine->stack[machine->SP];
		}
	} else {
		ERROR_UNKNOWN_OPCODE(0, opcode);
	}
}

static void Nibble1(Chip8 *machine, uint16_t opcode) {
	// 1NNN: Jump to adress NNN
	// goto NNN;
	machine->PC = OPCODE_NNN(opcode) & ADDRESS_MASK;
}

static void Nibble2(Chip8 *machine, uint16_t opcode) {
	// 2NNN: Calls subroutine at NNN
	// *(0xNNN)()
	if (machine->SP < 16) {
		machine->stack[machine->SP] = machine->PC;
		machine->SP++;

		machine->PC = OPCODE_NNN(opcode);
	}
}

static void Nibble3(Chip8 *machine, uint16_t opcode) {
	// 3XNN: Skip next instruction if V[X] == NN
	// if (V[X] == NN)
	if (machine->V[OPCODE_X(opcode)] == OPCODE_NN(opcode)) {
		machine->PC = (machine->PC + 2) & ADDRESS_MASK;
	}
}

static void Nibble4(Chip8 *machine, uint16_t opcode) {
	// 4XNN: Skip next instruction if V[X] != NN
	// if (V[X] != NN)
	if (machine->V[OPCODE_X(opcode)] != OPCODE_NN(opcode)) {
		machine->PC = (machine->PC + 2) & ADDRESS_MASK;
	}
}

static void Nibble5(Chip8 *machine, uint16_t opcode) {
	// 5XY0: Skip next instruction if V[X] == V[Y]
	if (machine->V[OPCODE_X(opcode)] == machine->V[OPCODE_Y(opcode)]) {
		machine->PC = (machine->PC + 2) & ADDRESS_MASK;
	}
}

static void Nibble6(Chip8 *machine, uint16_t opcode) {
	// 6XNN: Sets V[X] to NN
	// V[X] = NN
	machine->V[OPCODE_X(opcode)] = OPCODE_NN(opcode);
}

static void Nibble7(Chip8 *machine, uint16_t opcode) {
	// 7XNN: Adds NN to V[X] (carry flag is not changed)
	// V[X] += NN
	machine->V[OPCODE_X(opcode)] += OPCODE_NN(opcode);
}

static void Nibble8(Chip8 *machine, uint16_t opcode) {
	// did this to shorten up code
	uint8_t x = OPCODE_X(opcode), y = OPCODE_Y(opcode);

	// switch by opcode "N": 8XYN
	//                          ~
	switch (OPCODE_N(opcode)) {
		case 0: {
			// 8XY0: V[X] = V[Y]
			// Equal
			machine->V[x] = machine->V[y];
		} break;

		case 1: {
			// 8XY1: V[X] |= V[Y]
			// Bitwise OR
			machine->V[x] |= machine->V[y];
		} break;

		case 2: {
			// 8XY2: V[X] &= V[Y];
			// Bitwise AND
			machine->V[x] &= machine->V[y];
		} break;

		case 3: {
			// 8XY3: V[X] ^= V[Y]
			// Bitwise XOR
			machine->V[x] ^= machine->V[y];
		} break;

		case 4: {
			// 8XY4: V[X] += V[Y], V[0xF] (V[15]) is carry flag
			// Add
			machine->V[0xF] = machine->V[x] > ((machine->V[x] + machine->V[y]) & 0xFF); // 0xFF = 255
			machine->V[x] += machine->V[y];
		} break;

		case 5: {
			// 8XY5: V[X] -= V[Y], V[0xF] (V[15]) is carry flag
			// Subtract
			machine->V[0xF] = machine->V[x] > machine->V[y];
			machine->V[x] -= machine->V[y];
		} break;

		case 6: {
			// 8XY6: VX >>= 1, V[15] is least significant byte
			// Bitewise Shift Right by 1
			machine->V[0xF] = machine->V[x] & 1;
			machine->V[x] >>= 1;
		} break;

		case 7: {
			// 8XY7: V[X] = V[Y] - V[X]
			machine->V[0xF] = machine->V[y] > machine->V[x];
			machine->V[x] = machine->V[y] - machine->V[x];
		} break;

		case 0xE: {
			// 8XYE: V[X] <<= 1
			machine->V[0xF] = ((machine->V[x] & 0x80) != 0);
			machine->V[x] <<= 1;
		} break;

		default: {
			ERROR_UNKNOWN_OPCODE(8, opcode);
		} break;
	}
}

static void Nibble9(Chip8 *machine, uint16_t opcode) {
	// 9XY0: Skip next instruct if V[X] != V[Y]
	if (machine->V[OPCODE_X(opcode)] != machine->V[OPCODE_Y(opcode)]) {
		machine->PC = (machine->PC + 2) & ADDRESS_MASK;
	}
}

static void NibbleA(Chip8 *machine, uint16_t opcode) {
	// ANNN: Sets I to NNN
	// I = NNN
	machine->I = OPCODE_NNN(opcode);
}

static void NibbleB(Chip8 *machine, uint16_t opcode) {
	// BNNN: PC = V[0] + NNN
	machine->PC = (machine->V[0] + OPCODE_NNN(opcode)) & ADDRESS_MASK;
}

static void NibbleC(Chip8 *machine, uint16_t opcode) {
	// CXNN: V[X] = rand() & NN
	machine->V[OPCODE_X(opcode)] = rand() & OPCODE_NN(opcode);
}

static void NibbleD(Chip8 *machine, uint16_t opcode) {
	// DXYN: Draw a sprite at coordinate (V[X], V[Y])
	// and a height of N pixels.
	// Sprite data starts at I and always have a width of 8,
	// I value doesn't change after instruction execution.
	// If any pixel is flipped (1 to 0 or vice versa),
	// V[F] is set to one, if not it is 0.

	uint8_t x = machine->V[OPCODE_X(opcode)], y = machine->V[OPCODE_Y(opcode)];
	uint8_t height = OPCODE_N(opcode);

	// Reset pixel flip flag
	machine->V[0xF] = 0;

	for (int row = 0; row < height; row++) {
		uint8_t sprite = machine->memory[machine->I + row]; // actually a horizontal line of a sprite, but whatever

		for (int col = 0; col < 8; col++) {
			if (sprite & (0x80 >> col)) {
				int drawX = (x + col) % 64;
				int drawY = (y + row) % 32;

				int index = drawY * 64 + drawX;

				if (machine->screen[index] == 1) {
					machine->V[0xF] = 1;
				}

				machine->screen[index] ^= 1;
			}
		}
	}

	machine->shouldDraw = 1;
}

static void NibbleE(Chip8 *machine, uint16_t opcode) {
	// EX**: Input related functions for skipping instruction

	uint8_t key = machine->V[OPCODE_X(opcode)];

	if (OPCODE_NN(opcode) == 0x9E) {
		// 8X9E: If key at V[X] IS pressed skip next instruction
		if (machine->keyDown && machine->keyDown(key & 0xF)) {
			machine->PC = (machine->PC + 2) & ADDRESS_MASK;
		}
	} else if (OPCODE_NN(opcode) == 0xA1) {
		// 8X9E: If key at V[X] IS NOT pressed skip next instruction
		if (machine->keyDown && !machine->keyDown(key & 0xF)) {
			machine->PC = (machine->PC + 2) & ADDRESS_MASK;
		}
	} else {
		ERROR_UNKNOWN_OPCODE(E, opcode);
	}
}

static void NibbleF(Chip8 *machine, uint16_t opcode) {
	// FX** opcodes: Input, Timer and Memory related

	switch (OPCODE_NN(opcode)) {
		case 0x07: {
			// FX07: Set V[X] to the value of delay timer
			machine->V[OPCODE_X(opcode)] = machine->delayTimer;
		} break;

		case 0x0A: {
			// FX0A: Wait for a keypress, then store the key in V[X]
			machine->waitKey = OPCODE_X(opcode);
		} break;

		case 0x15: {
			// FX15: Set the delay timer to V[X]
			machine->delayTimer = machine->V[OPCODE_X(opcode)];
		} break;

		case 0x18: {
			// FX18: Set the sound timer to V[X]
			machine->soundTimer = machine->V[OPCODE_X(opcode)];
		} break;

		case 0x1E: {
			// FX1E: Add I += V[X], V[F] is not used
			machine->I += machine->V[OPCODE_X(opcode)];
		} break;

		case 0x29: {
			// FX29: Set I to sprite adress location in V[X]
			machine->I = 0x50 + (machine->V[OPCODE_X(opcode)] & 0xF) * 5;
		} break;

		case 0x33: {
			// FX33: Represent V[X] as BCD in memory location I, I+1, and I+2
			machine->memory[(machine->I + 2) & ADDRESS_MASK] = machine->V[OPCODE_X(opcode)] % 10;
			machine->memory[(machine->I + 1) & ADDRESS_MASK] = machine->V[OPCODE_X(opcode) / 10] % 10;
			machine->memory[machine->I & ADDRESS_MASK] = machine->V[OPCODE_X(opcode)] / 100;
		} break;

		case 0x55: {
			// FX55: Save V[0] to V[X] (including V[X]) in memory starting from memory[I]
			for (int regNum = 0; regNum <= OPCODE_X(opcode); regNum++) {
				machine->memory[(machine->I + regNum) & ADDRESS_MASK] = machine->V[regNum];
			}
		} break;

		case 0x65: {
			// FX65: Load V[0] to V[X] (including V[X]) from memory starting from memory[I]
			for (int regNum = 0; regNum <= OPCODE_X(opcode); regNum++) {
				machine->V[regNum] = machine->memory[(machine->I + regNum) & ADDRESS_MASK];
			}
		} break;

		default: {
			ERROR_UNKNOWN_OPCODE(F, opcode);
		} break;
	}
}

//--------------------------------------------------------------------------------------
// CHIP-8 Functions Definition
//--------------------------------------------------------------------------------------

// opcode functions table
typedef void (*OpcodeFunc)(Chip8 *machine, uint16_t opcode);
OpcodeFunc nibbles[16] = {
	&Nibble0, // 0
	&Nibble1, // 1
	&Nibble2, // 2
	&Nibble3, // 3
	&Nibble4, // 4
	&Nibble5, // 5
	&Nibble6, // 6
	&Nibble7, // 7
	&Nibble8, // 8
	&Nibble9, // 9
	&NibbleA, // A
	&NibbleB, // B
	&NibbleC, // C
	&NibbleD, // D
	&NibbleE, // E
	&NibbleF, // F
};

// Initializes the chip 8, returns 0 on failure
void InitChip8(Chip8 *machine) {
	// Clear machine to zero
	memset(machine, 0, sizeof(Chip8));
	machine->waitKey = -1;

	// Set PC, SP and I
	machine->PC = 0x200; // 0x200 = 512
	machine->I = 0;
	machine->SP = 0;

	// load font to memory
	memcpy(machine->memory + 0x50, fontset, 80);
}

// Step the CHIP-8 program execution
void StepChip8(Chip8 *machine) {
	// ----- Input -----

	// check for waited key
	if (machine->waitKey != -1 && machine->keyDown != NULL) {
		for (int i = 0; i < 16; i++) {
			int status = machine->keyDown(i);

			if (status) {
				machine->V[machine->waitKey] = i;
				machine->waitKey = -1;
				break;
			}
		}

		// if still waiting for key, just return (execution is paused for this frame)
		if (machine->waitKey != -1) {
			return;
		}
	}

	// Sound timer is unused currently
	if (machine->soundTimer > 0) {
		machine->soundTimer--;
	}

	// Fetch next opcode
	uint16_t opcode = (machine->memory[machine->PC & ADDRESS_MASK] << 8) | machine->memory[(machine->PC + 1) & ADDRESS_MASK];
	machine->PC = (machine->PC + 2) & ADDRESS_MASK;

	// execute opcode
	nibbles[OPCODE_P(opcode)](machine, opcode);
}

// takes delta in miliseconds
void UpdateChip8Time(Chip8 *machine, int delta) {
	globalDelta += delta;
	while (globalDelta > (1000 / 60)) {
		globalDelta -= (1000 / 60);
		if (machine->delayTimer > 0) {
			machine->delayTimer--;
		}
		if (machine->soundTimer > 0) {
			machine->soundTimer--;
		}
	}
}
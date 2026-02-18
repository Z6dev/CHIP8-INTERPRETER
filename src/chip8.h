#ifndef CHIP8_H
#define CHIP8_H

#include <stdint.h>

//--------------------------------------------------------------------------------------
// Some Useful Defines
//--------------------------------------------------------------------------------------
#define MEM_SIZE 4096	   // how much memory the CHIP-8 has
#define ADDRESS_MASK 0xFFF // 4095, limits memory adress to that value

//--------------------------------------------------------------------------------------
// Types and Structures Definition
//--------------------------------------------------------------------------------------

// this gets called when the CHIP-8 is waiting for input,
// make sure to return 0 if key is not down, and any number larger than 0 if key is down
typedef int (*KeyDownFunc)(uint8_t);

// CHIP-8 Machine struct,
// Idc about struct size lolol
typedef struct Chip8 {
	uint8_t memory[MEM_SIZE];
	uint16_t PC; // program counter, dummy

	uint16_t stack[16]; // chip8 uses it to call subroutines and return
	uint8_t SP;			// stack pointer, it points to the stack. how surprising

	uint8_t V[16]; // general use register V0 to VF (0 to 15)
	uint16_t I;	   // special I register, or so called index register

	uint8_t delayTimer; // Timer for game events, ticks down at 60hz
	uint8_t soundTimer; // Timer for beeping sound, also ticks down at 60hz

	uint8_t screen[2048]; // 0 is OFF, 1 is ON
	int8_t waitKey;		  // the key CHIP-8 is waiting for, -1 means none

	KeyDownFunc keyDown;
	uint8_t shouldDraw;
} Chip8;

//--------------------------------------------------------------------------------------
// CHIP-8 Functions Declaration
//--------------------------------------------------------------------------------------

void InitChip8(Chip8 *machine);					 // Resets the chip8 machine
void StepChip8(Chip8 *machine);					 // Step the CHIP-8 program execution
void UpdateChip8Time(Chip8 *machine, int delta); // takes delta in miliseconds

#endif // CHIP8_H
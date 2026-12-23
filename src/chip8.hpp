#pragma once

#include <cstdint>
#include <random>

// There is 4096 bytes of memory:
// byte 0 (0x000) to 511 (0x1FF) => Interpreter
// byte 80 (0x050) to 160 (0x0A0) => Storage afor 16 built-in characters (0 through F)
// byte 512 (0x200) to 4095 (0xFFF) => Instructions from the ROM are stored here
// ---------------------------------------------------------------------------------------
// The Chip-8 has 16 8-bit registers, all operations are done within them
// It has also a 16-bit Index register to store memory addresses for use in operations. It is 16-bit as the 0xFFF is too big for an 8-bit register
// Furthermore the Chip-8 has a 16-bit Program Counter used to hold the address of the next instruction to execute
// Moreover it has a 16-level Stack that keeps track of the order of execution when functions are called
// CALL makes the CPU begin executing instructions
// RET makes the CPU begin executing another instruction, making the program go back to where it was when CALL was executed, so the stack must store that location
// RETURN pulls the address of the CALL execution off the stack so the PC CPU can execute it on the next cycle
// Putting a PC onto the stack is called PUSHING and pulling it off is called POPPING
// There is still an 8-bit Stack Pointer (an 8-bit array, since there is 16 indices that 8 bits / 1 byte can handle) that tell us where in the 16 levels of the stack our most recent value was placed
// In addition, there is an 8-bit Delay Timer that tells the timing
// Also, there is a 8-bit Sound Timer that buzzes a single tone sound
// Finally, there are 16 input keys which match the first 16 hex values (0 through F) and a 64x32 Monochrome Display Memory Buffer (shows black if off, white if on)
// We work with pixels using uint32, so white is 0xFFFFFFFF and black is 0x00000000

class Chip8{
    public:
        Chip8();
        void LoadROM(char const* filnename);
        void Cycle();
        void UpdateTimers();
        void SetKey(uint8_t key, bool pressed);
        const uint32_t* GetVideo() const { return video; }
        uint8_t GetSoundTimer() const { return soundTimer; }
        uint16_t getOpcode() const { return opcode; }
        uint16_t getPC() const { return pc; }

    private:
        uint8_t registers[16]{}; // the 16 8-bit registers
        uint8_t memory[4096]{}; // the 4096 bytes of memory
        uint16_t index{}; // the 16-bit index register
        uint16_t pc{}; // the 16 pc's that can be 
        uint16_t stack[16]{}; // the 16-bit stack
        uint8_t sp{}; // the 8-bit stack pointer
        uint8_t delayTimer{}; // the 8-bit timer
        uint8_t soundTimer{}; // the 8-bit sound timer
        uint8_t keypad[16]{}; // the 16 keypads
        uint32_t video[64 * 32]{}; // the 64x32 screen
        uint16_t opcode{}; // the operations' code

        std::default_random_engine randGen;
        std::uniform_int_distribution<int> randByte;
};
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <SDL3/SDL.h>
#include "SDL3/SDL_main.h"

uint8_t fontset[80] = {
	0xF0, 0x90, 0x90, 0x90, 0xF0,		// 0
	0x20, 0x60, 0x20, 0x20, 0x70,		// 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0,		// 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0,		// 3
	0x90, 0x90, 0xF0, 0x10, 0x10,		// 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0,		// 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0,		// 6
	0xF0, 0x10, 0x20, 0x40, 0x40,		// 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0,		// 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0,		// 9
	0xF0, 0x90, 0xF0, 0x90, 0x90,		// A
	0xE0, 0x90, 0xE0, 0x90, 0xE0,		// B
	0xF0, 0x80, 0x80, 0x80, 0xF0,		// C
	0xE0, 0x90, 0x90, 0x90, 0xE0,		// D
	0xF0, 0x80, 0xF0, 0x80, 0xF0,		// E
	0xF0, 0x80, 0xF0, 0x80, 0x80		// F
};

typedef struct{
    uint8_t V[16];

    uint16_t I;
    uint16_t PC;
    uint16_t SP;

    uint8_t DT;
    uint8_t ST;

} cpu;

void decoder(cpu * reg, uint8_t instruction[2], uint16_t stack[16], uint8_t memory[4096], uint8_t frame_buffer[64][32]){
    switch(instruction[0] >> 4){
        case 0x0:
        //misc
            if(instruction[0] == 0x00){
                if(instruction[1] == 0xE0){
                    //clear screen
                    for(int i = 0; i < 32; i++){
                        for(int j = 0; j < 64; j++){
                            frame_buffer[j][i] = 0;
                        }
                    }
                }
                else if(instruction[1] == 0xEE){
                    //return from sub routine
                    reg->PC = stack[reg->SP];
                    reg->SP--;
                }
            }
        break;

        case 0x1:
            //jump to location at addr

            reg->PC = (((uint16_t)instruction[0] << 8) | instruction[1]) &0x0FFF;
        break;

        case 0x2:
            //call subroutine at addr
            reg->SP++;
            stack[reg->SP] = reg->PC;
            reg->PC = (((uint16_t)instruction[0] << 8) | instruction[1]) &0x0FFF;
        break;

        case 0x3:
            //skip if Vx == kk
            if(reg->V[instruction[0] & 0x0F] == instruction[1]){
                reg->PC = reg->PC + 2;
            }
        break;

        case 0x4:
            //skip if Vx !== kk
            if(reg->V[instruction[0] & 0x0F] != instruction[1]){
                reg->PC = reg->PC + 2;
            }
        break;

        case 0x5:
            //skipp if Vx == Vy
            if(reg->V[instruction[0] & 0x0F] == reg->V[instruction[1] >> 4]){
                reg->PC = reg->PC + 2;
            }
        break;

        case 0x6:
            //load kk into Vx
            reg->V[instruction[0] & 0x0F] = instruction[1];
        break;

        case 0x7:
            //set Vx = Vx + kk
            reg->V[instruction[0] & 0x0F] = instruction[1] + reg->V[instruction[0] & 0x0F];
        break;

        case 0x8:
            //operation between Vx and Vy
            switch(instruction[1] & 0x0F){
                case 0x0:
                    //Vx = Vy

                    reg->V[instruction[0] & 0x0F] = reg->V[instruction[1] >> 4];
                break;

                case 0x1:
                    //Vx = Vx or Vy
                    reg->V[instruction[0] & 0x0F] = reg->V[instruction[0] & 0x0F] | reg->V[instruction[1] >> 4];
                break;

                case 0x2:
                    //Vx = Vx and Vy
                    reg->V[instruction[0] & 0x0F] = reg->V[instruction[0] & 0x0F] & reg->V[instruction[1] >> 4];
                break;

                case 0x3:
                    //Vx = Vx xor Vy
                    reg->V[instruction[0] & 0x0F] = reg->V[instruction[0] & 0x0F] ^ reg->V[instruction[1] >> 4];
                break;

                case 0x4:
                    //Vx = Vx + Vy, VF = carry
                    uint8_t x = reg->V[instruction[0] & 0x0F];
                    uint8_t y = reg->V[instruction[1] >> 4];
                    reg->V[0xF] = x + y > 0xFF;
                    reg->V[instruction[0] & 0x0F] = x + y;
                break;

                case 0x5:
                    //Vx = Vx - Vy, VF = not borrow
                    x = reg->V[instruction[0] & 0x0F];
                    y = reg->V[instruction[1] >> 4];
                    reg->V[0xF] = x > y;
                    reg->V[instruction[0] & 0x0F] = x - y;
                break;

                case 0x6:
                    //Vx = Vx >> 1, VF = remainder
                    x = reg->V[instruction[0] & 0x0F];
                    reg->V[0xF] = x & 0b00000000;
                    reg->V[instruction[0] & 0x0F] = x >> 1;
                break;

                case 0x7:
                    //Vx = Vy - Vx
                    x = reg->V[instruction[0] & 0x0F];
                    y = reg->V[instruction[1] >> 4];
                    reg->V[0xF] = y > x;
                    reg->V[instruction[0] & 0x0F] = y - x;
                break;

                case 0xE:
                    //Vx = Vx << 1, VF = carry
                    x = reg->V[instruction[0] & 0x0F];
                    reg->V[0xF] = x & 0b10000000;
                    reg->V[instruction[0] & 0x0F] = x << 1;
                break;
            }
        break;

        case 0x9:
            //skip if Vx != Vy
            if(reg->V[instruction[0] & 0x0F] != reg->V[instruction[1] >> 4]){
                reg->PC = reg->PC + 2;
            }
        break;

        case 0xA:
            //set I = nnn
            reg->I = (((uint16_t)instruction[0] << 8) | instruction[1]) &0x0FFF;
        break;

        case 0xB:
            //jump to location at nnn + V0
            reg->PC = ((((uint16_t)instruction[0] << 8) | instruction[1]) &0x0FFF) + reg->V[0x0];
        break;

        case 0xC:
            //random byte and kk
            reg->V[instruction[0] & 0x0F] = (rand() % 255) & instruction[1];
        break;

        case 0xD:
            //Display n-byte sprite starting at memory location I at (Vx, Vy), set VF = collision
            reg->V[0xF] = 0;
            for(size_t i = 0; i < (instruction[1] & 0x0F); i++){
                for(size_t j = 0; j < 8; j++){
                    uint8_t result = frame_buffer[(reg->V[instruction[0] & 0x0F] + j) % 64][(reg->V[instruction[1] >> 4] + i) % 32] + ((memory[reg->I + i] & (0b10000000 >> j)) >> (8 - j - 1));
                    if(result == 2){
                        reg->V[0xF] = 1;
                        result = 0;
                    }
                    frame_buffer[(reg->V[instruction[0] & 0x0F] + j) % 64][(reg->V[instruction[1] >> 4] + i) % 32] = result;

                }

            }
        break;

        case 0xE:
            //Skip based on key press or not pressed according to Vx
        break;

        case 0xF:
            //more misc
            switch(instruction[1]){
                case 0x07:
                    //Vx = DT
                    reg->V[instruction[0] & 0x0F] = reg->DT;
                break;

                case 0x0A:
                    //wait for input, Vx = k
                break;

                case 0x15:
                    //DT = Vx
                    reg->DT = reg->V[instruction[0] & 0x0F];
                break;

                case 0x18:
                    //ST = Vx
                    reg->ST = reg->V[instruction[0] & 0x0F];
                break;

                case 0x1E:
                    //I = Vx + I
                    reg->I = reg->V[instruction[0] & 0x0F] + reg->I;
                break;

                case 0x29:
                    //Set I = location of sprite for digit Vx
                    reg->I = reg->V[instruction[0] & 0x0F] * 5;
                break;

                case 0x33:
                    //Store BCD representation of Vx in memory locations I, I+1, and I+2
                    memory[reg->I] = reg->V[instruction[0] & 0x0F] / 100;
                    memory[reg->I + 1] = (reg->V[instruction[0] & 0x0F] - (memory[reg->I] * 100)) / 10;
                    memory[reg->I + 2] = reg->V[instruction[0] & 0x0F] - (memory[reg->I + 1] * 10) - (memory[reg->I] * 100);
                break;

                case 0x55:
                    //Stores V0 to VX in memory starting at address I. I is then set to I + x + 1
                    for(size_t i = 0; i <= (instruction[0] & 0x0F); i++){
                        memory[reg->I + i] = reg->V[i];
                    }
                    reg->I = reg->I + reg->V[instruction[0] & 0x0F] + 1;
                break;

                case 0x65:
                    //Fills V0 to VX with values from memory starting at address I. I is then set to I + x + 1.
                    for(size_t i = 0; i <= (instruction[0] & 0x0F); i++){
                        reg->V[i] = memory[reg->I + i];
                    }
                    reg->I = reg->I + reg->V[instruction[0] & 0x0F] + 1;
                break;
            }
        break;
    }
}

int main()
{

    FILE * rom = fopen("rom.ch8", "r");
    if (rom == NULL) {
        perror("fopen");
        return 1;
    }

    srand(time(NULL));
    uint16_t stack[16];
    uint8_t memory[4096];
    for(size_t i = 0; i < 4096; i++){
        memory[i] = 0;
    }

    for(int i = 0; i < 80; i++){
        memory[i] = fontset[i];
    }

    int byte;
    int a = 0x200;
    while((byte = getc(rom)) != EOF){
        memory[a] = (uint8_t)byte;
        a++;
    }

    uint8_t frame_buffer[64][32];
    for(int i = 0; i < 64; i++){
        for(int j = 0; j < 32; j++){
            frame_buffer[i][j] = 0;
        }

    }
    cpu reg;

    reg.PC = 0x200;
    SDL_Init(SDL_INIT_VIDEO);
    int pixel_size = 20;
    SDL_Window * window = NULL;
    SDL_Renderer * renderer = NULL;
    SDL_CreateWindowAndRenderer("CHIP-8", 64 * pixel_size, 32 * pixel_size, 0, &window, &renderer);





    while(reg.PC <= 0xFFF){
        //for(int i = 0; i < 80; i++){
            //printf("%X\n", memory[i]);
        //}
        printf("\nPC: %x\n", reg.PC);
        printf("Instruction: ");
        uint8_t * instruction = &(memory[reg.PC]);
        reg.PC = reg.PC + 2;



        if(instruction[0] < 16){
            printf("0");
        }
        printf("%x", instruction[0]);
        if(instruction[1] < 16){
            printf("0");
        }
        printf("%x\n\n", instruction[1]);
        decoder(&reg, instruction, stack, memory, frame_buffer);

        for(int i = 0; i < 16; i++){
            printf("V%d: %x\n", i, reg.V[i]);
        }

        printf("I: %x\n", reg.I);
        printf("SP: %x\n", reg.SP);
        printf("top of stack: %x\n", stack[reg.SP]);

        if(reg.DT > 0){
            reg.DT--;
        }
        if(reg.ST > 0){
            reg.ST--;
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);
        SDL_FRect rect;

        for(int i = 0; i < 32; i++){
            for(int j = 0; j < 64; j++){
                if(frame_buffer[j][i] > 0){
                    rect.w = rect.h = pixel_size;
                    rect.x = j * pixel_size;
                    rect.y = i * pixel_size;
                    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
                    SDL_RenderFillRect(renderer, &rect);
                    printf(" 0");
                }
                else{
                    printf(" .");
                }

            }
            printf("\n");
        }
        printf("\n");
        SDL_RenderPresent(renderer);
        SDL_Delay(6);
    }


    SDL_DestroyWindow(window);
    SDL_DestroyRenderer(renderer);
    SDL_Quit();



    return 0;
}

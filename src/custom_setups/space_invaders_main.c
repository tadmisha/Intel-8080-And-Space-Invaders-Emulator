//! CONFIGURABLE SETTINGS
//! EMULATOR SETTINGS
#define SCALING 3 //& window scaling (native resolution is 224x256)

//& Controls
#define COIN_INSERT_KEY KEY_C
#define START_WITH_ONE_PLAYER_KEY KEY_ONE
#define START_WITH_TWO_PLAYERS_KEY KEY_TWO
#define PLAYER_ONE_SHOOT_KEY KEY_S
#define PLAYER_ONE_LEFT_KEY KEY_A
#define PLAYER_ONE_RIGHT_KEY KEY_D
#define PLAYER_TWO_SHOOT_KEY KEY_K
#define PLAYER_TWO_LEFT_KEY KEY_J
#define PLAYER_TWO_RIGHT_KEY KEY_L


#define SHOOT_KEY KEY_SPACE
#define LEFT_KEY KEY_LEFT
#define RIGHT_KEY KEY_RIGHT
//& ---
//! ---

//! GAME SETTINGS
#define DIP3 0 //? Low bit taken from DIP3, high from DIP5. 00=3ships;01=4 ships;10=5ships;11=6ships;
#define DIP5 0 //? 
#define DIP6 0 //? 0x00 (0b0) = extra ship at 1500, 0x01 (0b1) = extra ship at 1000
#define DIP7 0 //? Coin info displayed in demo screen 0x00 (0b0) = ON; 0x01 (0b1) = OFF
//! ---

//& Sound effect files
#define SHOOT_SOUND_FILE "sounds/shoot.wav"
#define INVADER_KILLED_SOUND_FILE "sounds/invaderkilled.wav"
#define PLAYER_KILLED_SOUND_FILE "sounds/playerkilled.wav"
#define UFO_LOWPITCH_SOUND_FILE "sounds/ufo_lowpitch.wav"
#define UFO_HIGHPITCH_SOUND_FILE "sounds/ufo_highpitch.wav"
#define FLEET_MOVEMENT_1_SOUND_FILE "sounds/fastinvader1.wav"
#define FLEET_MOVEMENT_2_SOUND_FILE "sounds/fastinvader2.wav"
#define FLEET_MOVEMENT_3_SOUND_FILE "sounds/fastinvader3.wav"
#define FLEET_MOVEMENT_4_SOUND_FILE "sounds/fastinvader4.wav"
//& ---

#define NUMBER_OF_LOOPS_BEFORE_TIME_FIX 2000
//! ---

#include "../emulator.h"
#include "../utils.h"

#include "raylib.h"

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define INTEL_8080_CLOCK 2000000
#define HALF_FRAME_CYCLES 16666
#define RESOLUTION_X 224
#define RESOLUTION_Y 256

//! Shift register implementation
typedef struct Shift_Register {
    uint16_t data;
    uint8_t offset;
} Shift_Register;

void initialize_shift_register(Shift_Register *shift_register) {
    shift_register->data = 0x0000;
    shift_register->offset = 0;
}

static inline uint8_t get_shift_register_data(const Shift_Register *shift_register) {
    return (uint8_t) (shift_register->data << shift_register->offset >> 8);
}

static inline void write_into_shift_register(Shift_Register *shift_register, uint8_t input_data) {
    shift_register->data = (shift_register->data >> 8) | ((uint16_t) input_data << 8);
}
//! ---

//! Sounds implementation
typedef struct Sounds {
    Sound shoot;
    Sound invader_killed;
    Sound ufo_lowpitch;
    Sound ufo_highpitch;
    Sound player_died;
    Sound fleet_movement_1;
    Sound fleet_movement_2;
    Sound fleet_movement_3;
    Sound fleet_movement_4;
} Sounds;

void initialize_sounds(Sounds *sounds) {
    sounds->shoot = LoadSound(SHOOT_SOUND_FILE);
    sounds->invader_killed = LoadSound(INVADER_KILLED_SOUND_FILE);
    sounds->ufo_lowpitch = LoadSound(UFO_LOWPITCH_SOUND_FILE);
    sounds->ufo_highpitch = LoadSound(UFO_HIGHPITCH_SOUND_FILE);
    sounds->player_died = LoadSound(PLAYER_KILLED_SOUND_FILE);
    sounds->fleet_movement_1 = LoadSound(FLEET_MOVEMENT_1_SOUND_FILE);
    sounds->fleet_movement_2 = LoadSound(FLEET_MOVEMENT_2_SOUND_FILE);
    sounds->fleet_movement_3 = LoadSound(FLEET_MOVEMENT_3_SOUND_FILE);
    sounds->fleet_movement_4 = LoadSound(FLEET_MOVEMENT_4_SOUND_FILE);
}

void unload_sounds(Sounds *sounds) {
    UnloadSound(sounds->shoot);
    UnloadSound(sounds->invader_killed);
    UnloadSound(sounds->ufo_lowpitch);
    UnloadSound(sounds->ufo_highpitch);
    UnloadSound(sounds->player_died);
    UnloadSound(sounds->fleet_movement_1);
    UnloadSound(sounds->fleet_movement_2);
    UnloadSound(sounds->fleet_movement_3);
    UnloadSound(sounds->fleet_movement_4);
}


void space_invaders_sound_effect_handler(const IO_Bus *io_bus, const Sounds *sounds) {
        static uint8_t previous_io_port_3_write_data;    
        static uint8_t previous_io_port_5_write_data;    

        uint8_t current_io_port_3_write_data = io_bus->io_ports[3].write_data;
        uint8_t current_io_port_5_write_data = io_bus->io_ports[5].write_data;

        uint8_t prev_and_cur_port_3_diff = current_io_port_3_write_data ^ previous_io_port_3_write_data;
        uint8_t prev_and_cur_port_5_diff = current_io_port_5_write_data ^ previous_io_port_5_write_data;


        //? " >> *bit* " shows which bit of the port are we working with
        if (prev_and_cur_port_3_diff != 0x00) {
            if (((prev_and_cur_port_3_diff >> 1 & 0x01) == 1) && (current_io_port_3_write_data >> 1 & 0x01) == 1) { PlaySound(sounds->shoot); } 
            if (((prev_and_cur_port_3_diff >> 2 & 0x01) == 1) && (current_io_port_3_write_data >> 2 & 0x01) == 1) { PlaySound(sounds->player_died); } 
            if (((prev_and_cur_port_3_diff >> 3 & 0x01) == 1) && (current_io_port_3_write_data >> 3 & 0x01) == 1) { PlaySound(sounds->invader_killed); } 
        }
        
        if (prev_and_cur_port_5_diff != 0x00) {
            if (((prev_and_cur_port_5_diff >> 0 & 0x01) == 1) && (current_io_port_5_write_data & 0x01) == 1 ) { PlaySound(sounds->fleet_movement_1); }
            if (((prev_and_cur_port_5_diff >> 1 & 0x01) == 1) && (current_io_port_5_write_data >> 1 & 0x01) == 1 ) { PlaySound(sounds->fleet_movement_2); }
            if (((prev_and_cur_port_5_diff >> 2 & 0x01) == 1) && (current_io_port_5_write_data >> 2 & 0x01) == 1 ) { PlaySound(sounds->fleet_movement_3); }
            if (((prev_and_cur_port_5_diff >> 3 & 0x01) == 1) && (current_io_port_5_write_data >> 3 & 0x01) == 1 ) { PlaySound(sounds->fleet_movement_4); }
            if (((prev_and_cur_port_5_diff >> 4 & 0x01) == 1) && (current_io_port_5_write_data >> 4 & 0x01) == 1 ) { PlaySound(sounds->ufo_lowpitch); }
            
        }
        
        if ((current_io_port_3_write_data & 0x01) == 1 && !IsSoundPlaying(sounds->ufo_highpitch)) { PlaySound(sounds->ufo_highpitch); } //? This one is for the mystery alien, it's supposed to loop as long as it's 1 (i'm sure they could come up with a way to standardize the way the handle sounds. though it's probably just that my implmentation is logically incompatible cause their stuff was analog.)

        previous_io_port_3_write_data = current_io_port_3_write_data;
        previous_io_port_5_write_data = current_io_port_5_write_data;
}

//! ---


void update_display(const uint8_t *memory) { //? Updates the space invaders display
    //& image is at $2400-$3fff. 256x224 pixels
    BeginDrawing();
    ClearBackground(BLACK);

    Color pixel_color;
    int actual_x;
    int actual_y;

    int x;
    for (int y=0; y<RESOLUTION_X; y++) {
        for (int x8=0; x8<RESOLUTION_Y/8; x8++) {
            for (int i=0; i<8; i++) {
                x=x8*8+i;
                if (((memory[0x2400+(224*256/8)-1-(y*(256/8)+x8)] << i >> 7) & 1) == 1) {
                    //* the screen is stored rotated in memory, so i switch x and y
                    actual_x = (RESOLUTION_X-1-y)*SCALING;
                    actual_y = x*SCALING;
                    if (actual_y>=32*SCALING && actual_y<64*SCALING) { pixel_color = RED; }
                    else if (actual_y>=184*SCALING && actual_y<240*SCALING) { pixel_color = GREEN; }
                    else if (actual_y>=240*SCALING && actual_x<136*SCALING) { pixel_color = GREEN; }
                    else { pixel_color = WHITE; }

                    DrawRectangle(actual_x, actual_y, SCALING, SCALING, pixel_color);
                }
            }
        }
    }
    EndDrawing();
}

void space_invaders_video_interrupts_handler(State8080 *state, const unsigned long long overall_clock_cycles, const unsigned long long previous_overall_clock_cycles) { //? Handles the frame and top frame interrupts that space invaders uses to generate the image buffer.
    //& Intel 8080 is 2MHZ, space invaders runs at 60 FPS => screen needs to be refreshed every 2,000,000/60≈33333, half interrupt at 16666
    int prev_halves_passed = previous_overall_clock_cycles/HALF_FRAME_CYCLES;
    int halves_passed = overall_clock_cycles/HALF_FRAME_CYCLES;

    if (prev_halves_passed != halves_passed) {
        switch (halves_passed%2){
            case 1: //? Mid-screen interrupt (draws top half)
                {
                    generateInterrupt(&(state->interrupt_bus), 0xCF); //* 0xCF = RST 1
                    break;
                }
            case 0: //? End-of-frame interrupt (draws bottom half)
                {   
                    update_display(state->memory);
                    generateInterrupt(&(state->interrupt_bus), 0xD7); //* 0xD7 = RST 2
                    break;
                }
        }
    }
}

void space_invaders_shift_register_io_handler(IO_Bus *io_bus, Shift_Register *shift_register) {
    if (io_bus->did_write) {
        switch (io_bus->used_port_id) {
            case 2: //^ shift amount inout
                {
                    shift_register->offset = io_bus->io_ports[2].write_data&0x07;
                    io_bus->io_ports[3].read_data = get_shift_register_data(shift_register);
                } break;
            case 4: //^ shift register input
                {
                    write_into_shift_register(shift_register, io_bus->io_ports[4].write_data);
                    io_bus->io_ports[3].read_data = get_shift_register_data(shift_register);
                } break;
        }
        io_bus->did_write = 0;
    }
}

uint8_t port_2_default_data = ((uint8_t) DIP3)<<0 | ((uint8_t) DIP5)<<1 | ((uint8_t) DIP6)<<3 | ((uint8_t) DIP7)<<7; //? DIP settings
void space_invaders_input_handler(IO_Bus *io_bus) {
    uint8_t port_data_0 = 0x0E; //* bits 1,2,3 always 1
    uint8_t port_data_1 = 0x08; //* bit 3 always 1
    uint8_t port_data_2 = port_2_default_data;

    if (IsKeyDown(COIN_INSERT_KEY)) { port_data_1 |= 0x01; } //^ port 1 bit 0; Coin insert
    if (IsKeyDown(START_WITH_TWO_PLAYERS_KEY)) { port_data_1 |= 0x02; } //^ port 1 bit 1; Player 2 start
    if (IsKeyDown(START_WITH_ONE_PLAYER_KEY)) { port_data_1 |= 0x04; } //^ port 1 bit 2; Player 1 start
    if (IsKeyDown(PLAYER_ONE_SHOOT_KEY)) { port_data_1 |= 0x10; } //^ port 1 bit 4; Player 1 shoot
    if (IsKeyDown(PLAYER_ONE_LEFT_KEY)) { port_data_1 |= 0x20; } //^ port 1 bit 5; Player 1 left
    if (IsKeyDown(PLAYER_ONE_RIGHT_KEY)) { port_data_1 |= 0x40; } //^ port 1 bit 6; Player 1 right
    if (IsKeyDown(PLAYER_TWO_SHOOT_KEY)) { port_data_2 |= 0x10; } //^ port 2 bit 4; Player 2 shoot
    if (IsKeyDown(PLAYER_TWO_LEFT_KEY)) { port_data_2 |= 0x20; } //^ port 2 bit 5; Player 2 left
    if (IsKeyDown(PLAYER_TWO_RIGHT_KEY)) { port_data_2 |= 0x40; } //^ port 2 bit 6; Player 2 right
    //& this three are named like this in the hardware breakdown, but they don't really do anything somehow
    if (IsKeyDown(SHOOT_KEY)) { port_data_0 |= 0x10; } //^ port 0 bit 4; Shoot
    if (IsKeyDown(LEFT_KEY)) { port_data_0 |= 0x20; } //^ port 0 bit 5; Left
    if (IsKeyDown(RIGHT_KEY)) { port_data_0 |= 0x40; } //^ port 0 bit 6; Right
    //& ---

    io_bus->io_ports[0].read_data = port_data_0;
    io_bus->io_ports[1].read_data = port_data_1;
    io_bus->io_ports[2].read_data = port_data_2;

}

static inline void time_fix_handler(long long overall_clock_cycles, long long i, double start_time) {
    if (i%NUMBER_OF_LOOPS_BEFORE_TIME_FIX == 0) {
            WaitTime(((double) overall_clock_cycles)/INTEL_8080_CLOCK-(GetTime()-start_time));
    }
}

int main(int argc, char* argv[]) { //* arg 1 - filename of the binary; arg 2 - address in ram where to load the program to. 0 by default
    //! Argument handling
    if (argc == 1) {
        printf("Arguments not provided.\n");
        exit(1);
    }
    //! ---

    //! Window & sound handling
    printf("Initial window and sound setup.\n\n");
    InitWindow(RESOLUTION_X * SCALING, RESOLUTION_Y * SCALING, "Space Invaders Intel 8080");
    InitAudioDevice();
    
    Sounds sounds;
    initialize_sounds(&sounds);
    
    printf("\nComplete.\n\n");
    //! ---

    //! File reading 
    printf("Initial ROM and emulator setup.\n");
    uint8_t *binary_file_buffer;
    int fsize = read_binary_file(argv[1], &binary_file_buffer);

    State8080 *state;
    initializeI8080(&state);

    memcpy(state->memory, binary_file_buffer, fsize); //? Loads the binary into the state memory
    free(binary_file_buffer);
    printf("Complete.\n\n");
    //! ---
    
    //! Shift register handling
    printf("Initial shift register setup.\n");
    Shift_Register shift_register;
    initialize_shift_register(&shift_register);

    unsigned long long previous_loop_overall_clock_cycles = 0;
    unsigned long long overall_clock_cycles = 0;
    printf("Complete.\n\n");
    //! ---

    //! Main loop
    printf("Main loop start.\n");
    double start_time = GetTime();
    long long i=0;
    while (state->pc<=fsize && !WindowShouldClose()) {
        previous_loop_overall_clock_cycles = overall_clock_cycles;

        cpu_emulation_handler(state, &overall_clock_cycles);
        space_invaders_video_interrupts_handler(state, overall_clock_cycles, previous_loop_overall_clock_cycles);
        space_invaders_shift_register_io_handler(&(state->io_bus), &shift_register);
        space_invaders_input_handler(&(state->io_bus));
        space_invaders_sound_effect_handler(&(state->io_bus), &sounds);
        time_fix_handler(overall_clock_cycles, i, start_time);


        i++;
    }
    //! ---

    printf("Main loop end.\n\n");

    printf("Closing window, freeing memory\n\n");

    //! Cleaning up
    unload_sounds(&sounds);
    CloseAudioDevice();
    CloseWindow();
    free(state->memory);
    free(state);
    //! ---

    printf("\nComplete.\n");

} 




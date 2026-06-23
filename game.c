/** @file game.c
    @author Archie O'Sullivan (aos33), Andre Liswoyo (ali133)
    @date 17 October 2025
    @brief Main game logic, stores game data
*/

#include "system.h"
#include "tinygl.h"
#include "navswitch.h"
#include "gameobjects.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "task.h"
#include "timer.h"
#include "button.h"
#include "ir_uart.h"
#include "../fonts/font3x5_1.h"


#define DISPLAY_TASK_RATE 500
#define BUTTON_TASK_RATE 10
#define GAME_TASK_RATE 10
#define TEXT_TASK_RATE 10
#define MOVEMENT_SPEED 1

static game_object_list_t player_bullets;
static game_object_list_t enemy_bullets;
static player_t player;
static vec_t input;

static game_state_t last_state = GAME_PLAYING;


/*
The coordinates at which each life will be rendered on the UI.
*/
static vec_t life_positions[3] = {
    (vec_t) {.x = 0, .y = TINYGL_HEIGHT - 1},
    (vec_t) {.x = 2, .y = TINYGL_HEIGHT - 1},
    (vec_t) {.x = 4, .y = TINYGL_HEIGHT - 1}
};


/*
Renders the number of lives the player has on the bottom row.
*/
static void render_lives_ui(uint8_t lives) 
{
    for (uint8_t i = 0; i < lives; i++) {
        vec_t life_position = life_positions[i];
        tinygl_point_t point = {life_position.x, life_position.y};
        tinygl_draw_point(point, 1);
    }
}


/*
Draws all the active objects in an object list
*/ 
static void draw_gameobject_list(const game_object_list_t* obj_list)
{
    for (size_t i = 0; i < obj_list->count; i++) {
        game_object_t obj = obj_list->array[i];
        tinygl_point_t point = {obj.pos.x, obj.pos.y};
        if (obj.active) {
            tinygl_draw_point(point, 1);
        }
    }
}


/*
Handles rendering the game state to the LED matrix.
*/
static void display_task(__unused__ void *data)
{
    if (CURRENT_GAME_STATE == GAME_PLAYING) {
        // Draw player, bullets, lives, power-ups
        // Clear screen
        tinygl_clear();

        // Draw bullets
        draw_gameobject_list(&player_bullets);
        draw_gameobject_list(&enemy_bullets);

        // Draw player
        tinygl_point_t point = {player.pos.x, player.pos.y};
        tinygl_draw_point(point, 1);

        // Draw player lives UI
        render_lives_ui(player.lives);
    }
    tinygl_update();
}

/*
The task that handles player input.
*/
static void input_task(__unused__ void *data)
{
    if (CURRENT_GAME_STATE != GAME_PLAYING)
        return;

    navswitch_update();
    button_update ();

    input.x = MOVEMENT_SPEED * 
        (navswitch_down_p(NAVSWITCH_EAST) - navswitch_down_p(NAVSWITCH_WEST));
    
    input.y = MOVEMENT_SPEED * 
        (navswitch_down_p(NAVSWITCH_SOUTH) - navswitch_down_p(NAVSWITCH_NORTH));
        
    update_player(&player, input);

    if (navswitch_push_event_p(NAVSWITCH_PUSH) || button_push_event_p(BUTTON1)) {
        create_player_bullet(&player_bullets, &player);
    }

}

/*
The task that handles player input.
*/
static void game_task(__unused__ void *data)
{
    if (CURRENT_GAME_STATE != GAME_PLAYING)
        return;

    update_bullet_list(&player_bullets, &player);
    update_bullet_list(&enemy_bullets, &player); 
    

    // Receive enemy data.
    bool player_killed = false;
    vec_t incoming;
    recv_data(&player_killed, &incoming);

    if (player_killed && CURRENT_GAME_STATE == GAME_PLAYING) {
        CURRENT_GAME_STATE = GAME_VICTORY;
    }

    if (!vec_equals(incoming, (vec_t) {.x = -1, .y = -1}))
        create_enemy_bullet(&enemy_bullets, incoming);


}

/*
The task that handles displaying victory/game over messages.
*/
static void text_task(__unused__ void *data)
{
    // Set the text only when the game state changes
    if (CURRENT_GAME_STATE != last_state)
    {
        if (CURRENT_GAME_STATE == GAME_OVER) {
            tinygl_clear();
            tinygl_text("GAME OVER!");

        }
        else if (CURRENT_GAME_STATE == GAME_VICTORY) {
            tinygl_clear();
            tinygl_text("VICTORY!");

        }

        last_state = CURRENT_GAME_STATE;
    }
}



/*
Initialise all the systems and player.
*/
static void game_init(void) 
{
    system_init ();
    navswitch_init();
    display_init();
    button_init();
    tinygl_init(DISPLAY_TASK_RATE);
    ir_uart_init();

    tinygl_font_set(&font3x5_1);
    tinygl_text_mode_set(TINYGL_TEXT_MODE_SCROLL);
    tinygl_text_dir_set(TINYGL_TEXT_DIR_ROTATE);
    tinygl_text_speed_set(10);

    // Create the player in the middle of the screen.
    vec_t new_pos = {
        .x = 2,
        .y = 2
    };

    player = (player_t) {
        .pos = new_pos,
        .lives = LIVES
    };
}

/*
Main function that runs the game.
*/
int main (void)
{  
    game_init();
    
    // Run tasks
    task_t tasks[] = 
    {
        {.func = display_task, .period = TASK_RATE/DISPLAY_TASK_RATE},
        {.func = input_task, .period = TASK_RATE/BUTTON_TASK_RATE},
        {.func = text_task, .period = TASK_RATE/TEXT_TASK_RATE},
        {.func = game_task, .period = TASK_RATE/GAME_TASK_RATE}
        
    };
    task_schedule(tasks, ARRAY_SIZE(tasks));
}
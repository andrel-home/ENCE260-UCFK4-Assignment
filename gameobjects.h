/** @file gameobjects.h
    @author Archie O'Sullivan (aos33), Andre Liswoyo (ali133)
    @date 17 October 2025
    @brief Handles gameobject types and functions
*/

#ifndef GAMELIB_H
#define GAMELIB_H

#include "system.h"
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "ir_uart.h"


#define MAX_BULLETS 3
#define LIVES 3
#define SCREEN_HEIGHT 7
#define SCREEN_WIDTH 5
#define GUI_HEIGHT 1


typedef enum {
    GAME_PLAYING,
    GAME_OVER,
    GAME_VICTORY
} game_state_t;

extern game_state_t CURRENT_GAME_STATE;

// Bullet directions
enum {OUTGOING=-1, INCOMING=1};

typedef struct {
    int8_t x;
    int8_t y;
} vec_t;

typedef struct {
    vec_t pos;
    int8_t lives;
} player_t;

typedef struct {
    vec_t pos;
    bool active;
    vec_t vel;
} game_object_t;

typedef struct {
  game_object_t array[MAX_BULLETS];
  size_t count;
} game_object_list_t;

/**
Recieve an enemies bullet and returns x position.
    @param player_killed returns whether or not the other player has died
    @param recv_bullet_pos returns the position of a bullet fired by the other player
*/
void recv_data(bool* player_killed, vec_t* recv_bullet_pos);


/**
Update the players position.
    @param player a pointer to the player
    @param input the player's current input vector.
*/
void update_player(player_t* player, vec_t input);

/** 
Creates an outgoing bullet at the player's position
    @param bullets the bullet array to add to
    @param player a pointer to the player
*/
void create_player_bullet(game_object_list_t* bullets, player_t* player);


/**
Creates an incoming bullet fired by the other player
    @param bullets the bullet array to add to
    @param pos the position to place the bullet
*/
void create_enemy_bullet(game_object_list_t* bullets, vec_t pos);

/** 
Initialise the bullets array
    @param bullets array to initialise
*/
void init_bullets(game_object_list_t* bullets);

/**
Handles bullet logic for each frame.
    @param bullet a pointer to the bullet
    @param player a pointer to the player
*/
void update_bullet(game_object_t* bullet, player_t* player);

/** 
Updates all the bullets in a gameobject list.
    @param obj_list the list of bullets
    @param player the player
*/
void update_bullet_list(game_object_list_t* obj_list, player_t* player);

/** 
Add two vectors.
    @param vec1 the first vector
    @param vec2 the second vector
*/
vec_t vec_add(vec_t vec1, vec_t vec2);

/** 
Check if two vectors are equal.
    @param vec1 the first vector
    @param vec2 the second vector
*/
bool vec_equals(vec_t vec1, vec_t vec2);


#endif //GAMELIB_H

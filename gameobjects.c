/** @file gameobjects.c
    @author Archie O'Sullivan (aos33), Andre Liswoyo (ali133)
    @date 17 October 2025
    @brief Handles gameobject types and functions
*/

#include "gameobjects.h"
#include "transmission.h"  // For receive_byte
#include <stdint.h>
#include <stdbool.h>

game_state_t CURRENT_GAME_STATE = GAME_PLAYING;

/*
Transmit game data to other player
*/
static void transmit_data(game_object_t bullet, bool has_died)
{
    uint8_t packet = 0;
    // Bits 0-3 are the position to spawn the bullet
    packet |= (bullet.pos.y & 0x07) << sizeof(bool); 
    // 4th bit to 
    packet |= has_died;
    transmit_byte(packet, CHECKSUM_BITS);
}

/*
Mirrors the bullets position on the board when receiving
*/ 
static uint8_t mirror_bullet(uint8_t bullet_y_pos) 
{
    // Subtract 1 to account for indexing from zero
    return (SCREEN_HEIGHT - 1 - GUI_HEIGHT - bullet_y_pos);    
}

/*
Recieve game data from the other player
*/
void recv_data(bool* player_killed, vec_t* recv_bullet_pos) 
{
    uint8_t packet = receive_byte(CHECKSUM_BITS);
    // If packet is valid.
    if (packet != 0xFF) {
        vec_t bullet_pos; 
        bullet_pos.x = 0;
        bullet_pos.y = mirror_bullet(packet >> sizeof(bool));
        *player_killed = packet & 0x1;
    
        *recv_bullet_pos = bullet_pos;
    } else {
        // Set bullet to invalid bullet.
        *recv_bullet_pos = (vec_t) {
            .x = -1,
            .y = -1
        };
    }

}

/*
Create a new bullet
*/
static void create_bullet(game_object_list_t* bullets, game_object_t new_bullet)
{
    if (bullets->count >= MAX_BULLETS) {
        return;
    }
    bullets->array[bullets->count++] = new_bullet;
    
}


/*
Reuses an inactive bullet to save memory.
*/
static void reuse_bullet(game_object_t* bullet, game_object_t new_bullet)
{
    
    bullet->pos = new_bullet.pos;
    bullet->vel = new_bullet.vel;
    bullet->active = true;
    
}

/*
Toggles the bullet at the player's position.
*/
static void shoot_bullet(game_object_list_t* bullets, game_object_t new_bullet)
{
    // Find a bullet for that position, and toggle it's activity.
    for (size_t i = 0; i < bullets->count; i++) {
        game_object_t* bullet = bullets->array + i;
        if (!bullet->active) {
            reuse_bullet(bullet, new_bullet);
            return;
        }
    }
    // If not found, no bullet, thus create
    create_bullet(bullets, new_bullet);
}

/*
Creates an outgoing bullet at the player's position
*/
void create_player_bullet(game_object_list_t* bullets, player_t* player)
{
    game_object_t new_bullet = (game_object_t) {
        .pos = player->pos,
        .active = true,
        .vel = (vec_t) {
            .x = OUTGOING,
            .y = 0
        }
    };

    shoot_bullet(bullets, new_bullet);
}

/*
Creates an incoming bullet fired by the other player
*/ 
void create_enemy_bullet(game_object_list_t* bullets, vec_t pos)
{
    game_object_t new_bullet = (game_object_t) {
        .pos = pos,
        .active = true,
        .vel = (vec_t) {
            .x = INCOMING,
            .y = 0
        }
    };

    shoot_bullet(bullets, new_bullet);
}


/*
Handles the players lives.
*/
static void damage_player(player_t* player)
{
    if (player->lives > 0) {
        player->lives--;
    }
    if (player->lives == 0) {
        transmit_data((game_object_t){}, true);
        CURRENT_GAME_STATE = GAME_OVER;
    }
}

/*
Returns whether a collision will occur on the next frame given the player's
position and input.
*/
static bool player_border_collision(vec_t player, vec_t input) 
{ 
    // Prevent player from going off screen.
    vec_t new_pos = vec_add(player, input);
    if (new_pos.x < 0 || new_pos.x >= SCREEN_WIDTH
        || new_pos.y < 0 || new_pos.y >= SCREEN_HEIGHT - GUI_HEIGHT
    ) {
        return true;
    }
    return false;
}

/*
Update the player's position based on input
*/
void update_player(player_t* player, vec_t input)  
{
    // If collision, don't move.
    if (player_border_collision(player->pos, input))
        return;

    player->pos.x += input.x;
    player->pos.y += input.y;
}


/*
Returns whether the bullet has collided with the player.
*/
static bool bullet_player_collision(game_object_t* bullet, player_t* player)
{
    // Player can not take damage from their own bullets.
    if (bullet->vel.x == OUTGOING)
        return false;

    if (vec_equals(bullet->pos, player->pos)) {
        damage_player(player);
        bullet->active = false;
        return true;
    }
    return false;
}


/*
Checks if the bullet has hit the edge of the screen.
and deactivates it if so. 

Returns if the bullet has collided with border
*/
static bool bullet_border_collision(game_object_t* bullet)
{
    // Check if bullet is past the bounds of the playable area
    if (bullet->pos.x <= -1) {
        transmit_data(*bullet, false);
        bullet->active = false;
        return true;
    } else if (bullet->pos.x >= SCREEN_WIDTH) {
        bullet->active = false;
        return true;
    }
    return false;
}

/*
Handles bullet logic for each frame.
*/
void update_bullet(game_object_t* bullet, player_t* player) 
{
    // Detect collision with player before and after moving.
    if (bullet_player_collision(bullet, player)) {
        return;
    }
    bullet->pos = vec_add(bullet->pos, bullet->vel);
    bullet_border_collision(bullet);
    bullet_player_collision(bullet, player);

}

/*
Updates all the bullets in a gameobject list.
*/
void update_bullet_list(game_object_list_t* obj_list, player_t * player)
{
    for (size_t i = 0; i < obj_list->count; i++) {
        game_object_t* bullet = obj_list->array + i;
        if (bullet->active) {
            update_bullet(bullet, player);
        }
    }
}

/*
Add two vectors.
*/
vec_t vec_add(vec_t vec1, vec_t vec2)
{
    vec1.x += vec2.x; 
    vec1.y += vec2.y;
    return vec1;
}

/*
Check if two vectors are equal.
*/
bool vec_equals(vec_t vec1, vec_t vec2)
{
    return vec1.x == vec2.x && vec1.y == vec2.y;
}




#pragma once

#include <godot_cpp/classes/area2d.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/random_number_generator.hpp>

namespace godot {

// Collision layers (bit values).
constexpr uint32_t LAYER_PLAYER = 1 << 0;
constexpr uint32_t LAYER_ENEMY = 1 << 1;
constexpr uint32_t LAYER_BULLET = 1 << 2;

// WASD to move, aim with the mouse, hold left click to shoot.
class Player : public CharacterBody2D {
    GDCLASS(Player, CharacterBody2D)

    double speed = 320.0;
    double fire_delay = 0.12;
    double fire_cooldown = 0.0;
    double invulnerable = 0.0;
    int health = 5;

    void shoot();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _physics_process(double delta) override;
    void _draw() override;

    void hit();
    int get_health() const { return health; }
};

// Flies straight, damages the first enemy it touches.
class Bullet : public Area2D {
    GDCLASS(Bullet, Area2D)

    double speed = 750.0;
    double life = 1.2;
    bool spent = false;

    void _on_area_entered(Area2D *area);

protected:
    static void _bind_methods() {}

public:
    void _ready() override;
    void _physics_process(double delta) override;
    void _draw() override;
};

// Chases the player; dies after enough hits or when it touches the player.
class Enemy : public Area2D {
    GDCLASS(Enemy, Area2D)

    double speed = 120.0;
    int health = 2;
    double flash = 0.0;
    bool dead = false;

    void _on_body_entered(Node2D *body);
    void die(bool killed_by_player);

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _physics_process(double delta) override;
    void _draw() override;

    void set_speed(double p_speed) { speed = p_speed; }
    void hit();
};

// Spawns enemies, keeps score, shows the HUD, handles game over / restart.
class Game : public Node2D {
    GDCLASS(Game, Node2D)

    Player *player = nullptr;
    Label *score_label = nullptr;
    Label *health_label = nullptr;
    Label *message_label = nullptr;
    Ref<RandomNumberGenerator> rng;

    int score = 0;
    double elapsed = 0.0;
    double spawn_timer = 1.0;
    bool game_over = false;

    void spawn_enemy();
    void update_hud();
    void _on_enemy_killed();
    void _on_player_health_changed(int health);
    void _on_player_died();

protected:
    static void _bind_methods() {}

public:
    void _ready() override;
    void _process(double delta) override;
    void _draw() override;
};

} // namespace godot

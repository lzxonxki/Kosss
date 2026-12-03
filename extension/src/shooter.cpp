#include "shooter.h"

#include <godot_cpp/classes/circle_shape2d.hpp>
#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static void add_circle_shape(Node *owner, double radius) {
    Ref<CircleShape2D> circle;
    circle.instantiate();
    circle->set_radius(radius);
    CollisionShape2D *shape = memnew(CollisionShape2D);
    shape->set_shape(circle);
    owner->add_child(shape);
}

// ---------------------------------------------------------------- Player

void Player::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_health"), &Player::get_health);
    ClassDB::bind_method(D_METHOD("hit"), &Player::hit);
    ADD_SIGNAL(MethodInfo("health_changed", PropertyInfo(Variant::INT, "health")));
    ADD_SIGNAL(MethodInfo("died"));
}

void Player::_ready() {
    add_to_group("player");
    set_collision_layer(LAYER_PLAYER);
    set_collision_mask(0);
    add_circle_shape(this, 16.0);
}

void Player::_physics_process(double delta) {
    Input *input = Input::get_singleton();

    Vector2 dir;
    if (input->is_physical_key_pressed(KEY_W)) dir.y -= 1;
    if (input->is_physical_key_pressed(KEY_S)) dir.y += 1;
    if (input->is_physical_key_pressed(KEY_A)) dir.x -= 1;
    if (input->is_physical_key_pressed(KEY_D)) dir.x += 1;
    set_velocity(dir.normalized() * speed);
    move_and_slide();

    // Keep the player on screen.
    Vector2 size = get_viewport_rect().size;
    Vector2 pos = get_position();
    set_position(Vector2(CLAMP(pos.x, 16.0f, size.x - 16.0f), CLAMP(pos.y, 16.0f, size.y - 16.0f)));

    look_at(get_global_mouse_position());

    fire_cooldown -= delta;
    if (invulnerable > 0.0) invulnerable -= delta;
    if (input->is_mouse_button_pressed(MOUSE_BUTTON_LEFT) && fire_cooldown <= 0.0) {
        shoot();
        fire_cooldown = fire_delay;
    }
    queue_redraw();
}

void Player::shoot() {
    Bullet *bullet = memnew(Bullet);
    Vector2 forward = Vector2(1, 0).rotated(get_rotation());
    bullet->set_position(get_position() + forward * 22.0);
    bullet->set_rotation(get_rotation());
    get_parent()->add_child(bullet);
}

void Player::hit() {
    if (invulnerable > 0.0 || health <= 0) return;
    health -= 1;
    invulnerable = 1.0;
    emit_signal("health_changed", health);
    if (health <= 0) {
        set_physics_process(false);
        hide();
        emit_signal("died");
    }
}

void Player::_draw() {
    // Blink while invulnerable.
    if (invulnerable > 0.0 && int(invulnerable * 10.0) % 2 == 0) return;
    PackedVector2Array ship;
    ship.push_back(Vector2(20, 0));
    ship.push_back(Vector2(-14, -13));
    ship.push_back(Vector2(-8, 0));
    ship.push_back(Vector2(-14, 13));
    draw_colored_polygon(ship, Color(0.35, 0.85, 1.0));
}

// ---------------------------------------------------------------- Bullet

void Bullet::_ready() {
    set_collision_layer(LAYER_BULLET);
    set_collision_mask(LAYER_ENEMY);
    add_circle_shape(this, 5.0);
    connect("area_entered", callable_mp(this, &Bullet::_on_area_entered));
}

void Bullet::_physics_process(double delta) {
    translate(Vector2(speed * delta, 0).rotated(get_rotation()));
    life -= delta;
    if (life <= 0.0) queue_free();
}

void Bullet::_on_area_entered(Area2D *area) {
    Enemy *enemy = Object::cast_to<Enemy>(area);
    if (spent || enemy == nullptr) return;
    spent = true;
    enemy->hit();
    queue_free();
}

void Bullet::_draw() {
    draw_circle(Vector2(), 4.0, Color(1.0, 0.9, 0.35));
}

// ---------------------------------------------------------------- Enemy

void Enemy::_bind_methods() {
    ClassDB::bind_method(D_METHOD("hit"), &Enemy::hit);
    ADD_SIGNAL(MethodInfo("killed"));
}

void Enemy::_ready() {
    set_collision_layer(LAYER_ENEMY);
    set_collision_mask(LAYER_PLAYER);
    add_circle_shape(this, 15.0);
    connect("body_entered", callable_mp(this, &Enemy::_on_body_entered));
}

void Enemy::_physics_process(double delta) {
    if (flash > 0.0) flash -= delta;
    Node2D *target = Object::cast_to<Node2D>(get_tree()->get_first_node_in_group("player"));
    if (target != nullptr && target->is_visible()) {
        Vector2 dir = (target->get_position() - get_position()).normalized();
        translate(dir * speed * delta);
        set_rotation(dir.angle());
    }
    queue_redraw();
}

void Enemy::_on_body_entered(Node2D *body) {
    Player *player = Object::cast_to<Player>(body);
    if (player == nullptr) return;
    player->hit();
    die(false);
}

void Enemy::hit() {
    health -= 1;
    flash = 0.08;
    if (health <= 0) die(true);
}

void Enemy::die(bool killed_by_player) {
    if (dead) return;
    dead = true;
    if (killed_by_player) emit_signal("killed");
    queue_free();
}

void Enemy::_draw() {
    Color body = flash > 0.0 ? Color(1, 1, 1) : Color(0.95, 0.3, 0.35);
    draw_circle(Vector2(), 15.0, body);
    draw_circle(Vector2(8, -5), 3.0, Color(0.1, 0.1, 0.1));
    draw_circle(Vector2(8, 5), 3.0, Color(0.1, 0.1, 0.1));
}

// ---------------------------------------------------------------- Game

void Game::_ready() {
    rng.instantiate();
    rng->randomize();

    player = memnew(Player);
    player->set_position(get_viewport_rect().size / 2.0);
    add_child(player);
    player->connect("health_changed", callable_mp(this, &Game::_on_player_health_changed));
    player->connect("died", callable_mp(this, &Game::_on_player_died));

    CanvasLayer *hud = memnew(CanvasLayer);
    add_child(hud);

    score_label = memnew(Label);
    score_label->set_position(Vector2(16, 10));
    score_label->add_theme_font_size_override("font_size", 26);
    hud->add_child(score_label);

    health_label = memnew(Label);
    health_label->set_position(Vector2(16, 44));
    health_label->add_theme_font_size_override("font_size", 22);
    hud->add_child(health_label);

    message_label = memnew(Label);
    message_label->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
    message_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    message_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
    message_label->add_theme_font_size_override("font_size", 36);
    message_label->set_text("WASD to move, mouse to aim, hold left click to shoot");
    hud->add_child(message_label);

    update_hud();
    UtilityFunctions::print("Kosss shooter ready");
}

void Game::_process(double delta) {
    if (game_over) {
        if (Input::get_singleton()->is_physical_key_pressed(KEY_R)) {
            get_tree()->reload_current_scene();
        }
        return;
    }

    elapsed += delta;
    if (elapsed > 3.0 && message_label->is_visible()) message_label->hide();

    spawn_timer -= delta;
    if (spawn_timer <= 0.0) {
        spawn_enemy();
        // Spawn faster over time, down to 0.25 s between enemies.
        spawn_timer = MAX(0.25, 1.1 - elapsed * 0.015);
    }
}

void Game::spawn_enemy() {
    Vector2 size = get_viewport_rect().size;
    const double margin = 30.0;
    Vector2 pos;
    switch (rng->randi_range(0, 3)) {
        case 0: pos = Vector2(rng->randf_range(0, size.x), -margin); break;
        case 1: pos = Vector2(rng->randf_range(0, size.x), size.y + margin); break;
        case 2: pos = Vector2(-margin, rng->randf_range(0, size.y)); break;
        default: pos = Vector2(size.x + margin, rng->randf_range(0, size.y)); break;
    }

    Enemy *enemy = memnew(Enemy);
    enemy->set_position(pos);
    enemy->set_speed(rng->randf_range(90.0, 140.0) + elapsed * 2.0);
    enemy->connect("killed", callable_mp(this, &Game::_on_enemy_killed));
    add_child(enemy);
}

void Game::update_hud() {
    score_label->set_text("Score: " + String::num_int64(score));
    health_label->set_text("Health: " + String::num_int64(player->get_health()));
}

void Game::_on_enemy_killed() {
    score += 10;
    update_hud();
}

void Game::_on_player_health_changed(int) {
    update_hud();
}

void Game::_on_player_died() {
    game_over = true;
    update_hud();
    message_label->set_text("GAME OVER\nScore: " + String::num_int64(score) + "\nPress R to restart");
    message_label->show();
}

void Game::_draw() {
    // Simple background grid.
    Vector2 size = get_viewport_rect().size;
    Color line(1, 1, 1, 0.05);
    for (float x = 0; x < size.x; x += 64) draw_line(Vector2(x, 0), Vector2(x, size.y), line);
    for (float y = 0; y < size.y; y += 64) draw_line(Vector2(0, y), Vector2(size.x, y), line);
}

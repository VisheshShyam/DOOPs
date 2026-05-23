#if defined(__has_include)
#  if __has_include(<raylib.h>)
#    include <raylib.h>
#  elif __has_include("raylib.h")
#    include "raylib.h"
#  else
#    error "raylib.h not found. Please install raylib and update your includePath."
#  endif
#else
#  include <raylib.h> // Fallback: may produce include error if header not found
#endif

#if defined(__has_include)
#  if __has_include(<raymath.h>)
#    include <raymath.h>
#  elif __has_include("raymath.h")
#    include "raymath.h"
#  else
#    error "raymath.h not found. Please install raylib/raymath and update your includePath."
#  endif
#else
#  include <raymath.h>
#endif
#include <vector>
#include <memory>
#include <iostream>
using namespace std;

// virtual interface representing all the entites.
class IEntity {
public:
    virtual ~IEntity() = default;

    // Virtual functions to be overridden by derived classes
    virtual void Update(const vector<shared_ptr<IEntity>>& allEntities) = 0;
    virtual void Draw3D() = 0;
    virtual void Draw2D() = 0;

    virtual BoundingBox GetBounds() const = 0;
    virtual void TakeDamage(int amount) = 0;
    virtual bool IsDead() const = 0;
};


//Main parent 
class Entity : public IEntity {
protected:
    Vector3 position;
    int health;
    bool isDead;

public:
    Entity(Vector3 startPos, int startHealth)
        : position(startPos), health(startHealth), isDead(false) {
    }

    // getters
    Vector3 GetPosition() const { return position; }
    bool IsDead() const override { return isDead; }

    void TakeDamage(int amount) override {
        health -= amount;
        if (health <= 0) {
            isDead = true;
            health = 0;
        }
    }
};


class Monster : public Entity {
private:
    Vector3 size;
    Color color;

public:
    Monster(Vector3 startPos)
        : Entity(startPos, 100), size({ 2.0f, 4.0f, 2.0f }), color(DARKBROWN) {
    }

    void Update(const vector<shared_ptr<IEntity>>& allEntities) override {

        if (health < 100) color = DARKBLUE; // Visual feedback for being hit but not dead
    }

    void Draw3D() override {
        if (isDead) return;

        // Draw the monster as a basic 3D rectangular prism
        DrawCube(position, size.x, size.y, size.z, color);

        // Draw wires to give it depth without textures
        DrawCubeWires(position, size.x, size.y, size.z, MAROON);
    }
    void Draw2D() override {

    }

    BoundingBox GetBounds() const override {
        return BoundingBox{
            Vector3 { position.x - size.x / 2, position.y - size.y / 2, position.z - size.z / 2 },
            Vector3 { position.x + size.x / 2, position.y + size.y / 2, position.z + size.z / 2 }
        };
}
};

class Player : public Entity {
private:
    Camera3D camera;
    int screenWidth;
    int screenHeight;

public:
    Player(Vector3 startPos, int sWidth, int sHeight)
        : Entity(startPos, 100), screenWidth(sWidth), screenHeight(sHeight) {

        // camera position
        camera.position = startPos;
        camera.target = Vector3Add(startPos, { 0.0f, 0.0f, 1.0f });
        camera.up = { 0.0f, 1.0f, 0.0f };
        camera.fovy = 60.0f;
        camera.projection = CAMERA_PERSPECTIVE;
    }

    void Update(const vector<shared_ptr<IEntity>>& allEntities) override {
        
        UpdateCamera(&camera, CAMERA_FIRST_PERSON);
        position = camera.position;

        // Shooting logic
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Shoot(allEntities);
        }
    }

    void Draw2D() override {
        
        DrawLine(screenWidth / 2 - 10, screenHeight / 2, screenWidth / 2 + 10, screenHeight / 2, GREEN);
        DrawLine(screenWidth / 2, screenHeight / 2 - 10, screenWidth / 2, screenHeight / 2 + 10, GREEN);

        
        DrawRectangle(screenWidth / 2 + 50, screenHeight - 150, 40, 150, BLACK);
        DrawRectangle(screenWidth / 2 + 40, screenHeight - 150, 60, 20, BLACK); // Gun barrel
    }
    void Draw3D() override {
        
	}

    BoundingBox GetBounds() const override {
        // Player hitbox 
        return BoundingBox{
            Vector3 { position.x - 1.0f, position.y - 1.0f, position.z - 1.0f },
            Vector3 { position.x + 1.0f, position.y + 1.0f, position.z + 1.0f }
        };
    }

    Camera3D& GetCamera() { return camera; }

private:
    // shooting mechanism
    void Shoot(const vector<shared_ptr<IEntity>>& allEntities) {
        // Calculates the forward vector of the camera to create a ray
        Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
        Ray ray = { camera.position, forward };

        float closestHit = 9999.0f;
        shared_ptr<IEntity> hitTarget = nullptr;

        // Raycast against all entities
        for (const auto& entity : allEntities) {
            if (entity.get() == this || entity->IsDead()) 
                 continue; // Skip self and dead entities

            RayCollision collision = GetRayCollisionBox(ray, entity->GetBounds());

            if (collision.hit && collision.distance < closestHit) {
                closestHit = collision.distance;
                hitTarget = entity;
            }
        }

        // Deal damage if we hit something
        if (hitTarget != nullptr) {
            hitTarget->TakeDamage(90); // Instant kill 
        }
    }
};



int main() {
    const int screenWidth = 1200;
    const int screenHeight = 800;

    InitWindow(screenWidth, screenHeight, "BOOM");
    DisableCursor(); // Locks cursor to screen for FPS camera
    SetTargetFPS(60);

    // Stores all game objects using smart pointers
    vector<shared_ptr<IEntity>> entities;

    // Create the Player
    auto player = make_shared<Player>(Vector3{ 0.0f, 2.0f, 0.0f }, screenWidth, screenHeight);
    entities.push_back(player);

    // Creates Monsters scattered around
    entities.push_back(make_shared<Monster>(Vector3{ -8.0f, 2.0f, 10.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ 5.0f, 2.0f, 5.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ 12.0f, 2.0f, -6.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ -5.0f, 2.0f, -10.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ 10.0f, 2.0f, 5.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ 20.0f, 2.0f, 10.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ 25.0f, 2.0f, -6.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ -30.0f, 2.0f, -10.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ 2.0f, 2.0f, -6.0f }));
    entities.push_back(make_shared<Monster>(Vector3{ -60.0f, 2.0f, -10.0f }));

    while (!WindowShouldClose()) {
        
        for (auto& entity : entities) {
            if (!entity->IsDead()) {
				entity->Update(entities); // checks if the entity is dead before updating
            }
        }

        
        BeginDrawing();
        ClearBackground(MAROON);

        BeginMode3D(player->GetCamera());

        DrawPlane(Vector3{ 0.0f, 0.0f, 0.0f }, Vector2{ 100.0f, 50.0f }, GRAY);

        for (auto& entity : entities) {
            if (!entity->IsDead()) {
                entity->Draw3D(); 
            }
        }

        EndMode3D();

        
        for (auto& entity : entities) {
            if (!entity->IsDead()) {
                entity->Draw2D(); 
            }
        }

        DrawText("WASD to Move | MOUSE to Look | LEFT CLICK to Shoot", 10, 10, 20, BLACK);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
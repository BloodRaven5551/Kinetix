#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include <SDL.h>

#include "Collision/OBBCollider.h"
#include "Collision/PlaneCollider.h"
#include "Physics/PhysicsWorld.h"
#include "Physics/RigidBody.h"
#include "Renderer/TextRenderer.h"

/**
 * @brief Self-contained side-by-side dual-PhysicsWorld A/B Comparison Lab.
 *
 * Runs two isolated physics arenas from identical initial states with either
 * built-in comparison presets (Gravity, Restitution, Friction, CCD) or fully
 * personalized custom parameters (independent g, e, mu, mass, speed, shape).
 */
class ABCompareLab
{
public:
    enum class Preset : int
    {
        Gravity = 0,
        Restitution = 1,
        Friction = 2,
        CCD = 3,
        Custom = 4
    };

private:
    struct ArenaParams
    {
        float gravity = 9.81f;     // m/s^2 (+down, -up)
        float restitution = 0.72f; // 0..1
        float friction = 0.35f;    // 0..1.5
        float mass = 1.5f;         // kg
        float launchSpeed = 28.0f; // m/s (used in CCD preset)
        bool ccdEnabled = true;
    };

    struct MiniArena
    {
        PhysicsWorld world;
        std::vector<RigidBody> bodies;
        std::vector<PlaneCollider> planes;
        std::vector<std::vector<Vector2>> trails;
        float peakSpeed = 0.0f;
        int bounceCount = 0;
        float accum = 0.0f;
        float simTime = 0.0f;
        float floorY = 6.2f;
        float ceilY = 0.2f;
        std::string title;
        std::string subtitle;
        SDL_Color accent{ 71, 114, 179, 255 };

        void resetContainers()
        {
            world = PhysicsWorld();
            bodies.clear();
            planes.clear();
            bodies.reserve(32);
            planes.reserve(8);
            trails.clear();
            peakSpeed = 0.0f;
            bounceCount = 0;
            accum = 0.0f;
            simTime = 0.0f;
        }
    };

    bool open = false;
    bool paused = false;
    bool slowMo = false;
    bool customSpawnBox = false; // false = Ball + Box, true = 2 Boxes
    Preset activePreset = Preset::Gravity;
    ArenaParams paramsA;
    ArenaParams paramsB;
    MiniArena arenaA;
    MiniArena arenaB;
    SDL_Rect modalRect{ 0, 0, 0, 0 };

    static std::string fmt(float v, int prec = 2)
    {
        if (std::fabs(v) < 0.0005f) v = 0.0f;
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(prec) << v;
        return oss.str();
    }

    static bool inside(const SDL_Rect& r, int x, int y)
    {
        return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
    }

    // Signed distance convention: dot(normal, p) - distance >= 0 is inside arena
    static void setupArenaBounds(MiniArena& a, float floorY = 6.2f, float ceilY = 0.2f, float wallRest = 0.25f)
    {
        a.floorY = floorY;
        a.ceilY = ceilY;
        // Floor (normal up: -y - (-floorY) >= 0  =>  y <= floorY)
        a.planes.emplace_back(Vector2(0.0f, -1.0f), -floorY, wallRest, 0.35f, 0.28f);
        a.world.addPlane(&a.planes.back());
        // Ceiling (normal down: +y - ceilY >= 0  =>  y >= ceilY)
        a.planes.emplace_back(Vector2(0.0f, 1.0f), ceilY, wallRest, 0.2f, 0.15f);
        a.world.addPlane(&a.planes.back());
        // Left wall (normal right: +x - 0.35 >= 0  =>  x >= 0.35)
        a.planes.emplace_back(Vector2(1.0f, 0.0f), 0.35f, wallRest, 0.2f, 0.15f);
        a.world.addPlane(&a.planes.back());
        // Right wall (normal left: -x - (-9.65) >= 0  =>  x <= 9.65)
        a.planes.emplace_back(Vector2(-1.0f, 0.0f), -9.65f, wallRest, 0.2f, 0.15f);
        a.world.addPlane(&a.planes.back());
    }

    void loadPresetDefaults(Preset p)
    {
        activePreset = p;
        if (p == Preset::Gravity)
        {
            paramsA = { 9.81f, 0.72f, 0.35f, 1.5f, 28.0f, true };
            paramsB = { 1.62f, 0.72f, 0.35f, 1.5f, 28.0f, true };
        }
        else if (p == Preset::Restitution)
        {
            paramsA = { 9.81f, 0.20f, 0.30f, 1.5f, 28.0f, true };
            paramsB = { 9.81f, 0.92f, 0.30f, 1.5f, 28.0f, true };
        }
        else if (p == Preset::Friction)
        {
            paramsA = { 9.81f, 0.05f, 0.04f, 1.8f, 28.0f, true };
            paramsB = { 9.81f, 0.05f, 0.78f, 1.8f, 28.0f, true };
        }
        else if (p == Preset::CCD)
        {
            paramsA = { 0.0f, 0.72f, 0.20f, 1.0f, 28.0f, false };
            paramsB = { 0.0f, 0.72f, 0.20f, 1.0f, 28.0f, true };
        }
        else // Custom
        {
            paramsA = { 9.81f, 0.50f, 0.35f, 1.2f, 28.0f, true };
            paramsB = { 3.72f, 0.85f, 0.15f, 3.0f, 28.0f, true };
        }
        rebuildArenas();
    }

    void rebuildArenas()
    {
        arenaA.resetContainers();
        arenaB.resetContainers();
        paused = false;

        MiniArena* arenas[2] = { &arenaA, &arenaB };
        const ArenaParams* ps[2] = { &paramsA, &paramsB };
        arenaA.accent = SDL_Color{ 64, 152, 232, 255 };
        arenaB.accent = SDL_Color{ 52, 206, 138, 255 };

        auto applyMu = [](RigidBody& b, float mu, float dynRatio = 0.8f)
        {
            const float sf = std::max(0.0f, mu);
            b.getMaterial().setDynamicFriction(0.0f);
            b.getMaterial().setStaticFriction(sf);
            b.getMaterial().setDynamicFriction(sf * dynRatio);
        };

        if (activePreset == Preset::Gravity)
        {
            arenaA.title = "Arena A";
            arenaA.subtitle = "g = " + fmt(paramsA.gravity, 2) + " m/s^2";
            arenaB.title = "Arena B";
            arenaB.subtitle = "g = " + fmt(paramsB.gravity, 2) + " m/s^2";
            for (int i = 0; i < 2; ++i)
            {
                arenas[i]->world.setGravity(Vector2(0.0f, ps[i]->gravity));
                setupArenaBounds(*arenas[i], 6.2f, 0.2f, ps[i]->restitution * 0.5f);
                arenas[i]->bodies.emplace_back(ps[i]->mass, Vector2(3.2f, 1.4f), 0.48f, ps[i]->restitution);
                applyMu(arenas[i]->bodies.back(), ps[i]->friction, 0.8f);
                arenas[i]->world.addBody(&arenas[i]->bodies.back());

                arenas[i]->bodies.emplace_back(ps[i]->mass * 0.8f, Vector2(6.6f, 2.0f), OBBCollider(0.42f, 0.42f), 0.25f, ps[i]->restitution * 0.7f);
                applyMu(arenas[i]->bodies.back(), ps[i]->friction, 0.8f);
                arenas[i]->world.addBody(&arenas[i]->bodies.back());
            }
        }
        else if (activePreset == Preset::Restitution)
        {
            arenaA.title = "Arena A";
            arenaA.subtitle = "Bounce e = " + fmt(paramsA.restitution, 2);
            arenaB.title = "Arena B";
            arenaB.subtitle = "Bounce e = " + fmt(paramsB.restitution, 2);
            for (int i = 0; i < 2; ++i)
            {
                arenas[i]->world.setGravity(Vector2(0.0f, ps[i]->gravity));
                setupArenaBounds(*arenas[i], 6.2f, 0.2f, ps[i]->restitution);
                arenas[i]->bodies.emplace_back(ps[i]->mass, Vector2(5.2f, 1.2f), 0.50f, ps[i]->restitution);
                arenas[i]->world.addBody(&arenas[i]->bodies.back());
                arenas[i]->bodies.emplace_back(ps[i]->mass * 0.75f, Vector2(2.8f, 2.2f), 0.36f, ps[i]->restitution);
                arenas[i]->bodies.back().setVelocity(Vector2(2.8f, 0.0f));
                arenas[i]->world.addBody(&arenas[i]->bodies.back());
            }
        }
        else if (activePreset == Preset::Friction)
        {
            arenaA.title = "Arena A";
            arenaA.subtitle = "Friction mu = " + fmt(paramsA.friction, 2);
            arenaB.title = "Arena B";
            arenaB.subtitle = "Friction mu = " + fmt(paramsB.friction, 2);
            for (int i = 0; i < 2; ++i)
            {
                arenas[i]->world.setGravity(Vector2(0.0f, ps[i]->gravity));
                setupArenaBounds(*arenas[i], 6.5f, 0.2f, 0.1f);
                // Tilted static ramp
                arenas[i]->bodies.emplace_back(0.0f, Vector2(4.9f, 4.1f), OBBCollider(3.8f, 0.22f), 0.42f, 0.05f);
                arenas[i]->bodies.back().getMaterial().setDynamicFriction(0.0f);
                arenas[i]->bodies.back().getMaterial().setStaticFriction(ps[i]->friction);
                arenas[i]->bodies.back().getMaterial().setDynamicFriction(ps[i]->friction * 0.85f);
                arenas[i]->world.addBody(&arenas[i]->bodies.back());
                // Sliding block
                arenas[i]->bodies.emplace_back(ps[i]->mass, Vector2(2.3f, 2.52f), OBBCollider(0.45f, 0.34f), 0.42f, 0.05f);
                arenas[i]->bodies.back().getMaterial().setDynamicFriction(0.0f);
                arenas[i]->bodies.back().getMaterial().setStaticFriction(ps[i]->friction);
                arenas[i]->bodies.back().getMaterial().setDynamicFriction(ps[i]->friction * 0.85f);
                arenas[i]->world.addBody(&arenas[i]->bodies.back());
            }
        }
        else if (activePreset == Preset::CCD)
        {
            arenaA.title = paramsA.ccdEnabled ? "Arena A: CCD ON" : "Arena A: CCD OFF";
            arenaA.subtitle = "v0 = " + fmt(paramsA.launchSpeed, 0) + " m/s";
            arenaA.accent = paramsA.ccdEnabled ? SDL_Color{ 48, 212, 134, 255 } : SDL_Color{ 226, 76, 78, 255 };
            arenaB.title = paramsB.ccdEnabled ? "Arena B: CCD ON" : "Arena B: CCD OFF";
            arenaB.subtitle = "v0 = " + fmt(paramsB.launchSpeed, 0) + " m/s";
            arenaB.accent = paramsB.ccdEnabled ? SDL_Color{ 48, 212, 134, 255 } : SDL_Color{ 226, 76, 78, 255 };
            for (int i = 0; i < 2; ++i)
            {
                arenas[i]->world.setGravity(Vector2(0.0f, 0.0f));
                arenas[i]->world.setContinuousCollisionEnabled(ps[i]->ccdEnabled);
                setupArenaBounds(*arenas[i], 6.5f, 0.2f, 0.55f);
                // Thin barrier wall
                arenas[i]->bodies.emplace_back(0.0f, Vector2(6.0f, 3.35f), OBBCollider(0.05f, 2.2f), 0.0f, 0.55f);
                arenas[i]->world.addBody(&arenas[i]->bodies.back());
                // Fast bullet
                arenas[i]->bodies.emplace_back(ps[i]->mass, Vector2(1.4f, 3.35f), 0.24f, ps[i]->restitution);
                arenas[i]->bodies.back().setBullet(ps[i]->ccdEnabled);
                arenas[i]->bodies.back().setLinearDamping(0.0f);
                arenas[i]->bodies.back().setVelocity(Vector2(ps[i]->launchSpeed, 0.0f));
                arenas[i]->world.addBody(&arenas[i]->bodies.back());
            }
        }
        else // Fully personalized Custom Sandbox comparison
        {
            arenaA.title = "Custom A";
            arenaA.subtitle = "g=" + fmt(paramsA.gravity, 1) + " e=" + fmt(paramsA.restitution, 2) + " m=" + fmt(paramsA.mass, 1);
            arenaB.title = "Custom B";
            arenaB.subtitle = "g=" + fmt(paramsB.gravity, 1) + " e=" + fmt(paramsB.restitution, 2) + " m=" + fmt(paramsB.mass, 1);
            for (int i = 0; i < 2; ++i)
            {
                arenas[i]->world.setGravity(Vector2(0.0f, ps[i]->gravity));
                arenas[i]->world.setContinuousCollisionEnabled(ps[i]->ccdEnabled);
                setupArenaBounds(*arenas[i], 6.2f, 0.2f, ps[i]->restitution * 0.6f);
                if (!customSpawnBox)
                {
                    arenas[i]->bodies.emplace_back(ps[i]->mass, Vector2(3.0f, 1.8f), 0.48f, ps[i]->restitution);
                    arenas[i]->bodies.back().setVelocity(Vector2(1.8f, 0.0f));
                    applyMu(arenas[i]->bodies.back(), ps[i]->friction, 0.8f);
                    arenas[i]->world.addBody(&arenas[i]->bodies.back());

                    arenas[i]->bodies.emplace_back(ps[i]->mass, Vector2(6.8f, 2.2f), OBBCollider(0.42f, 0.42f), 0.22f, ps[i]->restitution);
                    applyMu(arenas[i]->bodies.back(), ps[i]->friction, 0.8f);
                    arenas[i]->world.addBody(&arenas[i]->bodies.back());
                }
                else
                {
                    arenas[i]->bodies.emplace_back(0.0f, Vector2(4.9f, 4.3f), OBBCollider(3.4f, 0.20f), 0.36f, ps[i]->restitution * 0.5f);
                    applyMu(arenas[i]->bodies.back(), ps[i]->friction, 0.85f);
                    arenas[i]->world.addBody(&arenas[i]->bodies.back());

                    arenas[i]->bodies.emplace_back(ps[i]->mass, Vector2(2.6f, 2.4f), OBBCollider(0.44f, 0.36f), 0.36f, ps[i]->restitution);
                    applyMu(arenas[i]->bodies.back(), ps[i]->friction, 0.85f);
                    arenas[i]->world.addBody(&arenas[i]->bodies.back());
                }
            }
        }

        arenaA.trails.resize(arenaA.bodies.size());
        arenaB.trails.resize(arenaB.bodies.size());
    }

    static void stepArena(MiniArena& a, float dt)
    {
        a.world.update(dt);
        a.simTime += dt;
        a.bounceCount += static_cast<int>(a.world.getCollisionBeginEvents().size());

        if (a.trails.size() < a.bodies.size()) a.trails.resize(a.bodies.size());
        for (std::size_t i = 0; i < a.bodies.size(); ++i)
        {
            if (!a.bodies[i].isDynamic()) continue;
            const float spd = a.bodies[i].getVelocity().magnitude();
            if (spd > a.peakSpeed) a.peakSpeed = spd;
            auto& tr = a.trails[i];
            if (tr.empty() || (tr.back() - a.bodies[i].getPosition()).magnitude() > 0.14f)
            {
                tr.push_back(a.bodies[i].getPosition());
                if (tr.size() > 38) tr.erase(tr.begin());
            }
        }
    }

    static float computeTotalKE(const MiniArena& a)
    {
        float ke = 0.0f;
        for (const RigidBody& b : a.bodies)
        {
            if (!b.isDynamic()) continue;
            const float v = b.getVelocity().magnitude();
            const float w = b.getAngularVelocity();
            ke += 0.5f * b.getMass() * v * v + 0.5f * b.getMomentOfInertia() * w * w;
        }
        return ke;
    }

    static float computeLeadSpeed(const MiniArena& a)
    {
        float best = 0.0f;
        for (const RigidBody& b : a.bodies)
        {
            if (!b.isDynamic()) continue;
            best = std::max(best, b.getVelocity().magnitude());
        }
        return best;
    }

    static void drawArena(SDL_Renderer* sdl, const TextRenderer& text, const MiniArena& a, const SDL_Rect& vp, bool lightMode)
    {
        SDL_SetRenderDrawColor(sdl, lightMode ? 236 : 16, lightMode ? 242 : 19, lightMode ? 250 : 24, 255);
        SDL_RenderFillRect(sdl, &vp);

        const float scaleX = static_cast<float>(vp.w) / 10.0f;
        const float scaleY = static_cast<float>(vp.h) / 7.0f;
        const float scale = std::min(scaleX, scaleY);
        const float ox = static_cast<float>(vp.x) + (static_cast<float>(vp.w) - 10.0f * scale) * 0.5f;
        const float oy = static_cast<float>(vp.y) + (static_cast<float>(vp.h) - 7.0f * scale) * 0.5f;
        auto toScr = [&](const Vector2& w) -> SDL_Point
        {
            return SDL_Point{
                static_cast<int>(std::round(ox + w.x * scale)),
                static_cast<int>(std::round(oy + w.y * scale))
            };
        };

        SDL_RenderSetClipRect(sdl, &vp);
        SDL_SetRenderDrawColor(sdl, lightMode ? 214 : 30, lightMode ? 223 : 35, lightMode ? 236 : 44, 255);
        for (int gx = 0; gx <= 10; ++gx)
        {
            const SDL_Point p0 = toScr(Vector2(static_cast<float>(gx), 0.0f));
            const SDL_Point p1 = toScr(Vector2(static_cast<float>(gx), 7.0f));
            SDL_RenderDrawLine(sdl, p0.x, p0.y, p1.x, p1.y);
        }
        for (int gy = 0; gy <= 7; ++gy)
        {
            const SDL_Point p0 = toScr(Vector2(0.0f, static_cast<float>(gy)));
            const SDL_Point p1 = toScr(Vector2(10.0f, static_cast<float>(gy)));
            SDL_RenderDrawLine(sdl, p0.x, p0.y, p1.x, p1.y);
        }

        // Arena inner bounds (floor, ceiling, walls)
        const SDL_Point tl = toScr(Vector2(0.35f, a.ceilY));
        const SDL_Point br = toScr(Vector2(9.65f, a.floorY));
        SDL_SetRenderDrawColor(sdl, lightMode ? 120 : 92, lightMode ? 136 : 104, lightMode ? 158 : 122, 255);
        SDL_RenderDrawLine(sdl, tl.x, br.y, br.x, br.y);
        SDL_RenderDrawLine(sdl, tl.x, br.y + 1, br.x, br.y + 1);
        SDL_RenderDrawLine(sdl, tl.x, tl.y, tl.x, br.y);
        SDL_RenderDrawLine(sdl, br.x, tl.y, br.x, br.y);
        SDL_SetRenderDrawColor(sdl, lightMode ? 176 : 58, lightMode ? 188 : 66, lightMode ? 206 : 78, 180);
        SDL_RenderDrawLine(sdl, tl.x, tl.y, br.x, tl.y);

        // Fading motion trails
        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);
        for (const auto& tr : a.trails)
        {
            for (std::size_t ti = 1; ti < tr.size(); ++ti)
            {
                const float alpha = static_cast<float>(ti) / static_cast<float>(tr.size());
                SDL_SetRenderDrawColor(sdl, a.accent.r, a.accent.g, a.accent.b, static_cast<Uint8>(alpha * 175.0f));
                const SDL_Point p0 = toScr(tr[ti - 1]);
                const SDL_Point p1 = toScr(tr[ti]);
                SDL_RenderDrawLine(sdl, p0.x, p0.y, p1.x, p1.y);
            }
        }

        // Bodies
        for (const RigidBody& b : a.bodies)
        {
            const bool isStatic = b.isStatic();
            const SDL_Color fill = isStatic
                ? (lightMode ? SDL_Color{ 140, 152, 170, 255 } : SDL_Color{ 102, 114, 134, 255 })
                : a.accent;
            if (b.getColliderType() == ColliderType::Circle)
            {
                const SDL_Point c = toScr(b.getPosition());
                const int r = std::max(3, static_cast<int>(std::round(b.getCollider().getRadius() * scale)));
                SDL_SetRenderDrawColor(sdl, fill.r, fill.g, fill.b, 235);
                for (int dy = -r; dy <= r; ++dy)
                {
                    const int dx = static_cast<int>(std::sqrt(std::max(0, r * r - dy * dy)));
                    SDL_RenderDrawLine(sdl, c.x - dx, c.y + dy, c.x + dx, c.y + dy);
                }
                SDL_SetRenderDrawColor(sdl, 255, 255, 255, 225);
                const float ang = b.getRotation();
                SDL_RenderDrawLine(sdl, c.x, c.y, c.x + static_cast<int>(std::cos(ang) * r), c.y + static_cast<int>(std::sin(ang) * r));
            }
            else if (b.getColliderType() == ColliderType::OBB)
            {
                const Vector2 he = b.getOBBCollider().getHalfExtents();
                const float c = std::cos(b.getRotation());
                const float s = std::sin(b.getRotation());
                const Vector2 local[4] = {
                    Vector2(-he.x, -he.y), Vector2(he.x, -he.y),
                    Vector2(he.x, he.y), Vector2(-he.x, he.y)
                };
                SDL_Vertex verts[4]{};
                for (int vi = 0; vi < 4; ++vi)
                {
                    const Vector2 wp = b.getPosition() + Vector2(local[vi].x * c - local[vi].y * s, local[vi].x * s + local[vi].y * c);
                    const SDL_Point sp = toScr(wp);
                    verts[vi].position.x = static_cast<float>(sp.x);
                    verts[vi].position.y = static_cast<float>(sp.y);
                    verts[vi].color = fill;
                }
                const int idx[6] = { 0, 1, 2, 0, 2, 3 };
                SDL_RenderGeometry(sdl, nullptr, verts, 4, idx, 6);
                SDL_SetRenderDrawColor(sdl, 255, 255, 255, 200);
                for (int ei = 0; ei < 4; ++ei)
                {
                    const int ni = (ei + 1) % 4;
                    SDL_RenderDrawLine(sdl, static_cast<int>(verts[ei].position.x), static_cast<int>(verts[ei].position.y), static_cast<int>(verts[ni].position.x), static_cast<int>(verts[ni].position.y));
                }
            }
        }
        SDL_RenderSetClipRect(sdl, nullptr);

        // Border & Arena badge
        SDL_SetRenderDrawColor(sdl, a.accent.r, a.accent.g, a.accent.b, 220);
        SDL_RenderDrawRect(sdl, &vp);
        const SDL_Rect badge{ vp.x + 8, vp.y + 8, 178, 34 };
        SDL_SetRenderDrawColor(sdl, lightMode ? 248 : 22, lightMode ? 250 : 26, lightMode ? 254 : 34, 228);
        SDL_RenderFillRect(sdl, &badge);
        SDL_SetRenderDrawColor(sdl, a.accent.r, a.accent.g, a.accent.b, 220);
        SDL_RenderDrawRect(sdl, &badge);
        text.drawText(badge.x + 8, badge.y + 3, a.title, a.accent, TextStyle::Small);
        text.drawText(badge.x + 8, badge.y + 18, a.subtitle, lightMode ? SDL_Color{ 58, 72, 94, 255 } : SDL_Color{ 182, 194, 212, 255 }, TextStyle::Small);
    }

public:
    ABCompareLab() { loadPresetDefaults(Preset::Gravity); }

    bool isOpen() const { return open; }
    void setOpen(bool v)
    {
        open = v;
        if (open)
        {
            rebuildArenas();
        }
    }
    void toggle() { setOpen(!open); }

    void update(float deltaTime)
    {
        if (!open || paused) return;
        const float scaledDt = deltaTime * (slowMo ? 0.25f : 1.0f);
        constexpr float kFixedDt = 1.0f / 60.0f;
        arenaA.accum += scaledDt;
        arenaB.accum += scaledDt;
        int steps = 0;
        while (arenaA.accum >= kFixedDt && arenaB.accum >= kFixedDt && steps < 4)
        {
            stepArena(arenaA, kFixedDt);
            stepArena(arenaB, kFixedDt);
            arenaA.accum -= kFixedDt;
            arenaB.accum -= kFixedDt;
            ++steps;
        }
    }

    bool handleEscape()
    {
        if (!open) return false;
        open = false;
        return true;
    }

    void render(
        SDL_Renderer* sdl,
        const TextRenderer& text,
        int winW,
        int winH,
        int mouseX,
        int mouseY,
        bool mouseJustPressed,
        bool lightMode,
        SDL_Color accent
    )
    {
        modalRect = SDL_Rect{ 0, 0, 0, 0 };
        if (!open) return;

        auto pill = [&](const SDL_Rect& r, const char* lbl, bool active, SDL_Color fill) -> bool
        {
            const bool hov = inside(r, mouseX, mouseY);
            if (active) SDL_SetRenderDrawColor(sdl, fill.r, fill.g, fill.b, 245);
            else if (hov) SDL_SetRenderDrawColor(sdl, lightMode ? 214 : 52, lightMode ? 224 : 58, lightMode ? 238 : 68, 255);
            else SDL_SetRenderDrawColor(sdl, lightMode ? 230 : 38, lightMode ? 236 : 42, lightMode ? 245 : 50, 255);
            SDL_RenderFillRect(sdl, &r);
            SDL_SetRenderDrawColor(sdl, active ? 255 : (lightMode ? 174 : 68), active ? 255 : (lightMode ? 186 : 74), active ? 255 : (lightMode ? 204 : 86), 210);
            SDL_RenderDrawRect(sdl, &r);
            const int tw = text.measureWidth(lbl, TextStyle::Small);
            const int th = text.getLineHeight(TextStyle::Small);
            text.drawText(r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2, lbl, active ? SDL_Color{ 255, 255, 255, 255 } : (lightMode ? SDL_Color{ 28, 40, 56, 255 } : SDL_Color{ 222, 228, 238, 255 }), TextStyle::Small);
            return hov && mouseJustPressed;
        };

        auto stepper = [&](int x, int y, const char* tag, float& val, float step, float lo, float hi, int prec, SDL_Color col) -> bool
        {
            text.drawText(x, y + 3, tag, lightMode ? SDL_Color{ 52, 64, 82, 255 } : SDL_Color{ 170, 182, 200, 255 }, TextStyle::Small);
            const int tx = x + text.measureWidth(tag, TextStyle::Small) + 4;
            bool changed = false;
            if (pill(SDL_Rect{ tx, y, 18, 19 }, "-", false, col)) { val = std::max(lo, val - step); changed = true; }
            const std::string vs = fmt(val, prec);
            const int vw = text.measureWidth(vs, TextStyle::Mono);
            text.drawText(tx + 22 + (36 - vw) / 2, y + 3, vs, col, TextStyle::Mono);
            if (pill(SDL_Rect{ tx + 60, y, 18, 19 }, "+", false, col)) { val = std::min(hi, val + step); changed = true; }
            return changed;
        };

        const int modalW = std::min(980, winW - 32);
        const int modalH = std::min(620, winH - 36);
        const int mx = (winW - modalW) / 2;
        const int my = (winH - modalH) / 2;
        modalRect = SDL_Rect{ mx, my, modalW, modalH };

        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);
        const SDL_Rect backdrop{ 0, 0, winW, winH };
        SDL_SetRenderDrawColor(sdl, lightMode ? 24 : 6, lightMode ? 32 : 8, lightMode ? 48 : 12, lightMode ? 96 : 162);
        SDL_RenderFillRect(sdl, &backdrop);

        SDL_SetRenderDrawColor(sdl, lightMode ? 246 : 26, lightMode ? 248 : 28, lightMode ? 252 : 34, 255);
        SDL_RenderFillRect(sdl, &modalRect);
        SDL_SetRenderDrawColor(sdl, accent.r, accent.g, accent.b, 255);
        SDL_RenderDrawRect(sdl, &modalRect);

        // Header
        const SDL_Rect hdr{ mx + 1, my + 1, modalW - 2, 38 };
        SDL_SetRenderDrawColor(sdl, lightMode ? 226 : 18, lightMode ? 233 : 20, lightMode ? 244 : 25, 255);
        SDL_RenderFillRect(sdl, &hdr);
        text.drawText(mx + 14, my + 11, "Split-Screen A/B Comparison Lab  (Customizable)", lightMode ? SDL_Color{ 20, 30, 46, 255 } : SDL_Color{ 238, 242, 248, 255 }, TextStyle::Header);

        int rx = mx + modalW - 10;
        rx -= 76;
        if (pill(SDL_Rect{ rx, my + 8, 76, 24 }, "Close (Esc)", false, SDL_Color{ 192, 68, 68, 255 })) { open = false; return; }
        rx -= 6; rx -= 56;
        if (pill(SDL_Rect{ rx, my + 8, 56, 24 }, "Restart", false, accent)) { rebuildArenas(); }
        rx -= 6; rx -= 48;
        if (pill(SDL_Rect{ rx, my + 8, 48, 24 }, slowMo ? "0.25x" : "1.0x", slowMo, SDL_Color{ 217, 130, 43, 255 })) { slowMo = !slowMo; }
        rx -= 6; rx -= 46;
        if (pill(SDL_Rect{ rx, my + 8, 46, 24 }, "Step", false, accent)) { paused = true; stepArena(arenaA, 1.0f / 60.0f); stepArena(arenaB, 1.0f / 60.0f); }
        rx -= 6; rx -= 54;
        if (pill(SDL_Rect{ rx, my + 8, 54, 24 }, paused ? "Play" : "Pause", true, paused ? SDL_Color{ 48, 174, 120, 255 } : SDL_Color{ 217, 130, 43, 255 })) { paused = !paused; }

        // Preset strip
        const int barY = my + 40;
        const char* pLabels[5] = { "Gravity", "Restitution", "Friction", "CCD", "Custom" };
        int px = mx + 12;
        for (int i = 0; i < 5; ++i)
        {
            const int pw = text.measureWidth(pLabels[i], TextStyle::Small) + 22;
            if (pill(SDL_Rect{ px, barY + 6, pw, 22 }, pLabels[i], static_cast<int>(activePreset) == i, accent))
            {
                loadPresetDefaults(static_cast<Preset>(i));
            }
            px += pw + 6;
        }
        if (activePreset == Preset::Custom)
        {
            if (pill(SDL_Rect{ px + 10, barY + 6, 108, 22 }, customSpawnBox ? "Scene: Ramp" : "Scene: Drop", customSpawnBox, SDL_Color{ 132, 94, 212, 255 }))
            {
                customSpawnBox = !customSpawnBox;
                rebuildArenas();
            }
        }
        else if (activePreset == Preset::Gravity)
        {
            // Handy planet quick-buttons for Arena B!
            struct Planet { const char* name; float g; };
            const Planet planets[4] = { { "B:Moon", 1.62f }, { "B:Mars", 3.72f }, { "B:Jup", 24.79f }, { "B:0G", 0.0f } };
            int qx = px + 12;
            for (const Planet& pl : planets)
            {
                if (pill(SDL_Rect{ qx, barY + 6, 56, 22 }, pl.name, std::fabs(paramsB.gravity - pl.g) < 0.05f, SDL_Color{ 52, 206, 138, 255 }))
                {
                    paramsB.gravity = pl.g;
                    rebuildArenas();
                }
                qx += 60;
            }
        }

        // Side-by-side arenas
        const int topY = barY + 36;
        const int ctrlH = (activePreset == Preset::Custom) ? 52 : 28;
        const int teleH = 48;
        const int vpH = std::max(150, modalH - (topY - my) - ctrlH - teleH - 16);
        const int gap = 12;
        const int vpW = (modalW - 24 - gap) / 2;
        const SDL_Rect vpA{ mx + 12, topY, vpW, vpH };
        const SDL_Rect vpB{ mx + 12 + vpW + gap, topY, vpW, vpH };

        drawArena(sdl, text, arenaA, vpA, lightMode);
        drawArena(sdl, text, arenaB, vpB, lightMode);

        // Personalized per-arena parameter controls directly under each arena
        const int cy = topY + vpH + 6;
        auto drawArenaCtrls = [&](const SDL_Rect& vp, ArenaParams& p, SDL_Color col, bool isA)
        {
            bool ch = false;
            const int x0 = vp.x + 6;
            if (activePreset == Preset::Gravity)
            {
                ch |= stepper(x0, cy, "g:", p.gravity, 1.0f, -20.0f, 35.0f, 2, col);
                ch |= stepper(x0 + 116, cy, "e:", p.restitution, 0.1f, 0.0f, 1.0f, 2, col);
            }
            else if (activePreset == Preset::Restitution)
            {
                ch |= stepper(x0, cy, "e:", p.restitution, 0.05f, 0.0f, 1.0f, 2, col);
                ch |= stepper(x0 + 116, cy, "g:", p.gravity, 1.0f, 0.0f, 25.0f, 1, col);
            }
            else if (activePreset == Preset::Friction)
            {
                ch |= stepper(x0, cy, "mu:", p.friction, 0.05f, 0.0f, 1.5f, 2, col);
                ch |= stepper(x0 + 126, cy, "m:", p.mass, 0.5f, 0.5f, 10.0f, 1, col);
            }
            else if (activePreset == Preset::CCD)
            {
                if (pill(SDL_Rect{ x0, cy, 74, 19 }, p.ccdEnabled ? "CCD: ON" : "CCD: OFF", p.ccdEnabled, col))
                {
                    p.ccdEnabled = !p.ccdEnabled;
                    ch = true;
                }
                ch |= stepper(x0 + 84, cy, "v0:", p.launchSpeed, 4.0f, 6.0f, 80.0f, 0, col);
            }
            else // Custom: tweak ALL 4!
            {
                ch |= stepper(x0, cy, "g:", p.gravity, 1.0f, -20.0f, 35.0f, 1, col);
                ch |= stepper(x0 + 108, cy, "e:", p.restitution, 0.1f, 0.0f, 1.0f, 2, col);
                ch |= stepper(x0, cy + 23, "mu:", p.friction, 0.1f, 0.0f, 1.5f, 2, col);
                ch |= stepper(x0 + 116, cy + 23, "m:", p.mass, 0.5f, 0.5f, 12.0f, 1, col);
            }
            (void)isA;
            if (ch) rebuildArenas();
        };
        drawArenaCtrls(vpA, paramsA, arenaA.accent, true);
        drawArenaCtrls(vpB, paramsB, arenaB.accent, false);

        // Live comparative telemetry bar
        const int ty = cy + ctrlH + 2;
        const float spdA = computeLeadSpeed(arenaA), spdB = computeLeadSpeed(arenaB);
        const float keA = computeTotalKE(arenaA), keB = computeTotalKE(arenaB);
        auto drawStats = [&](const SDL_Rect& box, const MiniArena& a, float spd, float ke)
        {
            SDL_SetRenderDrawColor(sdl, lightMode ? 232 : 20, lightMode ? 238 : 23, lightMode ? 246 : 29, 255);
            SDL_RenderFillRect(sdl, &box);
            SDL_SetRenderDrawColor(sdl, a.accent.r, a.accent.g, a.accent.b, 200);
            SDL_RenderDrawRect(sdl, &box);
            const std::string line = "v=" + fmt(spd, 2) + " m/s   Peak=" + fmt(a.peakSpeed, 2) + "   KE=" + fmt(ke, 1) + " J   Hits=" + std::to_string(a.bounceCount);
            text.drawText(box.x + 10, box.y + 6, line, lightMode ? SDL_Color{ 28, 40, 56, 255 } : SDL_Color{ 226, 232, 242, 255 }, TextStyle::Mono);
            const std::string delta = "t=" + fmt(a.simTime, 2) + "s  |  delta v=" + fmt(spdB - spdA, 2) + "  delta KE=" + fmt(keB - keA, 1) + " J  delta Hits=" + std::to_string(arenaB.bounceCount - arenaA.bounceCount);
            text.drawText(box.x + 10, box.y + 24, delta, lightMode ? SDL_Color{ 76, 90, 110, 255 } : SDL_Color{ 148, 160, 178, 255 }, TextStyle::Small);
        };
        drawStats(SDL_Rect{ vpA.x, ty, vpA.w, teleH - 4 }, arenaA, spdA, keA);
        drawStats(SDL_Rect{ vpB.x, ty, vpB.w, teleH - 4 }, arenaB, spdB, keB);

        if (mouseJustPressed && !inside(modalRect, mouseX, mouseY))
        {
            open = false;
        }
    }
};

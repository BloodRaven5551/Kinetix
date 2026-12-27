#pragma once

#include <SDL2/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "Math/Vector2.h"
#include "Physics/PhysicsWorld.h"
#include "Physics/RigidBody.h"
#include "Renderer/Renderer.h"
#include "Renderer/TextRenderer.h"

struct ExperimentPin
{
    const RigidBody* body = nullptr;
    std::string label;
    Vector2 prevVelocity;
    float lastSpeed = 0.0f;
    float lastAccel = 0.0f;
    float lastKE = 0.0f;
    float lastTempC = 20.0f;
    float lastCharge = 0.0f;
    float lastAltitude = 0.0f;
    float peakSpeed = 0.0f;
    float peakAccel = 0.0f;
    float peakKE = 0.0f;
    float peakTempC = 20.0f;
    float peakAltitude = 0.0f;
    Vector2 peakSpeedWorld;
    bool hasSample = false;
    Vector2 offsetPx = Vector2(54.0f, -86.0f);

    // Cached screen rects from last render pass for crisp hit-testing
    SDL_Rect lastCardRect{ 0, 0, 0, 0 };
    SDL_Rect lastHeaderRect{ 0, 0, 0, 0 };
    SDL_Rect lastResetRect{ 0, 0, 0, 0 };
    SDL_Rect lastCloseRect{ 0, 0, 0, 0 };
};

/**
 * @brief Interactive on-canvas telemetry callout pins attached to moving rigid bodies.
 *        Displays live + peak v, a, KE, T, q, and altitude with draggable cards and
 *        peak-speed world markers. Zero physics-core coupling.
 */
class ExperimentPins
{
private:
    std::vector<ExperimentPin> pins;
    const RigidBody* draggingBody = nullptr;
    Vector2 dragGrabDeltaPx;
    int nextLabelId = 1;

    static bool isInside(const SDL_Rect& r, int mx, int my)
    {
        return r.w > 0 && r.h > 0 && mx >= r.x && mx < r.x + r.w && my >= r.y && my < r.y + r.h;
    }

    static std::string fmt(float v, int decimals = 1)
    {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.*f", decimals, static_cast<double>(v));
        return std::string(buf);
    }

    static float computeAltitude(const RigidBody& body, const PhysicsWorld& world)
    {
        const Vector2 pos = body.getPosition();
        float bestAlt = 12.0f - pos.y;
        const auto& wells = world.getGravityWells();
        if (!wells.empty())
        {
            float nearestDist = 1e9f;
            bool foundWell = false;
            for (const PhysicsWorld::GravityWell* gw : wells)
            {
                if (gw == nullptr || !gw->enabled || gw->body == &body)
                {
                    continue;
                }
                const float d = (pos - gw->effectiveCenter()).magnitude() - gw->minRadius;
                if (d < nearestDist)
                {
                    nearestDist = d;
                    foundWell = true;
                }
            }
            if (foundWell)
            {
                bestAlt = std::max(0.0f, nearestDist);
            }
        }
        return bestAlt;
    }

    static std::string makeAutoLabel(const RigidBody& body, int id)
    {
        const char* kind = "Body";
        switch (body.getColliderType())
        {
        case ColliderType::Circle: kind = "Ball"; break;
        case ColliderType::OBB:
        case ColliderType::AABB: kind = "Box"; break;
        case ColliderType::Polygon: kind = "Poly"; break;
        case ColliderType::Capsule: kind = "Cap"; break;
        case ColliderType::Compound: kind = "Comp"; break;
        case ColliderType::Chain: kind = "Chain"; break;
        default: break;
        }
        return std::string(kind) + " #" + std::to_string(id);
    }

    void samplePin(ExperimentPin& pin, const PhysicsWorld& world, float dt)
    {
        if (pin.body == nullptr)
        {
            return;
        }
        const RigidBody& b = *pin.body;
        const Vector2 vel = b.getVelocity();
        const float spd = vel.magnitude();
        float acc = 0.0f;
        if (pin.hasSample && dt > 1e-4f)
        {
            acc = (vel - pin.prevVelocity).magnitude() / dt;
        }
        const float mass = b.isDynamic() ? b.getMass() : 0.0f;
        const float w = b.getAngularVelocity();
        const float ke = 0.5f * mass * vel.squaredMagnitude() + 0.5f * (b.isDynamic() ? b.getMomentOfInertia() : 0.0f) * w * w;
        const float tempC = b.getTemperature();
        const float charge = b.getElectricCharge();
        const float alt = computeAltitude(b, world);

        pin.prevVelocity = vel;
        pin.lastSpeed = spd;
        pin.lastAccel = acc;
        pin.lastKE = ke;
        pin.lastTempC = tempC;
        pin.lastCharge = charge;
        pin.lastAltitude = alt;

        if (!pin.hasSample)
        {
            pin.peakSpeed = spd;
            pin.peakAccel = acc;
            pin.peakKE = ke;
            pin.peakTempC = tempC;
            pin.peakAltitude = alt;
            pin.peakSpeedWorld = b.getPosition();
            pin.hasSample = true;
        }
        else
        {
            if (spd >= pin.peakSpeed)
            {
                pin.peakSpeed = spd;
                pin.peakSpeedWorld = b.getPosition();
            }
            pin.peakAccel = std::max(pin.peakAccel, acc);
            pin.peakKE = std::max(pin.peakKE, ke);
            pin.peakTempC = std::max(pin.peakTempC, tempC);
            pin.peakAltitude = std::max(pin.peakAltitude, alt);
        }
    }

public:
    bool isPinned(const RigidBody* body) const
    {
        if (body == nullptr) return false;
        return std::any_of(pins.begin(), pins.end(), [&](const ExperimentPin& p) { return p.body == body; });
    }

    std::size_t count() const { return pins.size(); }
    bool isDragging() const { return draggingBody != nullptr; }

    // Returns true if newly pinned, false if unpinned
    bool togglePin(const RigidBody* body, const PhysicsWorld& world)
    {
        if (body == nullptr) return false;
        for (auto it = pins.begin(); it != pins.end(); ++it)
        {
            if (it->body == body)
            {
                if (draggingBody == body) draggingBody = nullptr;
                pins.erase(it);
                return false;
            }
        }
        ExperimentPin pin;
        pin.body = body;
        pin.label = makeAutoLabel(*body, nextLabelId++);
        const std::size_t idx = pins.size();
        const float angle = -0.85f + static_cast<float>(idx % 6) * 0.55f;
        const float dist = 96.0f + static_cast<float>((idx / 6) % 2) * 38.0f;
        pin.offsetPx = Vector2(std::cos(angle) * dist, std::sin(angle) * dist - 22.0f);
        samplePin(pin, world, 0.0f);
        pins.push_back(std::move(pin));
        return true;
    }

    void resetPeaks(const RigidBody* body = nullptr)
    {
        for (ExperimentPin& pin : pins)
        {
            if (body != nullptr && pin.body != body) continue;
            pin.peakSpeed = pin.lastSpeed;
            pin.peakAccel = pin.lastAccel;
            pin.peakKE = pin.lastKE;
            pin.peakTempC = pin.lastTempC;
            pin.peakAltitude = pin.lastAltitude;
            if (pin.body != nullptr) pin.peakSpeedWorld = pin.body->getPosition();
        }
    }

    void clear()
    {
        pins.clear();
        draggingBody = nullptr;
    }

    void pruneIf(const std::function<bool(const RigidBody*)>& shouldRemove)
    {
        std::erase_if(pins, [&](const ExperimentPin& p)
        {
            if (p.body == nullptr || shouldRemove(p.body))
            {
                if (draggingBody == p.body) draggingBody = nullptr;
                return true;
            }
            return false;
        });
    }

    void update(float dt, const PhysicsWorld& world)
    {
        for (ExperimentPin& pin : pins)
        {
            samplePin(pin, world, dt);
        }
    }

    void refreshLive(const PhysicsWorld& world)
    {
        for (ExperimentPin& pin : pins)
        {
            if (pin.body == nullptr) continue;
            const RigidBody& b = *pin.body;
            pin.lastSpeed = b.getVelocity().magnitude();
            const float mass = b.isDynamic() ? b.getMass() : 0.0f;
            const float w = b.getAngularVelocity();
            pin.lastKE = 0.5f * mass * b.getVelocity().squaredMagnitude() +
                         0.5f * (b.isDynamic() ? b.getMomentOfInertia() : 0.0f) * w * w;
            pin.lastTempC = b.getTemperature();
            pin.lastCharge = b.getElectricCharge();
            pin.lastAltitude = computeAltitude(b, world);
        }
    }

    bool isPointerOverPin(int mx, int my) const
    {
        for (const ExperimentPin& pin : pins)
        {
            if (isInside(pin.lastCardRect, mx, my))
            {
                return true;
            }
        }
        return false;
    }

    bool handleMouseDown(int mx, int my, bool visible)
    {
        if (!visible) return false;
        for (auto it = pins.rbegin(); it != pins.rend(); ++it)
        {
            if (isInside(it->lastCloseRect, mx, my))
            {
                if (draggingBody == it->body) draggingBody = nullptr;
                pins.erase(std::next(it).base());
                return true;
            }
            if (isInside(it->lastResetRect, mx, my))
            {
                resetPeaks(it->body);
                return true;
            }
            if (isInside(it->lastHeaderRect, mx, my))
            {
                draggingBody = it->body;
                dragGrabDeltaPx = Vector2(
                    static_cast<float>(it->lastCardRect.x - mx),
                    static_cast<float>(it->lastCardRect.y - my)
                );
                return true;
            }
            if (isInside(it->lastCardRect, mx, my))
            {
                return true; // consume click so canvas doesn't grab/spawn underneath card
            }
        }
        return false;
    }

    void handleMouseMove(int mx, int my, const Renderer& renderer)
    {
        if (draggingBody == nullptr) return;
        for (ExperimentPin& pin : pins)
        {
            if (pin.body == draggingBody)
            {
                const Vector2 anchor = renderer.worldToScreen(pin.body->getPosition());
                pin.offsetPx = Vector2(
                    static_cast<float>(mx) + dragGrabDeltaPx.x - anchor.x,
                    static_cast<float>(my) + dragGrabDeltaPx.y - anchor.y
                );
                break;
            }
        }
    }

    void handleMouseUp()
    {
        draggingBody = nullptr;
    }

    void render(
        SDL_Renderer* sdl,
        const Renderer& renderer,
        const TextRenderer& text,
        const SDL_Rect& canvasRect,
        bool lightMode,
        SDL_Color accent,
        bool visible
    )
    {
        if (sdl == nullptr || pins.empty() || !visible)
        {
            for (ExperimentPin& pin : pins)
            {
                pin.lastCardRect = SDL_Rect{ 0, 0, 0, 0 };
                pin.lastHeaderRect = SDL_Rect{ 0, 0, 0, 0 };
                pin.lastResetRect = SDL_Rect{ 0, 0, 0, 0 };
                pin.lastCloseRect = SDL_Rect{ 0, 0, 0, 0 };
            }
            return;
        }

        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);
        SDL_RenderSetClipRect(sdl, &canvasRect);

        constexpr int kCardW = 166;
        constexpr int kHeaderH = 20;
        constexpr int kRowH = 14;
        const int kCardH = kHeaderH + 6 * kRowH + 8;

        for (ExperimentPin& pin : pins)
        {
            if (pin.body == nullptr) continue;

            const Vector2 anchor = renderer.worldToScreen(pin.body->getPosition());
            int cardX = static_cast<int>(std::lround(anchor.x + pin.offsetPx.x));
            int cardY = static_cast<int>(std::lround(anchor.y + pin.offsetPx.y));
            cardX = std::clamp(cardX, canvasRect.x + 6, std::max(canvasRect.x + 6, canvasRect.x + canvasRect.w - kCardW - 6));
            cardY = std::clamp(cardY, canvasRect.y + 6, std::max(canvasRect.y + 6, canvasRect.y + canvasRect.h - kCardH - 6));

            // Peak-speed world diamond marker
            if (pin.peakSpeed > 1.0f)
            {
                const Vector2 pkScr = renderer.worldToScreen(pin.peakSpeedWorld);
                const int px = static_cast<int>(pkScr.x);
                const int py = static_cast<int>(pkScr.y);
                constexpr int kD = 5;
                SDL_SetRenderDrawColor(sdl, 248, 188, 56, 210);
                SDL_RenderDrawLine(sdl, px, py - kD, px + kD, py);
                SDL_RenderDrawLine(sdl, px + kD, py, px, py + kD);
                SDL_RenderDrawLine(sdl, px, py + kD, px - kD, py);
                SDL_RenderDrawLine(sdl, px - kD, py, px, py - kD);
                text.drawText(px + 7, py - 6, "pk " + fmt(pin.peakSpeed, 1), lightMode ? SDL_Color{ 168, 108, 12, 230 } : SDL_Color{ 252, 206, 98, 225 }, TextStyle::Small);
            }

            // Leader line from body anchor to nearest card edge midpoint
            const int attachX = (anchor.x < cardX) ? cardX : ((anchor.x > cardX + kCardW) ? (cardX + kCardW) : (cardX + kCardW / 2));
            const int attachY = cardY + kHeaderH / 2;
            SDL_SetRenderDrawColor(sdl, accent.r, accent.g, accent.b, 205);
            SDL_RenderDrawLine(sdl, static_cast<int>(anchor.x), static_cast<int>(anchor.y), attachX, attachY);

            // Glowing anchor pip on body center
            const SDL_Rect pipOuter{ static_cast<int>(anchor.x) - 4, static_cast<int>(anchor.y) - 4, 9, 9 };
            const SDL_Rect pipInner{ static_cast<int>(anchor.x) - 2, static_cast<int>(anchor.y) - 2, 5, 5 };
            SDL_SetRenderDrawColor(sdl, accent.r, accent.g, accent.b, 235);
            SDL_RenderFillRect(sdl, &pipOuter);
            SDL_SetRenderDrawColor(sdl, 250, 252, 255, 255);
            SDL_RenderFillRect(sdl, &pipInner);

            // Callout card background & border
            const SDL_Rect card{ cardX, cardY, kCardW, kCardH };
            const SDL_Rect header{ cardX, cardY, kCardW, kHeaderH };
            const SDL_Rect resetBtn{ cardX + kCardW - 36, cardY + 3, 15, 14 };
            const SDL_Rect closeBtn{ cardX + kCardW - 18, cardY + 3, 15, 14 };
            pin.lastCardRect = card;
            pin.lastHeaderRect = header;
            pin.lastResetRect = resetBtn;
            pin.lastCloseRect = closeBtn;

            if (lightMode) SDL_SetRenderDrawColor(sdl, 248, 250, 254, 236);
            else SDL_SetRenderDrawColor(sdl, 22, 26, 34, 232);
            SDL_RenderFillRect(sdl, &card);

            SDL_SetRenderDrawColor(sdl, accent.r, accent.g, accent.b, 235);
            SDL_RenderFillRect(sdl, &header);

            SDL_SetRenderDrawColor(sdl, lightMode ? 152 : 76, lightMode ? 168 : 88, lightMode ? 192 : 108, 245);
            SDL_RenderDrawRect(sdl, &card);

            text.drawText(cardX + 6, cardY + 3, pin.label, SDL_Color{ 252, 253, 255, 255 }, TextStyle::Small);

            // Header micro-buttons: R (reset peaks) & x (unpin)
            SDL_SetRenderDrawColor(sdl, 255, 255, 255, 42);
            SDL_RenderFillRect(sdl, &resetBtn);
            SDL_RenderFillRect(sdl, &closeBtn);
            text.drawText(resetBtn.x + 4, resetBtn.y + 1, "R", SDL_Color{ 255, 255, 255, 245 }, TextStyle::Small);
            text.drawText(closeBtn.x + 4, closeBtn.y + 1, "x", SDL_Color{ 255, 255, 255, 245 }, TextStyle::Small);

            // Live + peak rows
            const SDL_Color keyCol = lightMode ? SDL_Color{ 72, 86, 108, 255 } : SDL_Color{ 152, 166, 186, 255 };
            const SDL_Color valCol = lightMode ? SDL_Color{ 18, 26, 38, 255 } : SDL_Color{ 232, 238, 248, 255 };
            const SDL_Color pkCol = lightMode ? SDL_Color{ 168, 108, 12, 255 } : SDL_Color{ 246, 198, 86, 255 };

            int ry = cardY + kHeaderH + 4;
            auto drawRow = [&](const char* key, const std::string& val, const std::string& pk, SDL_Color vCol)
            {
                text.drawText(cardX + 6, ry, key, keyCol, TextStyle::Small);
                text.drawText(cardX + 26, ry, val, vCol, TextStyle::Small);
                if (!pk.empty())
                {
                    const int pw = text.measureWidth(pk, TextStyle::Small);
                    text.drawText(cardX + kCardW - pw - 6, ry, pk, pkCol, TextStyle::Small);
                }
                ry += kRowH;
            };

            const SDL_Color tempCol = (pin.lastTempC > 80.0f)
                ? SDL_Color{ 248, 108, 62, 255 }
                : valCol;
            const SDL_Color qCol = (std::fabs(pin.lastCharge) > 0.01f)
                ? (pin.lastCharge > 0.0f ? SDL_Color{ 246, 118, 148, 255 } : SDL_Color{ 64, 212, 248, 255 })
                : valCol;

            drawRow("v", fmt(pin.lastSpeed, 1) + " m/s", "pk " + fmt(pin.peakSpeed, 1), valCol);
            drawRow("a", fmt(pin.lastAccel, 1) + " m/s2", "pk " + fmt(pin.peakAccel, 1), valCol);
            drawRow("KE", fmt(pin.lastKE, 1) + " J", "pk " + fmt(pin.peakKE, 1), valCol);
            drawRow("T", fmt(pin.lastTempC, 0) + " C", "pk " + fmt(pin.peakTempC, 0), tempCol);
            drawRow("q", (pin.lastCharge >= 0.0f ? "+" : "") + fmt(pin.lastCharge, 1) + " C", "", qCol);
            drawRow("h", fmt(pin.lastAltitude, 1) + " m", "pk " + fmt(pin.peakAltitude, 1), valCol);
        }

        SDL_RenderSetClipRect(sdl, nullptr);
    }
};

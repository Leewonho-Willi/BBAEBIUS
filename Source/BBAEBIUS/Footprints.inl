#pragma once
#include "ArenaSurface.h"
#include "Caliga.h"

// Cosmetic only. The two fighters share the same sand and leave marks on
// the same half-stride boundaries as Game::walk, even at low frame rates.
struct FArenaFootprints {
    Sand::Mesh Marks;

    bool Update(const Sand::Game& Game, bool Title) {
        const float Dt = Sand::cap(Game.time - LastTime, 0.f, .1f);
        LastTime = Game.time;
        if (Title || !Game.field) {
            if (!Active) return false;
            Active = false;
            return Clear();
        }

        bool Changed = false;
        if (!Active || Level != Game.level || Game.roundTime < RoundTime ||
            Game.a.step < Previous[0].Step || Game.b.step < Previous[1].Step) {
            if (Active) Changed = Clear();
            Level = Game.level;
            Active = true;
            Previous[0] = {Game.a.p, 0.f, Game.a.mounted};
            Previous[1] = {Game.b.p, 0.f, Game.b.mounted};
        }
        RoundTime = Game.roundTime;
        if (Dt <= 0 || Game.phase != Sand::Fight) return Changed;

        // Round time stops inside the west gate. Simulation time still
        // advances while the player walks out and freezes when paused.
        Surface.advance(Dt, Game.climate.rain, Game.climate.snow);
        Clock += Dt;
        Changed |= Contact(Game.a, Previous[0]);
        Changed |= Contact(Game.b, Previous[1]);
        if (Changed || (Visible && Clock >= Repaint)) {
            Rebuild();
            return true;
        }
        return false;
    }

private:
    static constexpr int Capacity = 32;
    struct FStride { Sand::V Position; float Step; bool Mounted; };
    struct FPrint {
        Sand::V Position, Forward;
        float Born, Side;
        bool Hoof;
    };
    FStride Previous[2]{};
    FPrint Trail[Capacity]{};
    Sand::ArenaSurface Surface;
    int Level = 0, Next = 0;
    float LastTime = 0, RoundTime = 0, Clock = 0, Repaint = 0;
    bool Active = false, Visible = false;

    bool Clear() {
        Surface = Sand::ArenaSurface{};
        for (auto& P : Trail) P = {};
        Next = 0;
        Clock = Repaint = 0;
        if (!Visible) return false;
        Rebuild();
        return true;
    }

    bool Contact(const Sand::Fighter& Fighter, FStride& Before) {
        using namespace Sand;
        const auto Start = Before;
        Before = {Fighter.p, Fighter.step, Fighter.mounted};
        if (Fighter.hp <= 0 || Fighter.prone() || Fighter.knock ||
            Start.Mounted != Fighter.mounted || Fighter.step <= Start.Step) return false;
        const int Last = int(Fighter.step * 2 / Tau);
        const int First = int(Start.Step * 2 / Tau) + 1;
        bool Added = false;
        for (int I = First; I <= Last; ++I) {
            const float T = cap((I * (.5f * Tau) - Start.Step) / (Fighter.step - Start.Step));
            const float Side = Fighter.legLost || (I & 1) ? 1.f : -1.f;
            const V Axis = Fighter.face;
            const bool Hoof = Fighter.mounted;
            V P = mix(Start.Position, Fighter.p, T) + Axis.right() * (Side * (Hoof ? .19f : .115f));
            if (Hoof) P = P + Axis * ((I & 2) ? .67f : -.67f);
            if (P.x*P.x + P.y*P.y > sq(Game::FieldRadius - .24f)) continue;
            Surface.stamp(P.x, P.y, Hoof ? ArenaSurface::Contact::Hoof : ArenaSurface::Contact::Foot);
            Trail[Next] = {P, Axis, Clock, Side, Hoof};
            Next = (Next + 1) % Capacity;
            Added = true;
        }
        return Added;
    }

    void Rebuild() {
        using namespace Sand;
        Visible = false;
        Marks.size = 0;
        Repaint = Clock + .2f;
        for (int I = 0; I < Capacity; ++I) {
            const auto& P = Trail[I];
            if (P.Side == 0) continue;
            const auto Soil = Surface.sample(P.Position.x, P.Position.y);
            const float Depth = P.Hoof ? Soil.hoofMm : Soil.footMm;
            const float Strength = cap(Depth * .5f) * cap((P.Born + 9.f - Clock) * .5f);
            if (Strength < .08f) continue;
            Visible = true;
            const V Origin = P.Position + Up * (.002f + .00005f * I);
            const V X = P.Forward;
            const V Y = X.right() * sqrtf(Strength);
            const float Tone = (1.f - .32f * Soil.water) * (1.15f - .2f * Strength);
            const Tint SandColor = Soil.ice > .36f ? 0x887d70 : 0x896444;
            if (P.Hoof) {
                // The open end of the shoe faces back.
                for (int K = 0; K < 8; ++K) {
                    auto Arc = [&](int N) {
                        const float A = (N - 4) * (Tau * .095f);
                        return X * cosf(A) + Y * sinf(A);
                    };
                    const V A = Arc(K), B = Arc(K+1);
                    Marks.quad(Origin+A*.034f, Origin+A*.079f, Origin+B*.079f, Origin+B*.034f,
                               shade(SandColor, Tone));
                }
            } else {
                // Mirror the actual caliga last. Its raised arch leaves a
                // gap between the heel and the ball of the foot.
                auto SoleEdge = [&](int Row, float Sign) {
                    const auto& R = Bootwork::Last[Row];
                    return Origin + X * R.x + Y * (P.Side * R.y + Sign * R.width);
                };
                for (int K = 0; K < Bootwork::Rows - 1; ++K) {
                    if (Bootwork::Last[K].base > -.096f || Bootwork::Last[K+1].base > -.096f) continue;
                    const float Shade = K < 4 || K == 9 ? .86f : 1.f;
                    Marks.quad(SoleEdge(K,-1), SoleEdge(K+1,-1), SoleEdge(K+1,1), SoleEdge(K,1),
                               shade(SandColor, Tone * Shade));
                }
            }
        }
        // A fixed section lets Upload reuse the index buffer even on clear.
        static_assert(Bootwork::Rows > 8);
        while (Marks.size < Capacity * (Bootwork::Rows - 1) * 6) Marks.put({}, Up, 0);
    }
};

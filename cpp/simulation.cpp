// simulation.cpp — Emscripten bindings for the inverted pendulum simulation.
//
// All physics and control logic lives in simulation.h so that it can
// be compiled both as WASM (via emcc) and natively (for unit tests).

#include "simulation.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/bind.h>

using namespace emscripten;

EMSCRIPTEN_BINDINGS(veo_sim) {
    class_<Simulation>("Simulation")
        .constructor()
        .function("step",             &Simulation::step)
        .function("setParams",        &Simulation::setParams)
        .function("solveLqr",         &Simulation::solveLqr)
        .function("setPendulumType",  &Simulation::setPendulumType)
        .function("getPendulumType",  &Simulation::getPendulumType)
        .function("poke",             &Simulation::poke)
        .function("reset",            &Simulation::reset)
        .function("isLqrValid",       &Simulation::isLqrValid)

        // getState returns a JS object with all state fields.
        .function("getState", optional_override([](const Simulation& self) {
            val obj = val::object();
            obj.set("p",         self.getP());
            obj.set("p_dot",     self.getPDot());
            obj.set("theta",     self.getTheta());
            obj.set("theta_dot", self.getThetaDot());
            obj.set("u",         self.getU());
            obj.set("mode",      static_cast<double>(self.getMode()));
            obj.set("energy",    self.getEnergy());
            return obj;
        }));
}

#endif // __EMSCRIPTEN__

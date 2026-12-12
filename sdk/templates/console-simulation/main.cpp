#include <eleeveon/application/Services.hpp>
#include <eleeveon/physics/PointMass.hpp>
#include <eleeveon/simulation/Scheduler.hpp>
#include <eleeveon/math/Math.hpp>
#include <cmath>
#include <filesystem>
#include <iostream>
int main(int argc, char** argv) {
    try {
        if (argc != 2) {
            std::cerr << "Usage: independent-simulation USER_DATA_DIRECTORY\n";
            return 2;
        }
        eleeveon::application::Services app(std::filesystem::path(argv[1]), "example.independent-simulation");
        auto settings = app.loadSettings();
        settings["sample"] = "constant-force";
        app.saveSettings(settings);
        eleeveon::physics::PointMass body{2.0, 0.0, 0.0};
        eleeveon::simulation::Scheduler scheduler(60);
        scheduler.add("motion", 1, [&](double dt) { body.step(10.0, dt); });
        for (int i=0; i<120; ++i) scheduler.step();
        if (std::abs(body.positionM-10.0)>1e-8 || std::abs(body.velocityMps-10.0)>1e-8 || scheduler.ticks()!=120) return 1;
        if (app.loadSettings().at("sample") != "constant-force") return 1;
        app.log(eleeveon::application::LogLevel::Info, "Simulation completed");
        app.stop();
        std::cout << "position_m=" << body.positionM << " velocity_mps=" << body.velocityMps << " ticks=" << scheduler.ticks() << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

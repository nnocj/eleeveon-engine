#include <eleeveon/application/Services.hpp>
#include <eleeveon/physics/PointMass.hpp>
#include <filesystem>
#include <iostream>
#include <exception>
int main() {
    try {
        // The launcher sets the application's own directory as its working directory.
        eleeveon::application::Services app(std::filesystem::current_path() / "user-data", "@APPLICATION_ID@");
        eleeveon::physics::PointMass sample{2.0, 0.0, 0.0};
        sample.step(10.0, 1.0);
        app.log(eleeveon::application::LogLevel::Info, "Application ran successfully");
        app.stop();
        std::cout << "Independent application: @APPLICATION_ID@; velocity_mps=" << sample.velocityMps << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

#include <iostream>
#include <queue>
#include <thread>
#include <chrono>
#include <string>
#include <cstdlib>
#include <vector>
#include <memory>

#define MIN_BUTTONS 0
#define MAX_BUTTONS 6

#define MIN_TEMP 15
#define MAX_TEMP 30

#define MAX_DIM 0
#define MIN_DIM 100

class Command {
    public:
        virtual void execute() = 0;
        virtual void undo() = 0;
        virtual ~Command() = default;
};

class Light {
    private:
       bool isOn = false;
       int dimLevel = 0;

    public:
        void on() {            
            if(dimLevel == 0) {
              isOn = true;
              dimLevel = 100;
              std::cout << "Light was set to on\n";
            }
        }

        void off() {
            isOn = false;
            dimLevel = 0;
            std::cout << "Light was set to off\n";
        }

        void dim(int newLevel) {
            if(newLevel >= MAX_DIM && newLevel <= MIN_DIM) {          
                dimLevel = newLevel;
                std::cout << "Light dimmed to " << newLevel << "%\n";
            } 
            else { 
                std::cout << "Dim Level: " << newLevel << " exceeds [" << MAX_DIM << ", "<< MIN_DIM << "]\n";
            } 
        }

        int getDimLevel() {
            return dimLevel;
        }
};

class LightOnCommand: public Command {
    private:
        std::shared_ptr<Light> light;

    public:
        void execute() override {
            light->on();
        }
        
        void undo() override {
            light->off();
        }

        LightOnCommand(std::shared_ptr<Light> light) : light(light) {}
};

class LightDimCommand: public Command {
    private:
        int previousLevel;
        int newLevel;
        std::shared_ptr<Light> light;
    
    public:
        void execute() override {
            previousLevel = light->getDimLevel();
            light->dim(newLevel);
        }

        void undo() override {
            light->dim(previousLevel);
        }

        LightDimCommand(std::shared_ptr<Light> light, int newLevel) : light(light), newLevel(newLevel) {}
};

class Thermostat {
    private:
        double temperature = 20.0;
    
    public:
        void setTemperature(int newTemperature) {
            if(newTemperature >= MIN_TEMP && newTemperature <= MAX_TEMP) {
                temperature = newTemperature;
                std::cout << "Temperature set to " << temperature << "°C\n";
            }
            else {
                std::cout << "Temperature: " << newTemperature << " exceeds [" << MIN_TEMP << ", " << MAX_TEMP << "]\n";
            }
        }

        double getTemperature() {
            return temperature;
        }
};

class ThermostatSetCommand: public Command {
    private:
        int newTemperature;
        int previousTemperature;
        std::shared_ptr<Thermostat> thermostat;
    
    public:
        void execute() override {
            previousTemperature = thermostat->getTemperature();
            thermostat->setTemperature(newTemperature);
        }

        void undo() override {
            thermostat->setTemperature(previousTemperature);
        }

        ThermostatSetCommand(std::shared_ptr<Thermostat> thermostat, int newTemperature) 
            : thermostat(thermostat), newTemperature(newTemperature) {}
};

class GarageDoor {
    public:
        enum State { STOPPED, OPENING, CLOSING };

        void open() {
            if(currentState == State::OPENING) {
                std::cout << "GarageDoor is already OPENING\n";
                return;
            }

            currentState = State::OPENING;
            std::cout << "GarageDoor is Opening!\n";

            std::this_thread::sleep_for(std::chrono::seconds(2));
            currentState = State::STOPPED;

            std::cout << "Garage DOOR is fully OPEN\n";
        }

        void close() {
            if(currentState == State::CLOSING) {
                std::cout << "GarageDoor is already CLOSING\n";
                return;
            }

            currentState = State::CLOSING;
            std::cout << "GarageDoor is CLOSING!\n";

            std::this_thread::sleep_for(std::chrono::seconds(2));
            currentState = State::STOPPED;

            std::cout << "Garage DOOR is fully CLOSED\n";
        }

        void stop() {
            if(currentState == State::STOPPED) {
                std::cout << "Garage Door already STOPPED\n";
                return;
            }

            currentState = State::STOPPED;
            std::cout << "Garage Door STOPPED\n";
        }

        State getState() const {
            return currentState;
        }

        GarageDoor(std::string location, State currentState) 
            : location(location), currentState(currentState) {}

    private:
        State currentState;
        std::string location;
};

class GarageDoorOpenCommand: public Command {
    private:
        std::shared_ptr<GarageDoor> garageDoor;

    public:
        void execute() override {
            garageDoor->open();
        }

        void undo() override {
            garageDoor->close();
        }

        GarageDoorOpenCommand(std::shared_ptr<GarageDoor> garageDoor) 
            : garageDoor(garageDoor) {}
};

class GarageDoorCloseCommand: public Command {
    private:
        std::shared_ptr<GarageDoor> garageDoor;

    public:
        void execute() override {
            garageDoor->close();
        }

        void undo() override {
            garageDoor->open();
        }

        GarageDoorCloseCommand(std::shared_ptr<GarageDoor> garageDoor) 
            : garageDoor(garageDoor) {}
};

class GarageDoorStopCommand: public Command {
    private:
        std::shared_ptr<GarageDoor> garageDoor;
        GarageDoor::State previousState;
    
    public:
        GarageDoorStopCommand(std::shared_ptr<GarageDoor> garageDoor) 
            : garageDoor(garageDoor) {}

        void execute() override {
            previousState = garageDoor->getState();
            garageDoor->stop();
        }

        void undo() override {
            if(previousState == GarageDoor::State::OPENING) {
                garageDoor->open();
            }
            else if(previousState == GarageDoor::State::CLOSING) {
                garageDoor->close();
            }
        }
};

class RemoteControl {
    private:
        std::shared_ptr<Command> lastCommand;
        std::vector<std::shared_ptr<Command>> commands;

    public:
        RemoteControl() {
            commands.resize(MAX_BUTTONS);
        }

        void setCommand(int button, std::shared_ptr<Command> command) {
            if(button >= MIN_BUTTONS && button < MAX_BUTTONS) {
                commands[button] = command;
            }
        }

        void pressButton(int button) {
            if(button >= MIN_BUTTONS && button < MAX_BUTTONS && commands[button]) {
                auto& command = commands[button];
                command->execute();
                lastCommand = command;
            }
        }

        void pressUndo() {
            if(lastCommand) { 
                lastCommand->undo();
            }
        }
};

int main() {
    std::cout << "=== Smart Home Remote Control System ===\n\n";

    RemoteControl remote;

    auto light = std::make_shared<Light>();
    auto lightOnCmd = std::make_shared<LightOnCommand>(light);
    auto lightDimCmd = std::make_shared<LightDimCommand>(light, 70);

    remote.setCommand(0, lightOnCmd);
    remote.setCommand(1, lightDimCmd);

    std::cout << "--- Testing Light Commands ---\n";
    remote.pressButton(0);
    remote.pressUndo();

    remote.pressButton(1);
    remote.pressUndo();

    auto thermostat = std::make_shared<Thermostat>();
    auto thermoCmd = std::make_shared<ThermostatSetCommand>(thermostat, 22);
    remote.setCommand(5, thermoCmd);

    std::cout << "\n--- Testing Thermostat Commands ---\n";
    remote.pressButton(5);
    remote.pressUndo();

    auto door = std::make_shared<GarageDoor>("Main", GarageDoor::STOPPED);
    auto openCmd = std::make_shared<GarageDoorOpenCommand>(door);
    auto closeCmd = std::make_shared<GarageDoorCloseCommand>(door);
    auto stopCmd = std::make_shared<GarageDoorStopCommand>(door);

    remote.setCommand(2, openCmd);
    remote.setCommand(3, closeCmd);
    remote.setCommand(4, stopCmd);

    std::cout << "\n--- Testing Garage Door Commands ---\n";
    remote.pressButton(2);
    remote.pressUndo();

    std::cout << "\n";
    remote.pressButton(3);
    remote.pressUndo();

    return 0;
}
//
// Assignment 3, Part 2 driver (tournament mode). Shows that:
//   1) the tournament command can be entered from the console or from a file
//   2) the CommandProcessor validates it and rejects invalid tournament commands
//   3) the tournament command is only accepted in the start state
//   4) a valid command gives the game engine its parameters (maps, strategies,
//      number of games, maximum number of turns)
//
// Usage:  TournamentDriver                   (menu: console or file)
//         TournamentDriver -console
//         TournamentDriver -file <filename>
//

#include <filesystem>
#include <iostream>
#include <string>

#include "CommandProcessing.h"
#include "GameEngine.h"
#include "LoggingObserver.h" 

using namespace std;

// File used when no option is given. CMake can set it to a full path.
#ifndef TOURNAMENT_COMMANDS_FILE
#define TOURNAMENT_COMMANDS_FILE "TournamentCommands.txt"
#endif

// Demonstrates tournament command validation and execution. After a tournament
// the engine is in the win state: "replay" goes back to the start state so
// another tournament can be entered, "quit" (or the end of the input) stops.
void testTournament(CommandProcessor* processor) {
    LogObserver logger;
    logger.clearLog();
    GameEngine engine;

    // Attach the logging observer
    engine.attach(&logger);
    processor->attach(&logger);

    // Read, validate and execute tournament commands
    while (engine.getState() == GameEngine::State::Start) {
        engine.startupPhase(processor);
        std::cout << "\nState after the startup phase: "
                  << engine.getStateName() << "\n";
        if (engine.getState() == GameEngine::State::Win) {
            engine.endingPhase(processor);
        }
    }
    std::cout << "\nFinal state: "
              << engine.getStateName() << "\n";

    // Detach the observer before it is destroyed
    engine.detach(&logger);
    processor->detach(&logger);
}

// Asks the user to choose between the console and a file (used when the
// program is started without options)
void askForOption(string& option, string& fileName) {
    string choice;
    while (true) {
        cout << endl << "Where should the commands come from?" << endl;
        cout << "  1) Console (type the commands yourself)" << endl;
        cout << "  2) File" << endl;
        cout << "Choice: ";
        if (!getline(cin, choice)) {
            option = "";
            return;
        }
        if (choice == "1") {
            option = "-console";
            return;
        }
        if (choice == "2") {
            option = "-file";
            cout << "File name (press Enter for " << fileName << "): ";
            string name;
            getline(cin, name);
            if (name != "") {
                fileName = name;
            }
            return;
        }
        cout << "Invalid choice, enter 1 or 2." << endl;
    }
}

// Keeps the window open at the end, so the output can be read when the
// program is started by double-clicking it
void waitForEnter() {
    cout << endl << "Press Enter to exit...";
    string line;
    getline(cin, line);
}

// Creates the console or the file command processor, from the command line
// option if one is given or from a menu otherwise, then runs the demonstration
int main(int argc, char* argv[]) {

#ifdef PART2_DIR
    // run from part2/ so TournamentCommands.txt and maps/ are found
    filesystem::current_path(PART2_DIR);
#endif
    cout << "PART 2: TOURNAMENT MODE" << endl;
    cout << "Command: tournament -M <listofmapfiles> -P <listofplayerstrategies> "
        << "-G <numberofgames> -D <maxnumberofturns>" << endl;

    string option;
    string fileName = TOURNAMENT_COMMANDS_FILE;
    if (argc >= 2) {
        option = argv[1];
        if (argc >= 3) {
            fileName = argv[2];
        }
    }
    else {
        askForOption(option, fileName);
    }

    CommandProcessor* processor = nullptr;
    if (option == "-console") {
        cout << "Reading commands from the console. Type quit to stop." << endl;
        cout << "Example: tournament -M maps/canada.map maps/risk.map -P Aggressive Cheater -G 2 -D 20" << endl;
        processor = new CommandProcessor();
    }
    else if (option == "-file") {
        FileCommandProcessorAdapter* adapter = new FileCommandProcessorAdapter(fileName);
        if (!adapter->isFileOpen()) {
            cout << "Could not open " << filesystem::absolute(fileName).string() << endl;
            delete adapter;
            waitForEnter();
            return 1;
        }
        cout << "Reading commands from the file " << fileName << endl;
        processor = adapter;
    }
    else {
        cout << "Usage: -console or -file <filename>" << endl;
        return 1;
    }

    testTournament(processor);

    delete processor;
    waitForEnter();
    return 0;
}

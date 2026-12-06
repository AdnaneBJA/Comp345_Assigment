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

using namespace std;

// File used when no option is given. CMake can set it to a full path.
#ifndef TOURNAMENT_COMMANDS_FILE
#define TOURNAMENT_COMMANDS_FILE "TournamentCommands.txt"
#endif

// Prints the parameters the game engine will use for the tournament
void printTournamentParameters(const CommandProcessor& processor) {
    cout << "  M:";
    for (const string& map : processor.getTournamentMaps()) {
        cout << " " << map;
    }
    cout << endl << "  P:";
    for (const string& strategy : processor.getTournamentStrategies()) {
        cout << " " << strategy;
    }
    cout << endl << "  G: " << processor.getTournamentGames() << endl;
    cout << "  D: " << processor.getTournamentMaxTurns() << endl;
}

// Reads every command and validates it in the start state. Invalid tournament
// commands are rejected with the reason, valid ones show their parameters.
void testTournament(CommandProcessor* processor) {
    GameEngine engine;

    cout << endl << "--- 1) Tournament commands validated in the start state ---" << endl;
    while (true) {
        cout << endl << "[" << engine.getStateName() << "] > ";
        Command* command = processor->getCommand();
        if (command == nullptr) {
            cout << endl << "No more commands." << endl;
            break;
        }
        if (command->getCommand() == "quit") {
            command->saveEffect("Demonstration stopped.");
            break;
        }
        if (processor->validate(command, &engine)) {
            command->saveEffect("Valid tournament command, ready for the game engine.");
            cout << *command << endl;
            printTournamentParameters(*processor);
        }
        else {
            cout << *command << endl;
        }
    }

    cout << endl << "--- 2) The tournament command is only valid in the start state ---" << endl;
    GameEngine laterEngine;
    laterEngine.transition(GameEngine::State::MapLoaded);
    CommandProcessor stateProcessor;
    Command stateCommand("tournament -M maps/canada.map -P Aggressive Cheater -G 1 -D 10");
    stateProcessor.validate(&stateCommand, &laterEngine);
    cout << stateCommand << endl;

    cout << endl << *processor << endl;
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
#include "CommandProcessing.h"

#include <algorithm>
#include <cctype>
#include <sstream>

using namespace std;

// Tournament command: allowed ranges

static const int MIN_MAPS = 1;
static const int MAX_MAPS = 5;
static const int MIN_STRATEGIES = 2;
static const int MAX_STRATEGIES = 4;
static const int MIN_GAMES = 1;
static const int MAX_GAMES = 5;
static const int MIN_TURNS = 10;
static const int MAX_TURNS = 50;

// Tournament command: helpers

// Usage line shown with every rejected tournament command
static const string TOURNAMENT_USAGE =
"tournament -M <listofmapfiles> -P <listofplayerstrategies> -G <numberofgames> -D <maxnumberofturns>";

// Splits a command into words. Spaces and commas both separate words, so
// "-P Aggressive,Cheater" and "-P Aggressive Cheater" give the same words.
static vector<string> splitWords(const string& text) {
    string spaced = text;
    replace(spaced.begin(), spaced.end(), ',', ' ');
    stringstream ss(spaced);
    vector<string> words;
    string word;
    while (ss >> word) {
        words.push_back(word);
    }
    return words;
}

// Returns the text in lower case
static string toLower(string text) {
    transform(text.begin(), text.end(), text.begin(), ::tolower);
    return text;
}

// Reads a whole word as a positive integer. Returns false if the word has
// anything else than digits (e.g. "abc", "-3", "2x") or is too long.
static bool readInteger(const string& word, int& value) {
    if (word.empty() || word.size() > 6) {
        return false;
    }
    for (char c : word) {
        if (!isdigit(c)) {
            return false;
        }
    }
    value = stoi(word);
    return true;
}

// Returns the standard name of a computer strategy (case does not matter),
// "Human" for the human strategy, or "" if the name is not a strategy
static string strategyName(const string& word) {
    string lower = toLower(word);
    if (lower == "aggressive") return "Aggressive";
    if (lower == "benevolent") return "Benevolent";
    if (lower == "neutral")    return "Neutral";
    if (lower == "cheater")    return "Cheater";
    if (lower == "human")      return "Human";
    return "";
}

// Saves the reason a tournament command is rejected as its effect, followed by
// the usage line, and returns false
static bool rejectTournament(Command* command, const string& reason) {
    command->saveEffect("Invalid tournament: " + reason + " Usage: " + TOURNAMENT_USAGE);
    return false;
}

// Command

// Constructor: saves the text of the command, no effect yet
Command::Command(string text) {
    command = new string(text);
    effect = new string("");
}

// Copy constructor: deep copy of the text and the effect, same observers
Command::Command(const Command& other) : Subject(other), ILoggable(other) {
    command = new string(*other.command);
    effect = new string(*other.effect);
}

// Destructor: frees the two strings
Command::~Command() {
    delete command;
    delete effect;
}

// Assignment operator: copies the values into our own strings, same observers
Command& Command::operator=(const Command& other) {
    if (this != &other) {
        Subject::operator=(other);
        *command = *other.command;
        *effect = *other.effect;
    }
    return *this;
}

// Prints the command and its effect
ostream& operator<<(ostream& out, const Command& command) {
    out << *command.command << " -> " << *command.effect;
    return out;
}

// Saves the effect of the command (or the error message if it was invalid),
// then notifies the observers so the effect is written to the log
void Command::saveEffect(string newEffect) {
    *effect = newEffect;
    notify(this);
}

// Getter of the command text
string Command::getCommand() const {
    return *command;
}

// Getter of the effect
string Command::getEffect() const {
    return *effect;
}

// Log line written when the effect of the command is saved
string Command::stringToLog() {
    return "Command: \"" + *command + "\" | Effect: " + *effect;
}

// CommandProcessor

// Default constructor: empty list of commands, no tournament yet
CommandProcessor::CommandProcessor() {
    commands = new vector<Command*>();
    tournamentMaps = new vector<string>();
    tournamentStrategies = new vector<string>();
    tournamentGames = new int(0);
    tournamentMaxTurns = new int(0);
}

// Copy constructor: deep copy of every command and of the tournament
// parameters, same observers
CommandProcessor::CommandProcessor(const CommandProcessor& other) : Subject(other), ILoggable(other) {
    commands = new vector<Command*>();
    for (Command* c : *other.commands) {
        commands->push_back(new Command(*c));
    }
    tournamentMaps = new vector<string>(*other.tournamentMaps);
    tournamentStrategies = new vector<string>(*other.tournamentStrategies);
    tournamentGames = new int(*other.tournamentGames);
    tournamentMaxTurns = new int(*other.tournamentMaxTurns);
}

// Destructor: deletes every command, the list, and the tournament parameters
CommandProcessor::~CommandProcessor() {
    for (Command* c : *commands) {
        delete c;
    }
    delete commands;
    delete tournamentMaps;
    delete tournamentStrategies;
    delete tournamentGames;
    delete tournamentMaxTurns;
}

// Assignment operator: deletes our commands, then deep copies the other
// processor's commands and tournament parameters
CommandProcessor& CommandProcessor::operator=(const CommandProcessor& other) {
    if (this != &other) {
        Subject::operator=(other);
        for (Command* c : *commands) {
            delete c;
        }
        commands->clear();
        for (Command* c : *other.commands) {
            commands->push_back(new Command(*c));
        }
        *tournamentMaps = *other.tournamentMaps;
        *tournamentStrategies = *other.tournamentStrategies;
        *tournamentGames = *other.tournamentGames;
        *tournamentMaxTurns = *other.tournamentMaxTurns;
    }
    return *this;
}

// Prints every saved command with its effect, then the tournament parameters
// if a tournament command was validated
ostream& operator<<(ostream& out, const CommandProcessor& processor) {
    out << "Saved commands:" << endl;
    for (Command* c : *processor.commands) {
        out << "  " << *c << endl;
    }
    if (processor.hasTournament()) {
        out << "Tournament parameters:" << endl;
        out << "  M:";
        for (const string& map : *processor.tournamentMaps) {
            out << " " << map;
        }
        out << endl << "  P:";
        for (const string& strategy : *processor.tournamentStrategies) {
            out << " " << strategy;
        }
        out << endl << "  G: " << *processor.tournamentGames << endl;
        out << "  D: " << *processor.tournamentMaxTurns << endl;
    }
    return out;
}

// Reads a command, saves it, and returns it (nullptr when there is no more input)
Command* CommandProcessor::getCommand() {
    string text = readCommand();
    if (text == "") {
        return nullptr;
    }
    saveCommand(text);
    return commands->back();
}

// Reads one line from the console, skipping empty lines ("" at the end of input)
string CommandProcessor::readCommand() {
    string line;
    while (getline(cin, line)) {
        if (line != "") {
            return line;
        }
    }
    return "";
}

// Creates a Command and adds it to the list of commands. The command gets the
// processor's observers (so its effect is logged later), then the observers are
// notified so the command itself is written to the log.
void CommandProcessor::saveCommand(string text) {
    Command* command = new Command(text);
    attachObserversTo(command);
    commands->push_back(command);
    notify(this);
}

// Log line written when a command is saved: the last command of the list
string CommandProcessor::stringToLog() {
    if (commands->empty()) {
        return "CommandProcessor: no command saved yet";
    }
    return "Command saved: \"" + commands->back()->getCommand() + "\"";
}

// Checks if the command is valid in the current state of the game engine.
// If not, an error message is saved as the effect of the command.
bool CommandProcessor::validate(Command* command, GameEngine* engine) {
    // split the command into its name and its argument (e.g. "addplayer" and "Alice")
    stringstream ss(command->getCommand());
    string name;
    string argument;
    ss >> name >> argument;

    GameEngine::State state = engine->getState();

    // the command must exist
    if (name != "loadmap" && name != "validatemap" && name != "addplayer"
        && name != "gamestart" && name != "replay" && name != "quit"
        && name != "tournament") {
        command->saveEffect("Invalid: unknown command \"" + name + "\".");
        return false;
    }

    // loadmap and addplayer need an argument
    if (name == "loadmap" && argument == "") {
        command->saveEffect("Invalid: loadmap needs a map file (loadmap <mapfile>).");
        return false;
    }
    if (name == "addplayer" && argument == "") {
        command->saveEffect("Invalid: addplayer needs a player name (addplayer <playername>).");
        return false;
    }

    // the command must be allowed in the current state
    bool allowed = false;
    if (name == "loadmap") {
        allowed = state == GameEngine::State::Start || state == GameEngine::State::MapLoaded;
    }
    else if (name == "validatemap") {
        allowed = state == GameEngine::State::MapLoaded;
    }
    else if (name == "addplayer") {
        allowed = state == GameEngine::State::MapValidated || state == GameEngine::State::PlayersAdded;
    }
    else if (name == "gamestart") {
        allowed = state == GameEngine::State::PlayersAdded;
    }
    else if (name == "tournament") {
        allowed = state == GameEngine::State::Start;
    }
    else {
        allowed = state == GameEngine::State::Win; // replay and quit
    }

    if (!allowed) {
        command->saveEffect("Invalid: " + name + " cannot be used in state \"" + engine->getStateName() + "\".");
        return false;
    }

    // the tournament command also needs its parameters checked
    if (name == "tournament") {
        return validateTournament(command);
    }
    return true;
}

// Checks every part of a tournament command:
//   - each of -M, -P, -G and -D is given exactly once, with at least one value
//   - M: 1 to 5 different map files
//   - P: 2 to 4 different computer strategies (Aggressive, Benevolent, Neutral,
//        Cheater); Human is rejected because the tournament has no user interaction
//   - G: 1 to 5 games per map, D: 10 to 50 turns per game
// The flags can be in any order and the values can be separated by spaces or
// commas. The parameters are saved only if the whole command is valid.
bool CommandProcessor::validateTournament(Command* command) {
    vector<string> words = splitWords(command->getCommand());

    vector<string> maps;
    vector<string> strategies;
    vector<string> games;
    vector<string> turns;
    vector<string> flagsSeen;   // flags already read, to catch a flag given twice
    string currentFlag = "";    // flag whose values are being read

    // words[0] is "tournament"
    for (size_t i = 1; i < words.size(); i++) {
        string word = toLower(words[i]); // -M and -m are the same flag

        if (word == "-m" || word == "-p" || word == "-g" || word == "-d") {
            if (find(flagsSeen.begin(), flagsSeen.end(), word) != flagsSeen.end()) {
                return rejectTournament(command, words[i] + " is given more than once.");
            }
            flagsSeen.push_back(word);
            currentFlag = word;
        }
        else if (currentFlag == "") {
            return rejectTournament(command, "\"" + words[i] + "\" comes before any flag.");
        }
        else if (currentFlag == "-m") {
            maps.push_back(words[i]);
        }
        else if (currentFlag == "-p") {
            strategies.push_back(words[i]);
        }
        else if (currentFlag == "-g") {
            games.push_back(words[i]);
        }
        else {
            turns.push_back(words[i]);
        }
    }

    // every flag must be there
    if (flagsSeen.size() != 4) {
        string missing;
        if (find(flagsSeen.begin(), flagsSeen.end(), "-m") == flagsSeen.end()) missing += " -M";
        if (find(flagsSeen.begin(), flagsSeen.end(), "-p") == flagsSeen.end()) missing += " -P";
        if (find(flagsSeen.begin(), flagsSeen.end(), "-g") == flagsSeen.end()) missing += " -G";
        if (find(flagsSeen.begin(), flagsSeen.end(), "-d") == flagsSeen.end()) missing += " -D";
        return rejectTournament(command, "missing" + missing + ".");
    }

    // M: 1 to 5 different maps
    if (static_cast<int>(maps.size()) < MIN_MAPS || static_cast<int>(maps.size()) > MAX_MAPS) {
        return rejectTournament(command, "-M needs " + to_string(MIN_MAPS) + " to " + to_string(MAX_MAPS)
            + " map files, " + to_string(maps.size()) + " given.");
    }
    vector<string> mapsChecked;
    for (const string& map : maps) {
        if (find(mapsChecked.begin(), mapsChecked.end(), map) != mapsChecked.end()) {
            return rejectTournament(command, "map " + map + " is given more than once.");
        }
        mapsChecked.push_back(map);
    }

    // P: 2 to 4 different computer strategies
    if (static_cast<int>(strategies.size()) < MIN_STRATEGIES || static_cast<int>(strategies.size()) > MAX_STRATEGIES) {
        return rejectTournament(command, "-P needs " + to_string(MIN_STRATEGIES) + " to " + to_string(MAX_STRATEGIES)
            + " player strategies, " + to_string(strategies.size()) + " given.");
    }
    vector<string> names;
    for (const string& word : strategies) {
        string name = strategyName(word);
        if (name == "") {
            return rejectTournament(command, "unknown strategy \"" + word
                + "\" (use Aggressive, Benevolent, Neutral or Cheater).");
        }
        if (name == "Human") {
            return rejectTournament(command, "Human cannot play in a tournament, only computer strategies can.");
        }
        if (find(names.begin(), names.end(), name) != names.end()) {
            return rejectTournament(command, "strategy " + name + " is given more than once.");
        }
        names.push_back(name);
    }

    // G: one number from 1 to 5
    int numberOfGames = 0;
    if (games.size() != 1 || !readInteger(games[0], numberOfGames)) {
        return rejectTournament(command, "-G needs one whole number.");
    }
    if (numberOfGames < MIN_GAMES || numberOfGames > MAX_GAMES) {
        return rejectTournament(command, "-G must be from " + to_string(MIN_GAMES) + " to " + to_string(MAX_GAMES)
            + ", " + games[0] + " given.");
    }

    // D: one number from 10 to 50
    int maxTurns = 0;
    if (turns.size() != 1 || !readInteger(turns[0], maxTurns)) {
        return rejectTournament(command, "-D needs one whole number.");
    }
    if (maxTurns < MIN_TURNS || maxTurns > MAX_TURNS) {
        return rejectTournament(command, "-D must be from " + to_string(MIN_TURNS) + " to " + to_string(MAX_TURNS)
            + ", " + turns[0] + " given.");
    }

    // valid: keep the parameters for the game engine
    *tournamentMaps = maps;
    *tournamentStrategies = names;
    *tournamentGames = numberOfGames;
    *tournamentMaxTurns = maxTurns;
    return true;
}

// True once a tournament command has been validated
bool CommandProcessor::hasTournament() const {
    return *tournamentGames > 0;
}

// Map files of the last valid tournament command
vector<string> CommandProcessor::getTournamentMaps() const {
    return *tournamentMaps;
}

// Strategy names of the last valid tournament command ("Aggressive",
// "Benevolent", "Neutral" or "Cheater")
vector<string> CommandProcessor::getTournamentStrategies() const {
    return *tournamentStrategies;
}

// Number of games per map of the last valid tournament command
int CommandProcessor::getTournamentGames() const {
    return *tournamentGames;
}

// Maximum number of turns per game of the last valid tournament command
int CommandProcessor::getTournamentMaxTurns() const {
    return *tournamentMaxTurns;
}

// Returns the state a valid command leads to
GameEngine::State CommandProcessor::nextState(Command* command) {
    stringstream ss(command->getCommand());
    string name;
    ss >> name; // first word of the command

    if (name == "loadmap")     return GameEngine::State::MapLoaded;
    if (name == "validatemap") return GameEngine::State::MapValidated;
    if (name == "addplayer")   return GameEngine::State::PlayersAdded;
    if (name == "gamestart")   return GameEngine::State::AssignReinforcement;
    if (name == "replay")      return GameEngine::State::Start;
    // after the tournament the results are shown, then replay or quit can be used
    if (name == "tournament")  return GameEngine::State::Win;
    return GameEngine::State::End; // quit
}

// FileLineReader

// Constructor: opens the file
FileLineReader::FileLineReader(string name) {
    fileName = new string(name);
    file = new ifstream(name);
}

// Copy constructor: opens the same file (an ifstream cannot be copied),
// so the copy reads from the beginning of the file
FileLineReader::FileLineReader(const FileLineReader& other) {
    fileName = new string(*other.fileName);
    file = new ifstream(*fileName);
}

// Destructor: closes the file and frees the members
FileLineReader::~FileLineReader() {
    file->close();
    delete file;
    delete fileName;
}

// Assignment operator: closes our file and opens the other reader's file
FileLineReader& FileLineReader::operator=(const FileLineReader& other) {
    if (this != &other) {
        *fileName = *other.fileName;
        file->close();
        file->clear();
        file->open(*fileName);
    }
    return *this;
}

// Prints the name of the file
ostream& operator<<(ostream& out, const FileLineReader& reader) {
    out << "FileLineReader reading " << *reader.fileName;
    return out;
}

// Reads the next line into line. Returns false at the end of the file.
bool FileLineReader::readLineFromFile(string& line) {
    if (getline(*file, line)) {
        // remove the '\r' left at the end of the line by files saved on Windows
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        return true;
    }
    return false;
}

// Returns true if the file could be opened
bool FileLineReader::isOpen() const {
    return file->is_open();
}

// FileCommandProcessorAdapter

// Constructor: creates the file line reader for the file
FileCommandProcessorAdapter::FileCommandProcessorAdapter(string fileName) {
    flr = new FileLineReader(fileName);
}

// Copy constructor: copies the commands (base class) and the reader
FileCommandProcessorAdapter::FileCommandProcessorAdapter(const FileCommandProcessorAdapter& other)
    : CommandProcessor(other) {
    flr = new FileLineReader(*other.flr);
}

// Destructor: deletes the reader (the base class deletes the commands)
FileCommandProcessorAdapter::~FileCommandProcessorAdapter() {
    delete flr;
}

// Assignment operator: copies the commands (base class) and the reader
FileCommandProcessorAdapter& FileCommandProcessorAdapter::operator=(const FileCommandProcessorAdapter& other) {
    if (this != &other) {
        CommandProcessor::operator=(other);
        *flr = *other.flr;
    }
    return *this;
}

// Prints the reader and the saved commands
ostream& operator<<(ostream& out, const FileCommandProcessorAdapter& adapter) {
    out << *adapter.flr << endl;
    out << static_cast<const CommandProcessor&>(adapter);
    return out;
}

// Returns true if the command file could be opened
bool FileCommandProcessorAdapter::isFileOpen() const {
    return flr->isOpen();
}

// Reads the next command from the file instead of the console, skipping empty
// lines ("" at the end of the file). This is where the adapter uses the reader.
string FileCommandProcessorAdapter::readCommand() {
    string line;
    while (flr->readLineFromFile(line)) {
        if (line != "") {
            cout << line << endl; // show the command read from the file
            return line;
        }
    }
    return "";
}
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>
#include <iostream>
#include <vector>
#include <cstring>
#include <SDL2/SDL.h>
#include <SDL2/SDL2_gfx.h>
#include <map>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cstddef>
#include <sys/stat.h>
#include <sys/types.h>
#include <direct.h>
#include <regex>
using namespace std ;

const int SCREEN_WIDTH = 1000;
const int SCREEN_HEIGHT = 800;
struct YellowSquare {
    int x, y, width, height;
    string filename;
};
#ifdef _WIN32

std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    size_t last = str.find_last_not_of(" \t\n\r");

    if (first == string::npos || last == string::npos)
        return "";

    return str.substr(first, (last - first + 1));
}
void copyToClipboard(const string& text) {
    if (OpenClipboard(NULL)) {
        EmptyClipboard();
        size_t size = (text.size() + 1) * sizeof(char);
        HGLOBAL clipbuffer = GlobalAlloc(GMEM_DDESHARE, size);
        char* buffer = (char*)GlobalLock(clipbuffer);
        memcpy(buffer, text.c_str(), size);
        GlobalUnlock(clipbuffer);
        SetClipboardData(CF_TEXT, clipbuffer);
        CloseClipboard();
    }
}
#endif

bool isTyping = false;
int currentInputLine = 0;
vector<string> inputLines;
bool showError = false;
bool showError1 = false;
Uint32 errorStartTime = 0;
const Uint32 ERROR_DISPLAY_TIME = 3000;
bool hasIncludeIostream(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (line.find("#include <iostream>") != string::npos) {
            return true;
        }
    }
    return false;
}
bool hasIncludeBits(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (line.find("#include <bits/stdc++.h>") != string::npos||line.find("#include < bits/stdc++.h>") != string::npos||line.find("#include <bits/stdc++.h >") != string::npos||line.find("#include < bits/stdc++.h >") != string::npos) {
            cout<<10<<endl;
            return true;
        }
    }
    return false;
}
bool hasIncludeCmath(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (line.find("#include <cmath>") != string::npos) {
            return true;
        }
    }
    return false;
}


bool isOutsideQuotes(const string& line, const string& keyword) {
    bool inQuotes = false;
    size_t pos = 0;

    while ((pos = line.find(keyword, pos)) != string::npos) {
        bool valid = true;
        for (size_t i = 0; i < pos; ++i) {
            if (line[i] == '"') {
                inQuotes = !inQuotes;
            }
        }
        if (!inQuotes) return true;
        pos += keyword.length();
    }
    return false;
}

bool usesCinOrCout(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "cin") || isOutsideQuotes(line, "cout")) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool usespow(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "pow")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool usessin(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "sin")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool usessqrt(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "sqrt")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool usescos(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "cos")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool usestan(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "tan")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool usesexp(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "exp")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool useslog(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "log")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool usesfloor(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "floor")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

bool usesceil(const vector<string>& lines) {
    for (const auto& line : lines) {
        if (isOutsideQuotes(line, "ceil")&&line.find("namespace")==string::npos) {
            cout<<line<<endl;
            return true;
        }
    }
    return false;
}

void renderText(SDL_Renderer* renderer, TTF_Font* font, const string& text, int x, int y, SDL_Color color) {
    SDL_Surface* textSurface = TTF_RenderText_Solid(font, text.c_str(), color);
    if (!textSurface) return;

    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    SDL_Rect textRect = {x, y, textSurface->w, textSurface->h};

    SDL_RenderCopy(renderer, textTexture, nullptr, &textRect);
    SDL_FreeSurface(textSurface);
    SDL_DestroyTexture(textTexture);
}
int getTextWidth(TTF_Font* font, const std::string& text) {
    int width;
    TTF_SizeText(font, text.c_str(), &width, nullptr);
    return width;
}


struct Change {
    int line;
    int pos;
    char character;
    bool added;
    string text ;
};

stack<Change> changes;
stack<Change> redoStack;
void saveChange(int line, int pos, char character, bool added) {
    changes.push({line, pos, character, added});
    while (!redoStack.empty()) {
        redoStack.pop();
    }
}

void undoChange(vector<string>& lines, int& currentLine, int& cursorPos) {
    if (changes.empty()) return;

    Change lastChange = changes.top();
    changes.pop();
    redoStack.push(lastChange);

    if (lastChange.added) {
        // Remove the added character
        lines[lastChange.line].erase(lastChange.pos, 1);
    } else {
        // Insert the removed character
        lines[lastChange.line].insert(lastChange.pos, 1, lastChange.character);
    }

    currentLine = lastChange.line;
    cursorPos = lastChange.pos;
}



bool createDirectory(const std::string& directory) {
#ifdef _WIN32
    return _mkdir(directory.c_str()) == 0 || errno == EEXIST;
#else
    return mkdir(directory.c_str(), 0777) == 0 || errno == EEXIST;
#endif
}
vector<string> projectNames;

vector<YellowSquare> yellowSquares;
void ensureLastLineVisible(int currentLine, int &scrollOffset, int SCREEN_HEIGHT, int LINE_HEIGHT, int totalLines);
struct color{
    int r;
    int g;
    int b;
};

void draw_s(SDL_Renderer *renderer, int x, int y, int dx, int dy, color c, const string& text,SDL_Color textColor) {
    Sint16 x_[4] = {x, x + dx, x + dx, x};
    Sint16 y_[4] = {y, y, y + dy, y + dy};
    filledPolygonRGBA(renderer, x_, y_, 4, c.r, c.g, c.b, 255);

    TTF_Font* font = TTF_OpenFont("C:\\\\Users\\\\Asus\\\\CLionProjects\\\\untitled109\\\\Roboto-Black.ttf", 9);
    if (!text.empty() && font) {
        SDL_Surface* textSurface = TTF_RenderText_Blended(font, text.c_str(), textColor);
        if (textSurface) {
            SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
            if (textTexture) {
                int textWidth = textSurface->w;
                int textHeight = textSurface->h;
                SDL_Rect textRect = {
                        x + (dx - textWidth) / 2,
                        y + (dy - textHeight) / 2,
                        textWidth,
                        textHeight
                };
                SDL_RenderCopy(renderer, textTexture, nullptr, &textRect);
                SDL_DestroyTexture(textTexture);
            }
            SDL_FreeSurface(textSurface);
        }
    }
}
map<string, SDL_Color> keywordColors = {
        {"int", {0, 128, 128, 255}},
        {"float", {0, 128, 255, 255}},
        {"return", {0, 255, 0, 255}},
        {"if", {0, 51, 102, 255}},
        {"case", {0, 51, 102, 255}},
        {"while", {0, 51, 102, 255}},
        {"else", {128, 0, 255, 255}},
        {"double", {0, 128, 128, 255}},
        {"+", {128, 0, 0, 255}},
        {"-", {128, 0, 0, 255}},
        {"*", {128, 0, 0, 255}},
        {"/", {128, 0, 0, 255}},
        {"{", {184, 134, 11, 255}},
        {"}", {184, 134, 11, 255}},
        {"(", {184, 134, 11, 255}},
        {")", {184, 134, 11, 255}},
        {"[", {184, 134, 11, 255}},
        {"]", {184, 134, 11, 255}},
        {"#include", {0, 139, 139, 255}},
        {"abs", {0, 255, 255, 255}},
        {"max", {0, 255, 255, 255}},
        {"min", {0, 255, 255, 255}},
        {"swap", {0, 255, 255, 255}},
        {"pow", {0, 255, 255, 255}},
        {"sqrt", {0, 255, 255, 255}},
        {"log", {0, 255, 255, 255}},
        {"log10", {0, 255, 255, 255}},
        {"sin", {0, 255, 255, 255}},
        {"cos", {0, 255, 255, 255}},
        {"tan", {0, 255, 255, 255}},
        {"asin", {0, 255, 255, 255}},
        {"acos", {0, 255, 255, 255}},
        {"atan", {0, 255, 255, 255}},
        {"floor", {0, 255, 255, 255}},
        {"ceil", {0, 255, 255, 255}},
        {"round", {0, 255, 255, 255}},
        {"fabs", {0, 255, 255, 255}},
        {"fmod", {0, 255, 255, 255}},
        {"hypot", {0, 255, 255, 255}},

        {"stoi", {0, 255, 255, 255}},
        {"stod", {0, 255, 255, 255}},
        {"stof", {0, 255, 255, 255}},
        {"to_string", {0, 255, 255, 255}},
        {"substr", {0, 255, 255, 255}},
        {"find", {0, 255, 255, 255}},
        {"replace", {0, 255, 255, 255}},
        {"erase", {0, 255, 255, 255}},
        {"insert", {0, 255, 255, 255}},

        {"sort", {0, 255, 255, 255}},
        {"reverse", {0, 255, 255, 255}},
        {"count", {0, 255, 255, 255}},
        {"accumulate", {0, 255, 255, 255}},
        {"find_if", {0, 255, 255, 255}},
        {"binary_search", {0, 255, 255, 255}},
        {"lower_bound", {0, 255, 255, 255}},
        {"upper_bound", {0, 255, 255, 255}},
        {"next_permutation", {0, 255, 255, 255}},
        {"prev_permutation", {0, 255, 255, 255}},


        {"cin", {0, 255, 255, 255}},
        {"cout", {0, 255, 255, 255}},
        {"endl", {0, 255, 255, 255}},
        {"getline", {0, 255, 255, 255}},

};
map<string, SDL_Color> keywordColors_d = {
        {"int", {224, 108, 117, 255}},
        {"float", {224, 108, 117, 255}},
        {"return", {0, 255, 0, 255}},
        {"if", {198, 120, 221, 255}},
        {"case", {198, 120, 221, 255}},
        {"while", {198, 120, 221, 255}},
        {"else", {128, 0, 255, 255}},
        {"double", {224, 108, 117, 255}},
        {"+", {213, 94, 0, 255}},
        {"-", {213, 94, 0, 255}},
        {"*", {213, 94, 0, 255}},
        {"/", {213, 94, 0, 255}},
        {"{", {171, 178, 191, 255}},
        {"}", {171, 178, 191, 255}},
        {"(", {171, 178, 191, 255}},
        {")", {171, 178, 191, 255}},
        {"[", {171, 178, 191, 255}},
        {"]", {171, 178, 191, 255}},
        {"abs", {0, 255, 255, 255}},
        {"max", {0, 255, 255, 255}},
        {"min", {0, 255, 255, 255}},
        {"swap", {0, 255, 255, 255}},
        {"pow", {0, 255, 255, 255}},
        {"sqrt", {0, 255, 255, 255}},
        {"log", {0, 255, 255, 255}},
        {"log10", {0, 255, 255, 255}},
        {"sin", {0, 255, 255, 255}},
        {"cos", {0, 255, 255, 255}},
        {"tan", {0, 255, 255, 255}},
        {"asin", {0, 255, 255, 255}},
        {"acos", {0, 255, 255, 255}},
        {"atan", {0, 255, 255, 255}},
        {"floor", {0, 255, 255, 255}},
        {"ceil", {0, 255, 255, 255}},
        {"round", {0, 255, 255, 255}},
        {"fabs", {0, 255, 255, 255}},
        {"fmod", {0, 255, 255, 255}},
        {"hypot", {0, 255, 255, 255}},

        {"stoi", {0, 255, 255, 255}},
        {"stod", {0, 255, 255, 255}},
        {"stof", {0, 255, 255, 255}},
        {"to_string", {0, 255, 255, 255}},
        {"substr", {0, 255, 255, 255}},
        {"find", {0, 255, 255, 255}},
        {"replace", {0, 255, 255, 255}},
        {"erase", {0, 255, 255, 255}},
        {"insert", {0, 255, 255, 255}},

        {"sort", {0, 255, 255, 255}},
        {"reverse", {0, 255, 255, 255}},
        {"count", {0, 255, 255, 255}},
        {"accumulate", {0, 255, 255, 255}},
        {"find_if", {0, 255, 255, 255}},
        {"binary_search", {0, 255, 255, 255}},
        {"lower_bound", {0, 255, 255, 255}},
        {"upper_bound", {0, 255, 255, 255}},
        {"next_permutation", {0, 255, 255, 255}},
        {"prev_permutation", {0, 255, 255, 255}},


        {"cin", {0, 255, 255, 255}},
        {"cout", {0, 255, 255, 255}},
        {"endl", {0, 255, 255, 255}},
        {"getline", {0, 255, 255, 255}},


};
void saveToFile_c(const vector<string>& lines, const string& filename) {
    ofstream file(filename);
    if (file.is_open()) {
        for (const auto& line : lines) {
            file << line << "\n";
        }
        file.close();
        cout << "File saved as " << filename << endl;
    } else {
        cerr << "Failed to open the file for writing." << endl;
    }
}
void saveToFile(const vector<string>& lines, const string& filename) {
    string filepath = "projects/" + filename;

    createDirectory("projects");

    ofstream file(filepath);
    if (file.is_open()) {
        for (const auto& line : lines) {
            file << line << "\n";
        }
        file.close();
        cout << "File saved as " << filepath << endl;
    } else {
        cerr << "Failed to open the file for writing: " << filepath << endl;
    }
}

vector<string> loadFromFile(const string& filename) {
    string filepath = "projects/" + filename;
    vector<string> lines;
    ifstream file(filepath);

    cout << "Attempting to open file: " << filepath << endl;

    if (file.is_open()) {
        string line;
        while (getline(file, line)) {
            lines.push_back(line);
        }
        file.close();
        cout << "File loaded: " << filepath << endl;
    } else {
        cerr << "Failed to open the file for reading: " << filepath << endl;
    }
    return lines;
}
void newProject(vector<string>& lines, int& currentLine, int& cursorPos, int& scrollOffset, const string& filename) {
    saveToFile(lines, filename);
    lines.clear();
    lines.push_back("");
    currentLine = 0;
    cursorPos = 0;
    scrollOffset = 0;
}

bool compile(const string &filename) {
    string compileCommand = "g++ " + filename + " -o output";
    int result = system(compileCommand.c_str());
    return (result == 0);
}
void run_in_another_window(const string &filename)
{
#ifdef _WIN32 // Windows
    string runCommand = "start cmd /c \"" + filename + " & pause\"";
#elif linux // Linux
    std::string runCommand = "xterm -hold -e \"" + filename + "\"";
#elif APPLE // macOS
    std::string runCommand = "osascript -e 'tell app \"Terminal\" to do script \"" + filename + "\"'";
#endif

    system(runCommand.c_str());
}


void redoChange(vector<string>& lines, int& currentLine, int& cursorPos) {
    if (redoStack.empty()) return;

    Change lastRedo = redoStack.top();
    redoStack.pop();
    changes.push(lastRedo);

    if (lastRedo.added) {
        // Insert the added character
        lines[lastRedo.line].insert(lastRedo.pos, 1, lastRedo.character);
    } else {
        // Remove the character
        lines[lastRedo.line].erase(lastRedo.pos, 1);
    }

    currentLine = lastRedo.line;
    cursorPos = lastRedo.pos;
}
int findLastNonEmptyLine(const vector<string>& lines) {
    for (int i = lines.size() - 1; i >= 0; i--) {
        if (!lines[i].empty() && lines[i].find_first_not_of(" \t\n") != string::npos) {
            return i;
        }
    }
    return 0;
}

vector<pair<int, string>> missingSemicolonErrors;
bool checkMissingSemicolons(const vector<string>& lines) {
    missingSemicolonErrors.clear();
    bool inMultiLineComment = false;
    bool inString = false;

    for(size_t i = 0; i < lines.size(); i++) {
        string line = lines[i];
        bool needsSemicolon = true;
        bool inPreprocessor = false;
        bool inControlFlow = false;


        line = trim(line);
        if(line.empty()) continue;


        if(line[0] == '#') {
            inPreprocessor = true;
            needsSemicolon = false;
        }

        size_t commentStart = line.find("/*");
        if(commentStart != string::npos) inMultiLineComment = true;
        size_t commentEnd = line.find("*/");
        if(commentEnd != string::npos) inMultiLineComment = false;

        for(size_t j = 0; j < line.size(); j++) {
            if(line[j] == '"' && (j == 0 || line[j-1] != '\\'))
                inString = !inString;
        }

        if(inMultiLineComment || inString || inPreprocessor) {
            needsSemicolon = false;
        } else {
            regex controlFlow(R"(\b(if|for|while|switch)\s*\(.*\)\s*$)");
            if(regex_search(line, controlFlow)) inControlFlow = true;
            if(line.back() == '{' || line.back() == '}' || inControlFlow) {
                needsSemicolon = false;
            }
        }

        if(needsSemicolon && line.back() != ';' && !inMultiLineComment && line.find("//") == string::npos) {
            missingSemicolonErrors.push_back({i + 1, line});
        }
    }

    return missingSemicolonErrors.empty();
}
struct BracketInfo {
    char type;
    int line;
    int pos;
};

vector<pair<int, int>> bracketErrors;

bool isInStringOrComment(const string& line, int pos, bool& inString, bool& inComment) {
    for (int i = 0; i <= pos; i++) {
        if (!inComment && line[i] == '"' && (i == 0 || line[i - 1] != '\\')) {
            inString = !inString;
        }
        if (!inString && i > 0 && line[i - 1] == '/' && line[i] == '*') {
            inComment = true;
        }
        if (!inString && i > 0 && line[i - 1] == '*' && line[i] == '/') {
            inComment = false;
        }
        if (!inString && i > 0 && line[i - 1] == '/' && line[i] == '/') {
            inComment = true;
            break;
        }
    }
    return inString || inComment;
}

bool isInCharOrComment(const string& line, int pos, bool& inChar, bool& inComment) {
    for (int i = 0; i <= pos; i++) {
        if (line[i] == '\'' && (i == 0 || line[i-1] != '\\')) {
            inChar = !inChar;
        }
        if (!inChar && i > 0 && line[i-1] == '/' && line[i] == '*') {
            inComment = true;
            break;
        }
        if (!inChar && i > 0 && line[i-1] == '/' && line[i] == '/') {
            inComment = true;
            break;
        }
    }
    return inChar || inComment;
}
struct FunctionInfo {
    int requiredParams;
    int lineNumber;
};

map<string, FunctionInfo> functionDefinitions;

int countRequiredParameters(const string& parameterList) {
    if (parameterList.empty()) return 0;

    int count = 0;
    bool inTemplate = false;
    bool inDefaultValue = false;
    string currentParam;

    for (char c : parameterList) {
        if (c == '<') inTemplate = true;
        if (c == '>') inTemplate = false;
        if (c == '=' && !inTemplate) inDefaultValue = true;

        if (c == ',' && !inTemplate && !inDefaultValue) {
            count++;
            currentParam.clear();
        } else if (c == ',' && (inTemplate || inDefaultValue)) {
            currentParam += c;
        } else {
            currentParam += c;
        }

        if (inDefaultValue && c == ',') {
            inDefaultValue = false;
            count++;
            currentParam.clear();
        }
    }

    if (!currentParam.empty()) count++;
    return count;
}

void extractFunctionDefinitions(const vector<string>& lines) {
    regex funcDefRegex(R"(\b(?:inline|static)?\s*([a-zA-Z_][\w:<>]*)\s+([a-zA-Z_]\w*)\s*\((.*?)\)\s*(?:const)?\s*\{?)");

    for (size_t i = 0; i < lines.size(); ++i) {
        smatch match;
        if (regex_search(lines[i], match, funcDefRegex)) {
            string funcName = match[2];
            string params = match[3];

            params.erase(remove(params.begin(), params.end(), ' '), params.end());

            int paramCount = countRequiredParameters(params);

            functionDefinitions[funcName] = {paramCount, (int)i + 1};
        }
    }
}
int countArguments(const string& argumentList) {
    if (argumentList.empty()) return 0;

    int count = 1;
    bool inString = false;
    bool inTemplate = false;

    for (char c : argumentList) {
        if (c == '"') inString = !inString;
        if (c == '<' && !inString) inTemplate = true;
        if (c == '>' && !inString) inTemplate = false;

        if (c == ',' && !inString && !inTemplate) {
            count++;
        }
    }
    return count;
}

vector<pair<int, string>> checkParameterCompatibility(const vector<string>& lines) {
    vector<pair<int, string>> errors;
    regex funcCallRegex(R"((\b[a-zA-Z_]\w*)\s*\((.*?)\))");

    for (size_t i = 0; i < lines.size(); ++i) {
        string line = lines[i];
        sregex_iterator it(line.begin(), line.end(), funcCallRegex);
        sregex_iterator end;

        while (it != end) {
            smatch match = *it;
            string funcName = match[1];
            string args = match[2];

            if (functionDefinitions.count(funcName)) {
                int expected = functionDefinitions[funcName].requiredParams;
                int actual = countArguments(args);

                if (actual < expected) {
                    string errorMsg = "Error on line " + to_string(i+1) + ": Function '" + funcName +
                                      "' requires " + to_string(expected) + " parameters. " +
                                      to_string(actual) + " were provided.";
                    errors.emplace_back(i+1, errorMsg);
                }
            }
            ++it;
        }
    }
    return errors;
}
void extractFunctionsAndParameters(const vector<string>& lines, vector<map<string, bool>>& scopes) {
    regex funcDefRegex(R"(\b(?:inline|static)?\s*([a-zA-Z_][\w:<>]*)\s+([a-zA-Z_]\w*)\s*\((.*?)\)\s*(?:const)?\s*\{?)");

    for (size_t i = 0; i < lines.size(); ++i) {
        smatch match;
        if (regex_search(lines[i], match, funcDefRegex)) {
            string funcName = match[2];
            string params = match[3];

            scopes[0][funcName] = true;

            regex paramRegex(R"(([a-zA-Z_]\w*)\s*([a-zA-Z_]\w*)\s*(?:=[^,)]+)?)");
            sregex_iterator paramIt(params.begin(), params.end(), paramRegex);
            sregex_iterator paramEnd;

            while (paramIt != paramEnd) {
                smatch paramMatch = *paramIt;
                string paramName = paramMatch[2];

                scopes[0][paramName] = true;
                ++paramIt;
            }
        }
    }
}

void renderLineWithColors(
        SDL_Renderer* renderer,
        TTF_Font* font,
        const string& line,
        int x,
        int y,
        bool dark_mood,
        bool& inMultiLineString,
        bool& inMultiLineComment
) {
    map<string, SDL_Color>& colors = dark_mood ? keywordColors_d : keywordColors;
    SDL_Color defaultColor = dark_mood ? SDL_Color{255, 255, 255, 255} : SDL_Color{0, 0, 0, 255};
    SDL_Color stringCharColor = dark_mood ? SDL_Color{152, 195, 121, 255} : SDL_Color{0, 100, 0, 255};
    SDL_Color commentColor = dark_mood ? SDL_Color{152, 195, 121, 255} : SDL_Color{0, 100, 0, 255};
    SDL_Color numberColor = dark_mood ? SDL_Color{209, 154, 102, 255} : SDL_Color{128, 0, 128, 255};
    SDL_Color variableColor = dark_mood ? SDL_Color{229, 192, 123, 255} : SDL_Color{139,0,0, 255};
    SDL_Color multiLineCommentColor = dark_mood ? SDL_Color{92, 99, 112, 255} : SDL_Color{128, 128, 128, 255};
    SDL_Color singleLineCommentColor = dark_mood ? SDL_Color{92, 99, 112, 255} : SDL_Color{128, 128, 128, 255};
    SDL_Color functionColor = dark_mood ? SDL_Color{97, 175, 254, 255} : SDL_Color{255, 140, 0, 255};

    vector<string> dataTypes = {"int", "char", "double", "float", "string", "bool", "void", "long", "short"};
    bool expectingVariable = false;
    bool inVariableDeclaration = false;
    static const std::regex numberRegex(R"([-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?)");

    size_t pos = 0;
    while (pos < line.size()) {
        bool inString = inMultiLineString;
        bool inComment = inMultiLineComment;

        if (pos == 0) inString = inMultiLineString;
        isInStringOrComment(line, pos, inString, inComment);

        if (inString || inMultiLineString) {
            size_t endString = line.find('"', pos + 1);
            if (endString != string::npos) {
                renderText(renderer, font, line.substr(pos, endString - pos + 1), x, y, stringCharColor);
                x += getTextWidth(font, line.substr(pos, endString - pos + 1));
                pos = endString + 1;
                inMultiLineString = false;
            } else {
                if (line.find('"') == string::npos) {
                    inMultiLineString = false;
                }
                renderText(renderer, font, line.substr(pos), x, y, stringCharColor);
                x += getTextWidth(font, line.substr(pos));
                return;
            }
            continue;
        }

        if (line[pos] == '/' && pos + 1 < line.size() && line[pos + 1] == '/') {

            renderText(renderer, font, line.substr(pos), x, y, singleLineCommentColor);
            x += getTextWidth(font, line.substr(pos));
            return;
        }

        bool keywordFound = false;
        for (const auto &keyword: colors) {
            if (line.substr(pos, keyword.first.size()) == keyword.first) {
                renderText(renderer, font, keyword.first, x, y, keyword.second);
                x += getTextWidth(font, keyword.first);
                pos += keyword.first.size();
                keywordFound = true;
                if (find(dataTypes.begin(), dataTypes.end(), keyword.first) != dataTypes.end()) {
                    expectingVariable = true;
                    inVariableDeclaration = true;
                }
                break;
            }
        }

        if (!keywordFound) {
            if (isalpha(line[pos]) || line[pos] == '_') {
                size_t start = pos;
                while (pos < line.size() && (isalnum(line[pos]) || line[pos] == '_')) pos++;
                string token = line.substr(start, pos - start);

                if (functionDefinitions.count(token)) {
                    renderText(renderer, font, token, x, y, functionColor);
                } else if(expectingVariable){
                    renderText(renderer, font, token, x, y, variableColor);
                    expectingVariable = false;
                }
                else{
                    renderText(renderer, font, token, x, y, defaultColor);
                }
                x += getTextWidth(font, token);
                continue;
            }

            string token1(1, line[pos]);
            renderText(renderer, font, token1, x, y, defaultColor);
            x += getTextWidth(font, token1);
            pos++;
        }

        smatch match;
        string remaining = line.substr(pos);

        if (regex_search(remaining, match, numberRegex, std::regex_constants::match_continuous)) {
            string number = match.str();
            renderText(renderer, font, number, x, y, numberColor);
            x += getTextWidth(font, number);
            pos += number.size();
            continue;
        }

    }
}
void checkBracketBalance(const vector<string>& lines) {
    bracketErrors.clear();
    stack<BracketInfo> bracketStack;
    bool inString = false;
    bool inComment = false;
    bool inSingleLineComment = false;

    for(size_t i = 0; i < lines.size(); i++) {
        const string& line = lines[i];
        for(size_t j = 0; j < line.size(); j++) {
            char c = line[j];

            if(!inComment && !inString && c == '"') inString = true;
            else if(inString && c == '"' && (j == 0 || line[j-1] != '\\')) inString = false;

            if(!inString && !inComment && j+1 < line.size() && c == '/' && line[j+1] == '/')
                inSingleLineComment = true;
            if(inSingleLineComment) break;

            if(!inString && !inComment && j+1 < line.size() && c == '/' && line[j+1] == '*')
                inComment = true;
            if(inComment && j+1 < line.size() && c == '*' && line[j+1] == '/') {
                inComment = false;
                j++;
            }

            if(inString || inComment || inSingleLineComment) continue;

            if(c == '(' || c == '{' || c == '[') {
                bracketStack.push({c, (int)i, (int)j});
            } else if(c == ')' || c == '}' || c == ']') {
                if(bracketStack.empty()) {
                    bracketErrors.push_back({i, j});
                    continue;
                }

                char expected;
                switch(c) {
                    case ')': expected = '('; break;
                    case '}': expected = '{'; break;
                    case ']': expected = '['; break;
                }

                if(bracketStack.top().type != expected) {
                    bracketErrors.push_back({i, j});
                    bracketStack.pop();
                } else {
                    bracketStack.pop();
                }
            }
        }
        inSingleLineComment = false;
    }

    while(!bracketStack.empty()) {
        bracketErrors.push_back({bracketStack.top().line, bracketStack.top().pos});
        bracketStack.pop();
    }
}
const vector<string> validKeywords = {

        "int", "float", "double", "char", "bool", "void", "short", "long", "unsigned", "signed",


        "if", "else", "for", "while", "do", "switch", "case", "default", "break", "continue", "goto",


        "return", "main",


        "class", "struct", "enum", "union", "typedef", "public", "private", "protected", "friend", "this",


        "new", "delete", "sizeof",

        "true", "false", "nullptr",

        "try", "catch", "throw",

        "namespace", "using", "template", "typename",

        "cin", "cout", "cerr", "clog", "endl",

        "std", "iostream", "vector", "string", "map", "set", "unordered_map", "unordered_set",
        "algorithm", "cmath", "cstdlib", "cstring", "fstream", "sstream", "iomanip","include",

        "const", "static", "extern", "volatile", "auto", "register", "inline", "operator", "explicit", "virtual", "mutable"
};
bool isKeyword(const string& token) {


    static const  vector<string> keywords = {
            "vector", "map", "set", "unordered_map", "unordered_set", "string", "algorithm",
            "push_back", "pop_back", "size", "empty", "clear", "begin", "end", "rbegin", "rend",
            "resize", "capacity", "reserve", "shrink_to_fit", "at", "front", "back", "data", "assign",
            "insert", "erase", "swap", "emplace", "emplace_back",
            "insert", "erase", "find", "count", "lower_bound", "upper_bound", "equal_range", "clear",
            "size", "empty", "begin", "end", "rbegin", "rend", "at", "operator[]", "swap", "emplace", "emplace_hint",
            "insert", "erase", "find", "count", "lower_bound", "upper_bound", "equal_range", "clear",
            "size", "empty", "begin", "end", "rbegin", "rend", "swap", "emplace", "emplace_hint",
            "sort", "find", "find_if", "count", "count_if", "for_each", "transform", "copy", "copy_if",
            "move", "fill", "generate", "remove", "remove_if", "replace", "replace_if",
            "reverse", "rotate", "unique", "min", "max", "min_element", "max_element", "accumulate",
            "binary_search", "lower_bound", "upper_bound", "equal_range", "merge", "includes", "set_union",
            "set_intersection", "set_difference", "set_symmetric_difference", "is_sorted", "is_heap",
            "is_permutation", "next_permutation", "prev_permutation", "iota", "all_of", "any_of", "none_of", "clamp",
            "append", "assign", "at", "back", "begin", "c_str", "capacity", "clear", "compare", "copy", "data",
            "empty", "end", "erase", "find", "find_first_of", "find_first_not_of", "find_last_of", "find_last_not_of",
            "front", "insert", "length", "max_size", "pop_back", "push_back", "rbegin", "rend", "replace", "reserve",
            "resize", "rfind", "size", "substr", "swap", "shrink_to_fit", "stoi",
            "stol", "stoll", "stoul", "stoull", "stof", "stod", "stold", "to_string", "to_wstring",

            "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor",
            "bool", "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t",
            "class", "compl", "concept", "const", "consteval", "constexpr", "const_cast",
            "continue", "co_await", "co_return", "co_yield", "decltype", "default", "delete",
            "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern",
            "false", "float", "for", "friend", "goto", "if", "inline", "int", "long",
            "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator",
            "or", "or_eq", "private", "protected", "public", "register", "reinterpret_cast",
            "requires", "return", "short", "signed", "sizeof", "static", "static_assert",
            "static_cast", "struct", "switch", "template", "this", "thread_local", "throw",
            "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
            "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq","getline","istringstream",

            "abort", "abs", "acos", "asin", "atan", "atan2", "calloc", "ceil", "clearerr", "clock",
            "cos", "cosh", "exit", "exp", "fabs", "fclose", "feof", "ferror", "fflush", "fgetc",
            "fgetpos", "fgets", "floor", "fmod", "fopen", "fprintf", "fputc", "fputs", "fread",
            "free", "freopen", "frexp", "fscanf", "fseek", "fsetpos", "ftell", "fwrite", "getc",
            "getchar", "getenv", "gets", "gmtime", "isalnum", "isalpha", "iscntrl", "isdigit",
            "isgraph", "islower", "isprint", "ispunct", "isspace", "isupper", "isxdigit", "labs",
            "ldexp", "ldiv", "localtime", "log", "log10", "malloc", "memcmp", "memcpy", "memmove",
            "memset", "modf", "perror", "pow", "printf", "putc", "putchar", "puts", "raise", "rand",
            "realloc", "remove", "rename", "rewind", "scanf", "setbuf", "setvbuf", "signal", "sin",
            "sinh", "sprintf", "sqrt", "srand", "sscanf", "strcat", "strchr", "strcmp", "strcpy",
            "strcspn", "strlen", "strncat", "strncmp", "strncpy", "strpbrk", "strrchr", "strspn",
            "strstr", "strtok", "strtol", "strtoul", "system", "tan", "tanh", "time", "tmpfile",
            "tmpnam", "ungetc", "vfprintf", "vprintf", "vsprintf","min","max",

            "algorithm", "array", "atomic", "bitset", "chrono", "codecvt", "complex", "condition_variable",
            "deque", "exception", "fstream", "functional", "future", "initializer_list", "iomanip",
            "ios", "iosfwd", "iostream", "istream", "iterator", "limits", "list", "locale", "map",
            "memory", "mutex", "new", "numeric", "ostream", "queue", "random", "ratio", "regex",
            "scoped_allocator", "set", "shared_mutex", "sstream", "stack", "stdexcept", "streambuf",
            "string", "strstream", "system_error", "thread", "tuple", "type_traits", "typeindex",
            "typeinfo", "unordered_map", "unordered_set", "utility", "valarray", "vector","include","bits","stdc"
            ,"h","std","cmath"
    };
    return find(keywords.begin(), keywords.end(), token) != keywords.end();
}


bool isFunction(const string& token) {
    static const vector<string> functions = {
            "main", "printf", "scanf", "malloc", "free", "exit", "atoi", "atof",
            "strlen", "strcpy", "strcmp", "cout", "cin", "endl", "vector", "string",
            "map", "set", "unordered_map", "unordered_set"
    };
    return find(functions.begin(), functions.end(), token) != functions.end();
}


bool isNumber(const string& token) {
    regex numberPattern(R"(^[-+]?(\d+(\.\d*)?|\.\d+)([eE][-+]?\d+)?$)");
    return regex_match(token, numberPattern);
}
bool isPartiallyMatching(const string& input, const string& keyword) {
    if (input.length() != keyword.length() || input.length() < 2) {
        return false;
    }

    int mismatchCount = 0;
    int swapIndex = -1;

    for (size_t i = 0; i < input.length(); i++) {
        if (input[i] != keyword[i]) {
            mismatchCount++;
            if (mismatchCount > 2) return false;
            if (swapIndex == -1) {
                swapIndex = i;
            } else {
                if (!(input[swapIndex] == keyword[i] && input[i] == keyword[swapIndex])) {
                    return false;
                }
            }
        }
    }

    return mismatchCount == 2;
}
vector<pair<int, int>> unclosedCommentErrors;
bool inMultiLineCommentGlobal = false;
int commentStartLine = -1;
int commentStartPos = -1;
void checkUnclosedComments(const vector<string>& lines) {
    unclosedCommentErrors.clear();
    bool inMultiLineComment = inMultiLineCommentGlobal;
    for (size_t i = 0; i < lines.size(); i++) {
        const string& line = lines[i];
        for (size_t j = 0; j < line.size(); j++) {
            if (!inMultiLineComment && j+1 < line.size() && line[j] == '/' && line[j+1] == '*') {
                inMultiLineComment = true;
                commentStartLine = i;
                commentStartPos = j;
                j++;
            } else if (inMultiLineComment && j+1 < line.size() && line[j] == '*' && line[j+1] == '/') {
                inMultiLineComment = false;
                j++;
            }
        }
    }

    if (inMultiLineComment) {
        unclosedCommentErrors.push_back({commentStartLine + 1, commentStartPos + 1});
    }
    inMultiLineCommentGlobal = inMultiLineComment;
}

vector<pair<int, string>> keywordErrors;
void checkForInvalidKeywords(const vector<string>& lines) {
    keywordErrors.clear();

    for (size_t i = 0; i < lines.size(); i++) {
        string line = lines[i];
        bool inString = false;
        string processedLine;

        for (char c : line) {
            if (c == '"') {
                inString = !inString;
                continue;
            }
            if (!inString) {
                processedLine += c;
            }
        }

        istringstream iss(processedLine);
        string word;

        while (iss >> word) {
            word.erase(remove_if(word.begin(), word.end(), [](char c) {
                return !isalpha(c) && c != '_';
            }), word.end());

            if (!word.empty() && find(validKeywords.begin(), validKeywords.end(), word) == validKeywords.end()) {
                for (const auto& keyword : validKeywords) {
                    if (isPartiallyMatching(word, keyword)) {  // بررسی شرط جدید
                        keywordErrors.push_back({i + 1, word});
                        break;
                    }
                }
            }
        }
    }
}

string findSimilarKeyword(const string& input) {
    for (const auto& keyword : validKeywords) {
        if (input.length() == keyword.length() && isPartiallyMatching(input, keyword)) {
            return keyword;
        }
    }
    return "";
}
vector<pair<int, string>> undefinedVariableErrors;

void checkForUndefinedVariables(const vector<string>& lines) {
    undefinedVariableErrors.clear();
    vector<map<string, bool>> scopes(1);
    int currentScope = 0;

    extractFunctionsAndParameters(lines, scopes);

    for (size_t i = 0; i < lines.size(); i++) {
        string line = lines[i];
        bool inString = false, inComment = false, inChar = false;

        size_t singleCommentPos = line.find("//");
        if (singleCommentPos != string::npos) {
            line = line.substr(0, singleCommentPos);
        }

        size_t multiCommentStart = line.find("/*");
        size_t multiCommentEnd = line.find("*/");
        if (multiCommentStart != string::npos) {
            inComment = true;
        }
        if (multiCommentEnd != string::npos && inComment) {
            inComment = false;
            line = line.substr(multiCommentEnd + 2);
        }
        if (inComment) continue;

        if (line.find('{') != string::npos) {
            scopes.push_back({});
            currentScope++;
        }
        if (line.find('}') != string::npos && currentScope > 0) {
            scopes.pop_back();
            currentScope--;
        }


        bool inQuote = false;
        for (size_t j = 0; j < line.size(); ++j) {
            if (line[j] == '"') {
                inQuote = !inQuote;
            }

            if (inQuote && line[j] == ' '||inQuote && line[j] == ':'||inQuote && line[j] == '\\'||inQuote && line[j] == '-') {
                line[j] = '_';
            }
        }

        regex varDef(R"(\b(vector\s*<\s*vector\s*<\s*[a-zA-Z_][a-zA-Z0-9_]*\s*>\s*>\s*|vector\s*<\s*[a-zA-Z_][a-zA-Z0-9_]*\s*>\s*|int|float|double|char|bool|string|struct)\s+([a-zA-Z_][a-zA-Z0-9_]*(?:\s*\[\s*\d*\s*\])?(?:\s*=\s*[^,;]*)?(?:\s*,\s*[a-zA-Z_][a-zA-Z0-9_]*(?:\s*\[\s*\d*\s*\])?(?:\s*=\s*[^,;]*)?)*)\b)");
        smatch match;
        if (regex_search(line, match, varDef)) {
            string varList = match[2];
            istringstream varStream(varList);
            string varName;
            while (getline(varStream, varName, ',')) {
                varName = regex_replace(varName, regex(R"(\s*=\s*[^,;]*)"), "");
                varName = regex_replace(varName, regex(R"(\s+)"), "");
                varName = regex_replace(varName, regex(R"(\[\s*\d*\s*\])"), "");
                scopes[currentScope][varName] = true;
            }
        }


        regex varUse(R"(\b([a-zA-Z_][a-zA-Z0-9_]*)\b)");
        sregex_iterator it(line.begin(), line.end(), varUse);
        sregex_iterator end;

        while (it != end) {
            string varName = (*it)[1];
            int pos = it->position();


            if (isInStringOrComment(line, pos, inString, inComment) ||
                isInCharOrComment(line, pos, inChar, inComment)) {
                ++it;
                continue;
            }


            if (line.find(varName + "[") != string::npos) {
                varName = regex_replace(varName, regex(R"(\[\s*\d*\s*\])"), "");
            }

            bool found = false;


            for (int s = currentScope; s >= 0; s--) {
                if (scopes[s].count(varName)) {
                    found = true;
                    break;
                }
            }

            if (!found &&
                !isKeyword(varName) &&
                !isFunction(varName) &&
                !isNumber(varName)) {
                undefinedVariableErrors.push_back({i + 1, varName});
            }

            ++it;
        }
    }
}

vector<pair<int, int>> stringErrors;

void checkStringErrors(const vector<string>& lines) {
    stringErrors.clear();
    bool inString = false;
    int stringStartLine = -1;
    int stringStartPos = -1;

    for (size_t i = 0; i < lines.size(); i++) {
        const string& line = lines[i];
        for (size_t j = 0; j < line.size(); j++) {
            char c = line[j];

            if (c == '"') {
                if (!inString) {
                    inString = true;
                    stringStartLine = i;
                    stringStartPos = j;
                } else {
                    inString = false;
                }
            }
        }

        if (inString) {
            stringErrors.push_back({stringStartLine + 1, stringStartPos + 1});
        }
    }


    if (inString) {
        stringErrors.push_back({stringStartLine + 1, stringStartPos + 1});
    }
}

const vector<string> validOperators = {
        "+", "-", "*", "/", "%",
        "==", "!=", "<", ">", "<=", ">=",
        "&&", "||", "!", "++", "--",
        "+=", "-=", "*=", "%=",
        "&=", "|=", "^=", "<<", ">>",
        "<<=", ">>=", "?", ":", "::",
        "->", ".*", "->*"
};
struct OperatorError {
    int line;
    string op;
};
vector<OperatorError> operatorErrors;

void checkInvalidOperators(const vector<string>& lines) {
    operatorErrors.clear();
    regex operatorRegex(R"((\+\+|\-\-|\+=|\-=|\*=|==|!=|<=|>=|\&\&|\|\||<<|>>|<<=|>>=|->|\:\:|\?|\:|\+|\-|\*|\/|%|<|>|&|\||\^|!|=){2,})");

    for (size_t i = 0; i < lines.size(); i++) {
        string line = lines[i];

        size_t commentPos = line.find("//");
        if (commentPos != string::npos) {
            line = line.substr(0, commentPos);
        }

        smatch match;
        while (regex_search(line, match, operatorRegex)) {
            string op = match.str();
            if (find(validOperators.begin(), validOperators.end(), op) == validOperators.end()) {
                operatorErrors.push_back({(int)i + 1, op});
            }
            line = match.suffix().str();
        }
    }
}

vector<string> checkAllErrors(const vector<string>& lines) {
    vector<string> errors;

    cout << "Checking for empty input..." << endl;
    if (lines.empty()) {
        return {"Error: No input code provided!"};
    }

    cout << "Checking unclosed comments..." << endl;
    checkUnclosedComments(lines);
    if (!unclosedCommentErrors.empty()) {
        errors.emplace_back("Error: Unclosed multi-line comment detected!");
        for (const auto& error : unclosedCommentErrors) {
            if (error.first >= 0)
                errors.emplace_back("Line " + to_string(error.first) + ": Comment started here");
        }
    }

    cout << "Checking string errors..." << endl;
    checkStringErrors(lines);
    if (!stringErrors.empty()) {
        errors.emplace_back("Error: Unclosed string detected!");
        for (const auto& error : stringErrors) {
            if (error.first >= 0)
                errors.emplace_back("Line " + to_string(error.first) + ": Unclosed string started here");
        }
    }

    cout << "Checking bracket balance..." << endl;
    checkBracketBalance(lines);
    if (!bracketErrors.empty()) {
        errors.emplace_back("Error: Mismatched brackets detected!");
        for (const auto& error : bracketErrors) {
            if (error.first >= 0)
                errors.emplace_back("Line " + to_string(error.first + 1) + ": Mismatched bracket");
        }
    }

    cout << "Checking missing semicolons..." << endl;
    if (!checkMissingSemicolons(lines)) {
        errors.emplace_back("Error: Missing semicolons detected!");
        for (const auto& error : missingSemicolonErrors) {
            if (!error.second.empty())
                errors.push_back("Line " + to_string(error.first) + ": " + error.second);
        }
    }

    cout << "Checking for invalid keywords..." << endl;
    checkForInvalidKeywords(lines);
    if (!keywordErrors.empty()) {
        errors.emplace_back("Error: Similar or misspelled keywords detected!");
        for (const auto& error : keywordErrors) {
            string suggestion = findSimilarKeyword(error.second);
            if (!suggestion.empty()) {
                errors.push_back("Line " + to_string(error.first) + ": Did you mean '" + suggestion + "' instead of '" + error.second + "'?");
            }
        }
    }

    cout << "Checking for undefined variables..." << endl;
    checkForUndefinedVariables(lines);
    if (!undefinedVariableErrors.empty()) {
        errors.emplace_back("Error: Undefined variables detected!");
        for (const auto& error : undefinedVariableErrors) {
            if (!error.second.empty())
                errors.emplace_back("Line " + to_string(error.first) + ": Undefined variable '" + error.second + "'");
        }
    }
    extractFunctionDefinitions(lines);
    vector<pair<int, string>> parameterErrors = checkParameterCompatibility(lines);
    if (!parameterErrors.empty()) {
        errors.emplace_back("Error: Parameter count mismatch detected!");
        for (const auto& error : parameterErrors) {
            errors.push_back("Line " + to_string(error.first) + ": " + error.second);
        }
    }

    cout << "Checking include statements..." << endl;
    if (!hasIncludeIostream(lines) && usesCinOrCout(lines) && !hasIncludeBits(lines)) {
        errors.emplace_back("Error: You must include <iostream> or <bits/c++std> to use cin and cout.");
    }
    if (!hasIncludeCmath(lines) && (usesceil(lines) || usespow(lines) || usessin(lines) || usescos(lines) || usesexp(lines) || usestan(lines) || usesfloor(lines) || useslog(lines) || usessqrt(lines)) && !hasIncludeBits(lines)) {
        errors.emplace_back("Error: You must include <cmath> or <bits/c++std> to use math functions.");
    }
    cout << "Checking invalid operators..." << endl;
    checkInvalidOperators(lines);
    if (!operatorErrors.empty()) {
        errors.emplace_back("Error: Invalid operators detected!");
        for (const auto& error : operatorErrors) {
            errors.push_back("Line " + to_string(error.line) +
                             ": Invalid operator '" + error.op + "'");
        }
    }


    cout << "Error checking completed." << endl;
    return errors;
}
void handleCopy(const vector<string>& lines, int startSelection, int endSelection, int selectionStartX, int selectionEndX) {
    if (startSelection == -1 || endSelection == -1) return;

    int startLine = min(startSelection, endSelection);
    int endLine = max(startSelection, endSelection);
    int startCol = min(selectionStartX, selectionEndX);
    int endCol = max(selectionStartX, selectionEndX);

    string selectedText;
    for (int i = startLine; i <= endLine; ++i) {
        int lineStart = (i == startLine) ? startCol : 0;
        int lineEnd = (i == endLine) ? endCol : lines[i].size();
        selectedText += lines[i].substr(lineStart, lineEnd - lineStart);
        if (i < endLine) selectedText += "\n";
    }

    copyToClipboard(selectedText);
}

void handlePaste(vector<string>& lines, int& currentLine, int& cursorPos) {
    char* clipboardText = SDL_GetClipboardText();
    if (!clipboardText) return;

    string textToPaste = clipboardText;
    SDL_free(clipboardText);

    // Save each character of the pasted text as a separate change
    for (size_t i = 0; i < textToPaste.size(); ++i) {
        saveChange(currentLine, cursorPos + i, textToPaste[i], true);
    }

    vector<string> newLines;
    size_t start = 0;
    size_t end = textToPaste.find('\n');
    while (end != string::npos) {
        newLines.push_back(textToPaste.substr(start, end - start));
        start = end + 1;
        end = textToPaste.find('\n', start);
    }
    newLines.push_back(textToPaste.substr(start));

    if (newLines.size() == 1) {
        lines[currentLine].insert(cursorPos, newLines[0]);
        cursorPos += newLines[0].size();
    } else {
        string remainder = lines[currentLine].substr(cursorPos);
        lines[currentLine] = lines[currentLine].substr(0, cursorPos) + newLines[0];
        for (size_t i = 1; i < newLines.size(); i++) {
            lines.insert(lines.begin() + currentLine + i, newLines[i]);
        }
        lines.insert(lines.begin() + currentLine + newLines.size(), remainder);
        currentLine += newLines.size() - 1;
        cursorPos = newLines.back().size();
    }
}
string  trimSpaces(string str) {
    str.erase(remove_if(str.begin(), str.end(), ::isspace), str.end());
    return str;
}

string detectIfElseChains(const vector<string>& codeLines) {
    int ifElseCount = 0;
    for (const string& line : codeLines) {
        string trimmedLine = trimSpaces(line);
        bool isIf = (trimmedLine.find("if") != string::npos);
        bool isElseIf = (trimmedLine.find("else if") != string::npos) ||
                        (trimmedLine.find("elseif") != string::npos);
        if (isIf || isElseIf) {
            ifElseCount++;cout<<ifElseCount<<endl;
        }
        if (ifElseCount > 2) {
            return "Suggestion: Consider using switch-case instead of multiple if-else statements";
        }
    }
    return "";
}

string detectAppsat(const vector<string>& codeLines) {
    map<vector<string>, int> blockCounts;
    size_t blockSize = 3;

    for (size_t i = 0; i + blockSize <= codeLines.size(); i++) {
        vector<string> tempBlock;
        for (size_t j = 0; j < blockSize; j++) {
            tempBlock.push_back(codeLines[i + j]);
        }
        blockCounts[tempBlock]++;
    }

    for (const auto& item : blockCounts) {
        if (item.second >= 2) {
            return "Suggestion: Consider using loops to avoid repetitive code blocks";
        }
    }
    return "";
}

int main(int argc, char* argv[]) {
    bool showSuggestions = false;
    Uint32 suggestionStartTime = 0;
    const Uint32 SUGGESTION_DISPLAY_TIME = 5000;
    vector<string> suggestions;
    bool showOperatorError = false;
    Uint32 operatorErrorStartTime = 0;
    vector<string> operatorErrors;
    bool showError2 = false ;
    Uint32 errorStartTime2 = 0;
    const Uint32 ERROR_DISPLAY_TIME2 = 5000;
    bool showUnclosedCommentError = false;
    Uint32 unclosedCommentErrorStartTime = 0;
    const Uint32 UNCLOSED_COMMENT_DISPLAY_TIME = 5000;
    bool inMultiLineString = false;
    bool inMultiLineComment = false;
    bool showStringErrors = false;
    Uint32 stringErrorStartTime = 0;
    const Uint32 STRING_ERROR_DISPLAY_TIME = 5000;
    bool showUndefinedVariableErrors = false;
    Uint32 undefinedVariableErrorStartTime = 0;
    const Uint32 UNDEFINED_VARIABLE_ERROR_DISPLAY_TIME = 5000;
    bool showBracketErrors = false;
    Uint32 bracketErrorStartTime = 0;
    const Uint32 BRACKET_ERROR_DISPLAY_TIME = 5000;
    bool showKeywordErrors = false;
    Uint32 keywordErrorStartTime = 0;
    const Uint32 KEYWORD_ERROR_DISPLAY_TIME = 5000;
    bool showerror1 =false ;
    bool isJumpingToLine = false;
    string jumpLineInput = "";
    string address_of_file="";
    bool is_address=false;
    int startSelection = -1 ;
    int endSelection = -1 ;
    int selectionStartX = -1, selectionEndX = -1;
    int activeSquareIndex = 0;
    bool n_p =false ;
    int i_ = 0 ;
    bool dark_mood=false;
    color tab={255,255,255};
    color screen={255,255,255};
    color color_menu;
    color_menu.r=100;
    color_menu.g=200;
    color_menu.b=0;
    color g={255,255,255};
    color file={255,255,255,};
    color edit={255,255,255};
    color save={90,90,90};
    color file_s={229, 192, 123};
    SDL_Color menu={0,0,0,255};
    SDL_Color g_c={255,255,255,0};
    SDL_Color file_c={255,255,255,0};
    SDL_Color edit_c={255,255,255,255};
    bool showMissingSemicolonErrors = false;
    Uint32 missingSemicolonErrorStartTime = 0;
    const Uint32 MISSING_SEMICOLON_ERROR_DISPLAY_TIME = 5000;
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << endl;
        return -1;
    }

    // Initialize SDL_ttf
    if (TTF_Init() == -1) {
        cerr << "TTF could not initialize! TTF_Error: " << TTF_GetError() << endl;
        SDL_Quit();
        return -1;
    }

    // Create window
    SDL_Window* window = SDL_CreateWindow("SDL Text Editor",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          SCREEN_WIDTH,
                                          SCREEN_HEIGHT,
                                          SDL_WINDOW_SHOWN);
    if (!window) {
        cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << endl;
        TTF_Quit();
        SDL_Quit();
        return -1;
    }

    // Create renderer
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << endl;
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return -1;
    }

    // Load font
    TTF_Font* font = TTF_OpenFont(R"(C:\Windows\Fonts\consola.ttf)", 22); // Replace with the path to your .ttf font
    TTF_Font* font1 = TTF_OpenFont(R"(C:\Windows\Fonts\consola.ttf)", 10);
    if (!font) {
        cerr << "Failed to load font! TTF_Error: " << TTF_GetError() << endl;
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return -1;
    }
    vector<string> errors;
    vector<string> lines = {""}; // Holds multiple lines of text
    int currentLine = 0; // Track the current line being edited
    int cursorPos = 0; // Track the cursor position within the current line
    int scrollOffset = 0; // Keeps track of scrolling
    const int LINE_HEIGHT = TTF_FontHeight(font); // Height of each line

    // Timer for cursor blinking
    Uint32 lastCursorToggle = SDL_GetTicks();
    bool cursorVisible = true;
    const Uint32 CURSOR_BLINK_INTERVAL = 500; // 500 ms for blinking

    SDL_Event e;
    bool quit = false;

    while (!quit) {
        // Handle cursor blinking
        Uint32 currentTime = SDL_GetTicks();
        if (currentTime > lastCursorToggle + CURSOR_BLINK_INTERVAL) {
            cursorVisible = !cursorVisible;
            lastCursorToggle = currentTime;
        }

        // Event loop
        while (SDL_PollEvent(&e) != 0) {

            if (e.button.button) {
                if (e.button.x > 10 && e.button.x < 110 && e.button.y > 10 && e.button.y < 40) {
                    if(!dark_mood&&color_menu.r!=255){color_menu={255,255,255};
                        g ={250,150,0};
                        file={255,255,255};
                        menu={255,255,255,255};
                        g_c={0,0,0,255};
                        file_c={255,255,255,255};}
                    if(dark_mood&&color_menu.r!=0){color_menu={0,0,0};
                        g ={250,150,0};
                        file={0,0,0};
                        menu={0,0,0,255};
                        g_c={255,255,255,255};
                        file_c={0,0,0,255};}
                }
                if(e.button.x > 110 && e.button.x < 160 && e.button.y > 10 && e.button.y < 40){
                    if(!dark_mood&&g.g!=255){g={255,255,255};
                        file={250,100,100};
                        menu={255,255,255,255};
                        g_c={255,255,255,255};
                        file_c={0,0,0,255};}

                    if(dark_mood&&g.g!=0){g={0,0,0};
                        file={250,100,100};
                        menu={0,0,0,255};
                        g_c={0,0,0,255};
                        file_c={255,255,255,255};}
                }
                if(((e.button.x > 580 && e.button.x < 635 && e.button.y > 10 && e.button.y < 40)||(e.button.x > 320 && e.button.x < 375 && e.button.y > 40 && e.button.y < 70))){
                    if(activeSquareIndex==0){ continue;}
                    activeSquareIndex=0;
                    lines = loadFromFile(projectNames[0]);
                }
                if(((e.button.x > 720 && e.button.x < 775 && e.button.y > 10 && e.button.y < 40)||(e.button.x > 320 && e.button.x < 375 && e.button.y > 40 && e.button.y < 70))){
                    is_address=true;
                    if(!dark_mood&&(file.g!=255||edit.g!=255)){ color_menu={100,200,0};
                        g={255,255,255};
                        file={255,255,255};
                        menu={0,0,0,255};
                        edit={255,255,255};
                        g_c={255,255,255,255};
                        file_c={255,255,255,255};
                        edit_c={255,255,255,255};}
                    if(dark_mood&&(file.g!=0||edit.g!=0)){ color_menu={100,200,0};
                        g={0,0,0};
                        file={0,0,0};
                        menu={255,255,255,255};
                        edit={0,0,0};
                        g_c={0,0,0,255};
                        file_c={0,0,0,255};
                        edit_c={0,0,0,255};}
                }
                if(((e.button.x > 650 && e.button.x < 705 && e.button.y > 10 && e.button.y < 40)||(e.button.x > 320 && e.button.x < 375 && e.button.y > 40 && e.button.y < 70))){
                    if(!dark_mood&&(file.g!=255||edit.g!=255)){ color_menu={100,200,0};
                        g={255,255,255};
                        file={255,255,255};
                        menu={0,0,0,255};
                        edit={255,255,255};
                        g_c={255,255,255,255};
                        file_c={255,255,255,255};
                        edit_c={255,255,255,255};}
                    if(dark_mood&&(file.g!=0||edit.g!=0)){ color_menu={100,200,0};
                        g={0,0,0};
                        file={0,0,0};
                        menu={255,255,255,255};
                        edit={0,0,0};
                        g_c={0,0,0,255};
                        file_c={0,0,0,255};
                        edit_c={0,0,0,255};}
                }
                if(e.button.x > 180 && e.button.x < 230 && e.button.y > 10 && e.button.y < 40) {
                    if (!dark_mood&&g.g!=255) {
                        g = {255, 255, 255};
                        file = {255, 255, 255};
                        menu = {255, 255, 255, 255};
                        edit = {250, 100, 100};
                        g_c = {255, 255, 255, 255};
                        file_c = {255, 255, 255, 255};
                        edit_c = {0, 0, 0, 255};
                    }
                    if (dark_mood&&g.g!=0) {
                        g = {0, 0, 0};
                        file = {0, 0, 0};
                        menu = {0, 0, 0, 255};
                        edit = {250, 100, 100};
                        g_c = {0, 0, 0, 255};
                        file_c = {0, 0, 0, 255};
                        edit_c = {255, 255, 255, 255};
                    }
                }

                if(e.button.x > 250 && e.button.x < 305 && e.button.y > 10 && e.button.y < 40) {
                    if (!dark_mood&&g.g!=255) {
                        dark_mood = true;
                        tab={0,0,0};
                        screen = {0, 0, 0};
                        color_menu={100,200,0};
                        g={0,0,0};
                        file={0,0,0};
                        menu={255,255,255,255};
                        edit={0,0,0};
                        g_c={0,0,0,255};
                        file_c={0,0,0,255};
                        edit_c={0,0,0,255};
                    }
                    if (dark_mood&&g.g!=0) {
                        dark_mood = false;
                        tab={255,255,255};
                        screen = {255, 255, 255};
                        color_menu={100,200,0};
                        g={255,255,255};
                        file={255,255,255};
                        menu={0,0,0,255};
                        edit={255,255,255};
                        g_c={255,255,255,255};
                        file_c={255,255,255,255};
                        edit_c={255,255,255,255};
                    }
                }
                if (e.button.x > 390 && e.button.x < 440 && e.button.y > 10 && e.button.y < 40) {

                    checkInvalidOperators(lines);
                    checkUnclosedComments(lines);
                    checkStringErrors(lines);
                    checkBracketBalance(lines);
                    checkMissingSemicolons(lines);
                    checkForInvalidKeywords(lines);
                    checkForUndefinedVariables(lines);

                    errors = checkAllErrors(lines);

                    if (!operatorErrors.empty()) {
                        errors.insert(errors.end(), operatorErrors.begin(), operatorErrors.end());
                    }

                    if (!errors.empty()) {
                        showError2 = true;
                        errorStartTime = SDL_GetTicks();
                    } else {
                        saveToFile_c(lines, "output.cpp");
                        if (compile("output.cpp")) {
                            cout << "Compilation successful!" << endl;
                            run_in_another_window("output");
                        } else {
                            cerr << "Compilation failed!" << endl;
                        }
                    }

                    if (!hasIncludeIostream(lines) && usesCinOrCout(lines) && !hasIncludeBits(lines)) {
                        showError = true;
                        errorStartTime = SDL_GetTicks();
                    }
                    if (!hasIncludeCmath(lines) && (usesceil(lines) || usespow(lines) || usessin(lines) || usescos(lines) || usesexp(lines) || usestan(lines) || usesfloor(lines) || useslog(lines) || usessqrt(lines)) && !hasIncludeBits(lines)) {
                        showError1 = true;
                        errorStartTime = SDL_GetTicks();
                    }
                }

                if (e.button.x > 320 && e.button.x < 375 && e.button.y > 10 && e.button.y < 40) {

                    errors = checkAllErrors(lines);
                    suggestions.clear();
                    string suggestion1 = detectIfElseChains(lines);
                    if (!suggestion1.empty()) suggestions.push_back(suggestion1);
                    string suggestion2 = detectAppsat(lines);
                    if (!suggestion2.empty()) suggestions.push_back(suggestion2);

                    if (!suggestions.empty()) {
                        showSuggestions = true;
                        suggestionStartTime = SDL_GetTicks();
                    }
                    if (!errors.empty()) {

                        errorStartTime = SDL_GetTicks();
                        showError2 = true;
                    }
                }
                else if (e.type == SDL_MOUSEBUTTONDOWN) {
                    int mouseX, mouseY;
                    SDL_GetMouseState(&mouseX, &mouseY);

                    for (int i1 = 0; i1 < projectNames.size(); i1++) {
                        if (mouseX > yellowSquares[i1].x && mouseX < yellowSquares[i1].x+ yellowSquares[i1].width &&
                            mouseY > yellowSquares[i1].y && mouseY <yellowSquares[i1].y + yellowSquares[i1].height&&i1==0) {
                            activeSquareIndex = i1 ;
                            cout<<projectNames[i1]<< endl;
                            lines = loadFromFile(projectNames[i1]);
                            break;
                        }
                        else if (mouseX > yellowSquares[i1].x && mouseX < yellowSquares[i1].x+ yellowSquares[i1].width &&
                                 mouseY > yellowSquares[i1].y && mouseY <yellowSquares[i1].y + yellowSquares[i1].height&&i1!=projectNames.size()-1) {
                            activeSquareIndex = i1+1 ;
                            cout<<projectNames[i1]<< endl;
                            lines = loadFromFile(projectNames[i1+1]);
                            break;
                        }
                        else if (mouseX > yellowSquares[i1].x && mouseX < yellowSquares[i1].x+ yellowSquares[i1].width &&
                                 mouseY > yellowSquares[i1].y && mouseY <yellowSquares[i1].y + yellowSquares[i1].height&&i1==projectNames.size()-1) {
                            activeSquareIndex = i1 ;
                            cout<<projectNames[i1]<< endl;
                            lines = loadFromFile(projectNames[i1]);
                            break;
                        }
                    }
                }

                if (e.button.x > 440 && e.button.x < 495 && e.button.y > 10 && e.button.y < 40) {
                    n_p = true;
                    if(i_==0){
                        string filename = "project_" + to_string(i_) + ".txt";
                        cout<< filename<<endl;
                        newProject(lines, currentLine, cursorPos, scrollOffset, filename);
                        YellowSquare newSquare;
                        newSquare.x = 10;
                        newSquare.y = 75 + i_ * 30;
                        newSquare.width = 15;
                        newSquare.height = 15;
                        yellowSquares.push_back(newSquare);
                        newSquare.filename = filename;
                        yellowSquares.push_back(newSquare);
                        projectNames.push_back(filename);
                        if (!isTyping) {
                            isTyping = true;
                            if (inputLines.size() <= currentInputLine) {
                                inputLines.push_back("");
                            }
                        }
                        i_++;

                    }
                    activeSquareIndex=i_;
                    string filename = "project_" + to_string(i_) + ".txt";
                    cout<<filename<<endl;
                    newProject(lines, currentLine, cursorPos, scrollOffset, filename);
                    YellowSquare newSquare;
                    newSquare.x = 10;
                    newSquare.y = 75 + i_ * 30;
                    newSquare.width = 15;
                    newSquare.height = 15;
                    yellowSquares.push_back(newSquare);
                    newSquare.filename = filename;
                    yellowSquares.push_back(newSquare);
                    projectNames.push_back(filename);
                    if (!isTyping) {
                        isTyping = true;
                        if (inputLines.size() <= currentInputLine) {
                            inputLines.push_back("");
                        }
                    }
                    i_++;
                }

                if (e.button.x > 510 && e.button.x < 565 && e.button.y > 10 && e.button.y < 40) {
                    saveToFile(lines, projectNames[activeSquareIndex]);
                }
                if (e.button.x > 180 && e.button.x < 235 && e.button.y > 40 && e.button.y < 70){
                    undoChange(lines, currentLine, cursorPos);
                }
                if (e.button.x > 250 && e.button.x < 305 && e.button.y > 40 && e.button.y < 70) {
                    redoChange(lines, currentLine, cursorPos);
                }


            }
            if (e.button.x >200&&e.button.y>66) {
                if (e.type == SDL_MOUSEBUTTONDOWN) {
                    int mouseX, mouseY;
                    SDL_GetMouseState(&mouseX, &mouseY);

                    startSelection = (mouseY - 70) / 22;
                    selectionStartX = mouseX / 12 - 200/12;
                    endSelection = startSelection;
                    selectionEndX = selectionStartX;
                }

                if (e.type == SDL_MOUSEMOTION && startSelection != -1) {
                    int mouseX, mouseY;
                    SDL_GetMouseState(&mouseX, &mouseY);
                    endSelection = (mouseY - 70) / 22;

                    selectionEndX = mouseX / 12 - 200/12;
                }

                if (e.type == SDL_MOUSEBUTTONUP) {
                    startSelection = -1;
                    endSelection = -1;
                    selectionEndX = -1;
                    selectionStartX = -1;

                }
            }
            if (e.type == SDL_QUIT) {
                quit = true;
            }
            else if (e.type == SDL_MOUSEWHEEL) {
                // Handle scroll
                if (e.wheel.y > 0) { // Scroll up
                    scrollOffset = std::max(0, scrollOffset - LINE_HEIGHT);
                } else if (e.wheel.y < 0) { // Scroll down
                    scrollOffset += LINE_HEIGHT;
                }
            } else if (e.type == SDL_KEYDOWN) {
                if ((e.key.keysym.mod & KMOD_CTRL) && e.key.keysym.sym == SDLK_v) {
                    handlePaste(lines, currentLine, cursorPos);
                }
                if (e.key.keysym.sym == SDLK_BACKSPACE&&!isJumpingToLine&&!is_address) {
                    if (currentLine > -1&&!isTyping) {
                        if (cursorPos > 0) {
                            lines[currentLine].erase(cursorPos - 1, 1);
                            cursorPos--;
                            char removedChar = lines[currentLine][cursorPos - 1];
                            saveChange(currentLine, cursorPos - 1, removedChar, false);
                        } else if (currentLine > 0) {
                            currentLine--;
                            cursorPos = lines[currentLine].size();
                        }
                    }
                    if(isTyping){
                        if (!inputLines[currentInputLine].empty()) {
                            inputLines[currentInputLine].pop_back();
                        }
                        if(is_address){
                            if (!address_of_file.empty()) {
                                address_of_file.clear();
                            }
                        }
                    }
                    // Ensure there's always at least one line
                    if (lines.empty()) {
                        lines.push_back("");
                        currentLine = 0;
                        cursorPos = 0;
                    }
                } else if (e.key.keysym.sym == SDLK_RETURN&&!isJumpingToLine) {
                    if (cursorPos <= lines[currentLine].size()&&!isTyping) {
                        string remainder = lines[currentLine].substr(cursorPos);
                        lines[currentLine] = lines[currentLine].substr(0, cursorPos);
                        lines.insert(lines.begin() + currentLine + 1, remainder);
                        currentLine++;
                        cursorPos = 0;
                        ensureLastLineVisible(currentLine, scrollOffset, SCREEN_HEIGHT, LINE_HEIGHT, lines.size());
                    }
                    if(isTyping){
                        string projectName = trim(inputLines[0]);
                        if (!projectName.empty()) {
                            string filename = projectName + ".txt";
                            newProject(lines, currentLine, cursorPos, scrollOffset, filename);
                        }
                        isTyping = false;
                        currentInputLine++;
                    }
                    if(is_address){
                        saveToFile(lines,address_of_file);
                        is_address=false ;
                        address_of_file="";
                    }
                }else if ((e.key.keysym.mod & KMOD_CTRL) && e.key.keysym.sym == SDLK_z) {
                    undoChange(lines, currentLine, cursorPos);
                }else if (e.key.keysym.sym == SDLK_TAB) {
                    // Add spaces for tab
                    lines[currentLine].insert(cursorPos, "    ");
                    cursorPos += 4;
                } else if (e.key.keysym.sym == SDLK_LEFT) {
                    // Move cursor left
                    if (cursorPos > 1) {
                        cursorPos--;
                    } else if (currentLine > 0) {
                        currentLine--;
                        cursorPos = lines[currentLine].size();
                    }
                } else if (e.key.keysym.sym == SDLK_RIGHT) {
                    // Move cursor right
                    if (cursorPos < lines[currentLine].size()) {
                        cursorPos++;
                    } else if (currentLine < lines.size() - 1) {
                        currentLine++;
                        cursorPos = 0;
                    }
                } else if (e.key.keysym.sym == SDLK_UP) {
                    // Move cursor up
                    if (currentLine > 0) {
                        currentLine--;
                        cursorPos = min(cursorPos, (int) lines[currentLine].size());
                        ensureLastLineVisible(currentLine, scrollOffset, SCREEN_HEIGHT, LINE_HEIGHT, lines.size());
                    }
                } else if (e.key.keysym.sym == SDLK_DOWN) {
                    if (currentLine < lines.size() - 1) {
                        currentLine++;
                        cursorPos = min(cursorPos, (int) lines[currentLine].size());
                        ensureLastLineVisible(currentLine, scrollOffset, SCREEN_HEIGHT, LINE_HEIGHT, lines.size());
                    }
                }
            }
            else if (e.type == SDL_TEXTINPUT ) {

                if (e.text.text && !isTyping&&!isJumpingToLine&&!is_address) {
                    if (e.text.text[0] == '(' || e.text.text[0] == '{' || e.text.text[0] == '[') {

                        char openBracket = e.text.text[0];
                        char closeBracket;

                        if (openBracket == '(') closeBracket = ')';
                        else if (openBracket == '{') closeBracket = '}';
                        else if (openBracket == '[') closeBracket = ']';

                        saveChange(currentLine, cursorPos, openBracket, true);
                        lines[currentLine].insert(cursorPos, 1, openBracket);
                        cursorPos++;
                        saveChange(currentLine, cursorPos, closeBracket, true);
                        lines[currentLine].insert(cursorPos, 1, closeBracket);
                        cursorPos--;
                    } else {
                        saveChange(currentLine, cursorPos, e.text.text[0], true);
                        lines[currentLine].insert(cursorPos, e.text.text);
                        cursorPos += strlen(e.text.text);
                    }
                    ensureLastLineVisible(currentLine, scrollOffset, SCREEN_HEIGHT, LINE_HEIGHT, lines.size());
                }
                if (isTyping) {
                    inputLines[currentInputLine] += e.text.text;
                }
                if(isJumpingToLine){
                    jumpLineInput +=e.text.text ;
                }
            }else if (e.key.keysym.sym == SDLK_KP_ENTER&&!isJumpingToLine) {
                if (cursorPos <= lines[currentLine].size()&&!isTyping) {
                    string remainder = lines[currentLine].substr(cursorPos);
                    lines[currentLine] = lines[currentLine].substr(0, cursorPos);
                    lines.insert(lines.begin() + currentLine + 1, remainder);
                    currentLine++;
                    cursorPos = 0;
                    ensureLastLineVisible(currentLine, scrollOffset, SCREEN_HEIGHT, LINE_HEIGHT, lines.size());
                }
                if(isTyping){
                    isTyping = false;
                    currentInputLine++;

                }

            }
            if (e.key.keysym.sym == SDLK_c && SDL_GetModState() & KMOD_CTRL) {
                handleCopy(lines, startSelection, endSelection, selectionStartX, selectionEndX);
            }
            else if (e.key.keysym.sym == SDLK_x && (e.key.keysym.mod & KMOD_CTRL)) {
                if (startSelection != -1 && endSelection != -1) {
                    int startLine = min(startSelection, endSelection);
                    int endLine = max(startSelection, endSelection);
                    int startCol = min(selectionStartX, selectionEndX);
                    int endCol = max(selectionStartX, selectionEndX);

                    startLine = max(0, min(startLine, (int)lines.size()-1));
                    endLine = max(0, min(endLine, (int)lines.size()-1));
                    startCol = max(0, min(startCol, (int)lines[startLine].size()));
                    endCol = max(0, min(endCol, (int)lines[endLine].size()));

                    string selectedText;
                    vector<string> newLines;

                    Change cutChange;
                    cutChange.line = startLine;
                    cutChange.pos = startCol;
                    cutChange.added = false;

                    if (startLine == endLine) {
                        selectedText = lines[startLine].substr(startCol, endCol - startCol);
                        lines[startLine].erase(startCol, endCol - startCol);
                    } else {

                        selectedText = lines[startLine].substr(startCol) + "\n";
                        string firstPart = lines[startLine].substr(0, startCol);

                        for (int i = startLine + 1; i < endLine; i++) {
                            selectedText += lines[i] + "\n";
                        }
                        selectedText += lines[endLine].substr(0, endCol);
                        string lastPart = lines[endLine].substr(endCol);

                        newLines.push_back(firstPart + lastPart);
                        for (int i = endLine + 1; i < lines.size(); i++) {
                            newLines.push_back(lines[i]);
                        }

                        lines.resize(startLine);
                        lines.insert(lines.end(), newLines.begin(), newLines.end());
                    }

                    cutChange.text = selectedText;
                    changes.push(cutChange);

                    copyToClipboard(selectedText);

                    currentLine = startLine;
                    cursorPos = startCol;
                    startSelection = endSelection = -1;
                }
            }
            else if ((e.key.keysym.mod & KMOD_CTRL) && e.key.keysym.sym == SDLK_a) {
                // Select all text ignoring empty lines at end
                if (!lines.empty()) {
                    startSelection = 0;
                    endSelection = findLastNonEmptyLine(lines);
                    selectionStartX = 0;
                    selectionEndX = lines[endSelection].size();
                }
            }
            else if ((e.key.keysym.mod & KMOD_CTRL) && e.key.keysym.sym == SDLK_s) {

                saveToFile(lines, projectNames[activeSquareIndex]);
            }
            else if ((e.key.keysym.mod & KMOD_CTRL) && e.key.keysym.sym == SDLK_g&&!isJumpingToLine) {
                isJumpingToLine = true;
                jumpLineInput.clear();
            }
            if (isJumpingToLine) {
                if (e.key.keysym.sym == SDLK_RETURN) {
                    if (!jumpLineInput.empty()) {
                        int targetLine = stoi(jumpLineInput) - 1;
                        if (targetLine >= 0 && targetLine < lines.size()) {
                            currentLine = targetLine;
                            cursorPos = 0;
                            ensureLastLineVisible(currentLine, scrollOffset, SCREEN_HEIGHT, LINE_HEIGHT, lines.size());
                        }
                    }
                    isJumpingToLine = false;
                    jumpLineInput.clear();
                }
                else if (e.key.keysym.sym == SDLK_ESCAPE) {
                    isJumpingToLine = false;
                    jumpLineInput.clear();
                } else if (e.key.keysym.sym == SDLK_BACKSPACE && !jumpLineInput.empty()) {
                    jumpLineInput.pop_back();
                }
            }
            if (is_address) {
                if (e.type == SDL_KEYDOWN) {
                    if (e.key.keysym.sym == SDLK_RETURN) {
                        saveToFile(lines, address_of_file);
                        is_address = false;
                        address_of_file= "";
                    } else if (e.key.keysym.sym == SDLK_ESCAPE) {
                        is_address = false;
                        address_of_file = "";
                    } else if (e.key.keysym.sym == SDLK_BACKSPACE && !address_of_file.empty()) {
                        address_of_file.pop_back();
                    }
                } else if (e.type == SDL_TEXTINPUT) {

                    address_of_file += e.text.text;
                }
            }


            // Clear screen
            SDL_SetRenderDrawColor(renderer, screen.r, screen.g, screen.b, 255);
            SDL_RenderClear(renderer);


            int y = 70 - scrollOffset; // Start rendering based on the scroll offset

            for (size_t i = 0; i < lines.size(); ++i) {
                if (y + LINE_HEIGHT > 70 && y < SCREEN_HEIGHT) { // Render only visible lines
                    if (lines[i].empty()) {
                        lines[i] = " "; // Show cursor on the current line
                    }

                    renderLineWithColors(renderer, font, lines[i], 200, y, dark_mood, inMultiLineString, inMultiLineComment);

                    if (i == currentLine) {
                        int cursorX = 0;
                        if (cursorPos > 0) {
                            TTF_SizeText(font, lines[i].substr(0, cursorPos).c_str(), &cursorX, nullptr);
                        }
                        cursorX+=200;
                        if (!dark_mood) {
                            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                        } else {
                            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                        }
                        SDL_RenderDrawLine(renderer, cursorX, y, cursorX, y + LINE_HEIGHT);
                    }
                }
                y += LINE_HEIGHT;
            }
            color file_m ={200,200,200};
            draw_s(renderer, 0, 70, 195, 30+i_*15,file_m,"",menu);
            int startY = 75;
            for (size_t i = 0; i < inputLines.size(); i++) {
                if(!dark_mood)renderText(renderer, font, inputLines[i], 30, startY + (i * 30), {0, 0, 0, 255});
                else{renderText(renderer, font, inputLines[i], 30, startY + (i * 30), {255, 255, 255, 255});}
            }
            if (showError && SDL_GetTicks() - errorStartTime >= ERROR_DISPLAY_TIME) {
                showError = false;
            }
            if (showError1 && SDL_GetTicks() - errorStartTime >= ERROR_DISPLAY_TIME) {
                showError1 = false;
            }

            if (isTyping) {
                int cursorX = 30 + getTextWidth(font, inputLines[currentInputLine]);
                if(!dark_mood)SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                else{SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);}
                SDL_RenderDrawLine(renderer, cursorX, startY + (currentInputLine * 30), cursorX, startY + (currentInputLine * 30) + 20);
            }

            if(!dark_mood)draw_s(renderer, 0, 0, 1000, 40,tab,"",menu);
            if (n_p){
                SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
                for (int j =0;j<yellowSquares.size()/2;j+=1) {
                    draw_s(renderer,yellowSquares[j].x,yellowSquares[j].y,yellowSquares[j].width,yellowSquares[j].height,file_s,"",menu);

                }}
            draw_s(renderer, 0, 0, 1000, 70,tab,"",menu);
            draw_s(renderer, 10, 10, 100, 30, color_menu,"menu",menu);
            draw_s(renderer,110,10,55,30,g,"file",g_c);
            draw_s(renderer,180,10,55,30,g,"edit",g_c);
            draw_s(renderer,250,10,55,30,g,"view",g_c);
            draw_s(renderer,320,10,55,30,g,"Debug & Compile",g_c);
            draw_s(renderer,390,10,50,30,g,"Run",g_c);
            draw_s(renderer,180,40,55,30,edit,"Undo",edit_c);
            draw_s(renderer,250,40,55,30,edit,"Redo",edit_c);
            draw_s(renderer,320,40,55,30,edit,"Exit ",edit_c);
            draw_s(renderer,440,10,55,30,file,"Project New",file_c);
            draw_s(renderer,510,10,55,30,file,"Project Save",file_c);
            draw_s(renderer,580,10,55,30,file,"Exit ",file_c);
            draw_s(renderer,650,10,55,30,file,"back",file_c);
            draw_s(renderer,720,10,55,30,file,"save as",file_c);

            if (showSuggestions && (SDL_GetTicks() - suggestionStartTime < SUGGESTION_DISPLAY_TIME)) {
                int suggestionY = 50;
                SDL_Color suggestionColor = {255, 165, 0, 255};
                for (const auto& suggestion : suggestions) {
                    renderText(renderer, font1, suggestion, 300, suggestionY, suggestionColor);
                    suggestionY += 20;
                }
            }
            if (showError2 && SDL_GetTicks() - errorStartTime <= ERROR_DISPLAY_TIME) {
                if (!errors.empty()) {
                    int errorY = 50;
                    if(showSuggestions){
                        errorY += 20*suggestions.size();
                    }
                    for (size_t i2 = 0; i2 < errors.size(); i2++) {
                        renderText(renderer, font1, errors[i2], 300, errorY, {255, 0, 0, 255});

                        errorY += 20;
                    }
                    showError = false;
                }
            }

            if (showUnclosedCommentError) {
                string errorMsg = "Error: Unclosed multi-line comment detected!";
                renderText(renderer, font1, errorMsg, 300, 50, {255, 0, 0, 255});

                int errorY = 70;
                for (const auto& error : unclosedCommentErrors) {
                    string specificError = "Line " + to_string(error.first) + ": Comment started here";
                    renderText(renderer, font1, specificError, 300, errorY, {255, 0, 0, 255});
                    errorY += 20;
                }

                if (SDL_GetTicks() - unclosedCommentErrorStartTime >= UNCLOSED_COMMENT_DISPLAY_TIME) {
                    showUnclosedCommentError = false;
                }
            }
            if (showKeywordErrors) {
                string errorMsg = "Error: Similar or misspelled keywords detected!";
                renderText(renderer, font1, errorMsg, 300, 50, {255, 0, 0, 255});

                int errorY = 70;
                for (const auto &error: keywordErrors) {
                    string specificError =
                            "Line " + to_string(error.first) + ": Did you mean '" + findSimilarKeyword(error.second) +
                            "' instead of '" + error.second + "'?";
                    renderText(renderer, font1, specificError, 300, errorY, {255, 0, 0, 255});
                    errorY += 20;
                }

                if (SDL_GetTicks() - keywordErrorStartTime >= KEYWORD_ERROR_DISPLAY_TIME) {
                    showKeywordErrors = false;
                }
            }
            if (showStringErrors) {
                string errorMsg = "Error: Unclosed string detected!";
                renderText(renderer, font1, errorMsg, 300, 50, {255, 0, 0, 255});

                int errorY = 70;
                for (const auto& error : stringErrors) {
                    string specificError = "Line " + to_string(error.first) + ": Unclosed string started here";
                    renderText(renderer, font1, specificError, 300, errorY, {255, 0, 0, 255});
                    errorY += 20;
                }

                if (SDL_GetTicks() - stringErrorStartTime >= STRING_ERROR_DISPLAY_TIME) {
                    showStringErrors = false;
                }
            }
            if (showUndefinedVariableErrors) {
                string errorMsg = "Error: Undefined variables detected or string without double quotation!";
                renderText(renderer, font1, errorMsg, 300, 50, {255, 0, 0, 255});

                int errorY = 70;
                for (const auto& error : undefinedVariableErrors) {
                    string specificError = "Line " + to_string(error.first) + ": Undefined variable '" + error.second + "'";
                    renderText(renderer, font1, specificError, 300, errorY, {255, 0, 0, 255});
                    errorY += 20;
                }

                if (SDL_GetTicks() - undefinedVariableErrorStartTime >= UNDEFINED_VARIABLE_ERROR_DISPLAY_TIME) {
                    showUndefinedVariableErrors = false;
                }
            }

            SDL_SetRenderDrawColor(renderer, 0, 0, 255, 100);

            for (int line = startSelection; line <= endSelection; line++) {
                SDL_Rect selectionRect;

                if (line == startSelection)
                    selectionRect.x = selectionStartX*12+200;
                else
                    selectionRect.x = 200;

                selectionRect.y = line * 22+70;

                if (line == endSelection)
                    selectionRect.w = selectionEndX*12+200 - selectionRect.x;
                else
                    selectionRect.w = SCREEN_WIDTH - selectionRect.x;

                selectionRect.h = LINE_HEIGHT;

                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                SDL_RenderFillRect(renderer, &selectionRect);
            }
            if (showOperatorError && (SDL_GetTicks() - operatorErrorStartTime < ERROR_DISPLAY_TIME)) {
                string errorMsg = "Operator Errors Detected:";
                renderText(renderer, font1, errorMsg, 300, 50, {255, 0, 0, 255});
                int errorY = 70;
                for (const auto& err : operatorErrors) {
                    renderText(renderer, font1, err, 300, errorY, {255, 0, 0, 255});
                    errorY += 20;
                }

                if (SDL_GetTicks() - operatorErrorStartTime >= ERROR_DISPLAY_TIME) {
                    showOperatorError = false;
                }
            }
            if (isJumpingToLine) {
                string prompt = "Jump to line: " + jumpLineInput;
                SDL_Color promptColor = {255, 0, 0, 255};
                renderText(renderer, font, prompt, SCREEN_WIDTH - 200, 10, promptColor);
            }
            if (is_address) {
                string prompt = "address : " + address_of_file;
                SDL_Color promptColor = {255, 0, 0, 255};
                renderText(renderer, font, prompt, SCREEN_WIDTH - 500, 30, promptColor);
            }
            if (showMissingSemicolonErrors) {
                int errorY = 50;
                for (const auto& error : missingSemicolonErrors) {
                    string errorMsg = "Error: Missing semicolon at line " + to_string(error.first) + ": " + error.second;
                    renderText(renderer, font1, errorMsg, 300, errorY, {255, 0, 0, 255});
                    errorY += 20;
                }


                if (SDL_GetTicks() - missingSemicolonErrorStartTime >= MISSING_SEMICOLON_ERROR_DISPLAY_TIME) {
                    showMissingSemicolonErrors = false;
                }
            }
            if (showBracketErrors) {
                string errorMsg = "Error: Mismatched brackets detected!";
                renderText(renderer, font1, errorMsg, 300, 50, {255, 0, 0, 255});

                int errorY = 70;
                for (const auto& error : bracketErrors) {
                    string specificError = "Line " + to_string(error.first + 1) + ": Mismatched bracket";
                    renderText(renderer, font1, specificError, 300, errorY, {255, 0, 0, 255});
                    errorY += 20;
                }

                if (SDL_GetTicks() - bracketErrorStartTime >= BRACKET_ERROR_DISPLAY_TIME) {
                    showBracketErrors = false;
                }
            }

            SDL_RenderPresent(renderer);
        }
    }


    TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();

    return 0;
}


void ensureLastLineVisible(int currentLine, int &scrollOffset, int SCREEN_HEIGHT, int LINE_HEIGHT, int totalLines) {
    int cursorY = currentLine * LINE_HEIGHT - scrollOffset + 70;
    if (cursorY < 70) {

        scrollOffset = currentLine * LINE_HEIGHT - 70;
    } else if (cursorY + LINE_HEIGHT > SCREEN_HEIGHT) {

        scrollOffset = (currentLine + 1) * LINE_HEIGHT - (SCREEN_HEIGHT - 70);
    }


    int contentHeight = totalLines * LINE_HEIGHT;
    if (contentHeight > SCREEN_HEIGHT - 70) {
        scrollOffset = min(scrollOffset, contentHeight - (SCREEN_HEIGHT - 70));
    } else {
        scrollOffset = 0;
    }
}

#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <stdexcept>

using namespace std;
class Repository;

class Node {
public:
    string name;
    bool isDirectory;
    Node* parent;
    Repository* repository;
    vector<Node*> children;
    vector<string> content;

    Node(string n, bool dir, Node* p = nullptr) {
        name = n;
        isDirectory = dir;
        parent = p;
        repository = nullptr;
    }
};
class Repository {
public:
    Node* root;
    string currentBranch;
    bool hasCommit;

    Repository(Node* r) {
        root = r;
        currentBranch = "main";
        hasCommit = false;
    }
};
class Workspace {
private:
    Node* root;
    Node* current;
    vector<Repository*> repositories;

    Node* findChild(Node* directory, string name) {
        if (directory == nullptr || !directory->isDirectory) {
            return nullptr;
        }

        for (int i = 0; i < directory->children.size(); i++) {
            if (directory->children[i]->name == name) {
                return directory->children[i];
            }
        }

        return nullptr;
    }
    void deleteTree(Node* node) {
    if (node == nullptr) {
        return;
    }

    for (int i = 0; i < node->children.size(); i++) {
        deleteTree(node->children[i]);
    }

    delete node;
}

    bool isValidName(string name) {
        if (name == "" || name == "." || name == "..") {
            return false;
        }

        for (int i = 0; i < name.length(); i++) {
            char c = name[i];

            if (!((c >= 'a' && c <= 'z') ||
                  (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') ||
                  c == '.' || c == '-' || c == '_')) {
                return false;
            }
        }

        return true;
    }

    void checkNoExtraArguments(stringstream& ss) {
        string extra;

        if (ss >> extra) {
            throw runtime_error("Too many arguments");
        }
    }

    Node* resolvePath(string path) {
        if (path == "") {
            return nullptr;
        }

        Node* temp;

        if (path[0] == '/') {
            temp = root;
        }
        else {
            temp = current;
        }

        stringstream ss(path);
        string part;

        while (getline(ss, part, '/')) {
            if (part == "" || part == ".") {
                continue;
            }

            if (part == "..") {
                if (temp->parent != nullptr) {
                    temp = temp->parent;
                }
            }
            else {
                temp = findChild(temp, part);

                if (temp == nullptr) {
                    return nullptr;
                }
            }
        }

        return temp;
    }

public:
    Workspace() {
        root = new Node("/", true);
        current = root;
    }
   ~Workspace() {
    for (Repository* repo : repositories) {
        delete repo;
    }

    deleteTree(root);
}

    void pwd() {
        vector<string> path;
        Node* temp = current;

        while (temp != nullptr && temp != root) {
            path.push_back(temp->name);
            temp = temp->parent;
        }

        cout << "/";

        for (int i = static_cast<int>(path.size()) - 1; i >= 0; i--) {
            cout << path[i];

            if (i > 0) {
                cout << "/";
            }
        }

        cout << endl;
    }

    void ls() {
        vector<string> names;

        for (int i = 0; i < current->children.size(); i++) {
            names.push_back(current->children[i]->name);
        }

        for (int i = 0; i < names.size(); i++) {
            for (int j = i + 1; j < names.size(); j++) {
                if (names[i] > names[j]) {
                    string temp = names[i];
                    names[i] = names[j];
                    names[j] = temp;
                }
            }
        }

        for (int i = 0; i < names.size(); i++) {
            cout << names[i] << endl;
        }
    }

    void mkdir(string name) {
        if (!isValidName(name)) {
            throw runtime_error("Invalid directory name");
        }

        if (findChild(current, name) != nullptr) {
            throw runtime_error("A file or directory with this name already exists");
        }

        Node* newDirectory = new Node(name, true, current);
        current->children.push_back(newDirectory);
    }

    void touch(string name) {
        if (!isValidName(name)) {
            throw runtime_error("Invalid file name");
        }

        Node* file = findChild(current, name);

        if (file != nullptr) {
            if (file->isDirectory) {
                throw runtime_error("A directory with this name already exists");
            }

            return;
        }

        Node* newFile = new Node(name, false, current);
        current->children.push_back(newFile);
    }

    void echo(string name, string text, bool append) {
        if (!isValidName(name)) {
            throw runtime_error("Invalid file name");
        }

        Node* file = findChild(current, name);

        if (file != nullptr && file->isDirectory) {
            throw runtime_error("Cannot write to a directory");
        }

        if (file == nullptr) {
            file = new Node(name, false, current);
            current->children.push_back(file);
        }

        if (!append) {
            file->content.clear();
        }

        file->content.push_back(text);
    }

    void executeEcho(string command) {
        int firstQuote = command.find('"');

        if (firstQuote == -1) {
            throw runtime_error("Text must be inside quotation marks");
        }

        int secondQuote = command.find('"', firstQuote + 1);

        if (secondQuote == -1) {
            throw runtime_error("Closing quotation mark is missing");
        }

        string text = command.substr(
            firstQuote + 1,
            secondQuote - firstQuote - 1
        );

        string rest = command.substr(secondQuote + 1);

        stringstream ss(rest);
        string operation;
        string fileName;

        if (!(ss >> operation >> fileName)) {
            throw runtime_error("Invalid echo command");
        }

        if (operation != ">" && operation != ">>") {
            throw runtime_error("Invalid echo operator");
        }

        checkNoExtraArguments(ss);

        echo(fileName, text, operation == ">>");
    }

    void cat(string name) {
        if (!isValidName(name)) {
            throw runtime_error("Invalid file name");
        }

        Node* file = findChild(current, name);

        if (file == nullptr) {
            throw runtime_error("File not found");
        }

        if (file->isDirectory) {
            throw runtime_error("Cannot read a directory");
        }

        for (int i = 0; i < file->content.size(); i++) {
            cout << file->content[i] << endl;
        }
    }

    void rm(string name) {
        if (!isValidName(name)) {
            throw runtime_error("Invalid file name");
        }

        Node* file = findChild(current, name);

        if (file == nullptr) {
            throw runtime_error("File not found");
        }

        if (file->isDirectory) {
            throw runtime_error("Cannot remove a directory");
        }

        for (int i = 0; i < current->children.size(); i++) {
            if (current->children[i] == file) {
                current->children.erase(current->children.begin() + i);
                delete file;
                return;
            }
        }
    }

    void cd(string path) {
        if (path == "") {
            throw runtime_error("Path is missing");
        }

        Node* directory = resolvePath(path);

        if (directory == nullptr || !directory->isDirectory) {
            throw runtime_error("Directory not found");
        }

        current = directory;
    }
    void gitInit() {
    Node* temp = current;

    while (temp != nullptr) {
        if (temp->repository != nullptr) {
            cout << "Error: This directory is already inside a repository" << endl;
            return;
        }

        temp = temp->parent;
    }

    Repository* repo = new Repository(current);

    current->repository = repo;
    repositories.push_back(repo);

    cout << "Initialized empty Git repository" << endl;
}

    void executeCommand(string command) {
        stringstream ss(command);
        string cmd;
        string name;

        if (!(ss >> cmd)) {
            return;
        }

        if (cmd == "pwd") {
            checkNoExtraArguments(ss);
            pwd();
        }
        else if (cmd == "ls") {
            checkNoExtraArguments(ss);
            ls();
        }
        else if (cmd == "mkdir") {
            if (!(ss >> name)) {
                throw runtime_error("Directory name is missing");
            }

            checkNoExtraArguments(ss);
            mkdir(name);
        }
        else if (cmd == "touch") {
            if (!(ss >> name)) {
                throw runtime_error("File name is missing");
            }

            checkNoExtraArguments(ss);
            touch(name);
        }
        else if (cmd == "cat") {
            if (!(ss >> name)) {
                throw runtime_error("File name is missing");
            }

            checkNoExtraArguments(ss);
            cat(name);
        }
        else if (cmd == "rm") {
            if (!(ss >> name)) {
                throw runtime_error("File name is missing");
            }

            checkNoExtraArguments(ss);
            rm(name);
        }
        else if (cmd == "cd") {
            if (!(ss >> name)) {
                throw runtime_error("Path is missing");
            }

            checkNoExtraArguments(ss);
            cd(name);
        }
        else if (cmd == "git") {
    string subCommand;

    if (!(ss >> subCommand)) {
        throw runtime_error("Git command is missing");
    }

    if (subCommand == "init") {
        checkNoExtraArguments(ss);
        gitInit();
    }
    else {
        throw runtime_error("Unknown git command");
    }
}
        else if (cmd == "exit") {
            checkNoExtraArguments(ss);
        }
        else {
            throw runtime_error("Unknown command");
        }
    }

    void run() {
        string command;

        while (true) {
            cout << "$ ";
            getline(cin, command);

            try {
                stringstream ss(command);
                string cmd;

                ss >> cmd;

                if (cmd == "exit") {
                    checkNoExtraArguments(ss);
                    break;
                }

                executeCommand(command);
            }
            catch (const exception& e) {
                cout << "Error: " << e.what() << endl;
            }
        }
    }
};
int main() {
    Workspace workspace;

    workspace.run();

    return 0;
}

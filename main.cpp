#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <stdexcept>
#include <ctime>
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
class FileSnapshot {
public:
    string path;
    vector<string> content;
};

class Commit {
public:
    int id;
    int parentID;
    string message;
    string authorName;
    string authorEmail;
    string date;
    vector<FileSnapshot> snapshot;
};
class Repository {
public:
    Node* root;
    string currentBranch;
    bool hasCommit;
    vector<FileSnapshot> staging;
vector<Commit> commits;
int nextCommitID = 1;

    Repository(Node* r) {
        root = r;
        currentBranch = "main";
        hasCommit = false;
    }
};
class Workspace {
private:
    string userName;
    string userEmail;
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
    void gitConfig(string key, string value) {
    if (value.empty()) {
        throw runtime_error("Value is missing");
    }

    if (key == "user.name") {
        userName = value;
    }
    else if (key == "user.email") {
        userEmail = value;
    }
    else {
        throw runtime_error("Invalid config key");
    }
}
Repository* getCurrentRepository() {
    Node* temp = current;

    while (temp != nullptr) {
        if (temp->repository != nullptr) {
            return temp->repository;
        }

        temp = temp->parent;
    }

    throw runtime_error("Not a git repository");
}   
string getRelativePath(Node* node, Node* repoRoot) {
    string path = "";

    while (node != repoRoot) {
        if (node == nullptr) {
            throw runtime_error("Invalid path");
        }

        if (path == "") {
            path = node->name;
        }
        else {
            path = node->name + "/" + path;
        }

        node = node->parent;
    }

    return path;
}

int findSnapshot(const vector<FileSnapshot>& files,
                 string path) {
    for (int i = 0; i < files.size(); i++) {
        if (files[i].path == path) {
            return i;
        }
    }

    return -1;
}

void stageFile(Repository* repo, Node* file) {
    FileSnapshot snapshot;

    snapshot.path = getRelativePath(file, repo->root);
    snapshot.content = file->content;

    int index = findSnapshot(repo->staging, snapshot.path);

    if (index == -1) {
        repo->staging.push_back(snapshot);
    }
    else {
        repo->staging[index] = snapshot;
    }
}

void collectFiles(Node* directory, Repository* repo) {
    for (int i = 0; i < directory->children.size(); i++) {
        Node* child = directory->children[i];

        if (child->isDirectory) {
            collectFiles(child, repo);
        }
        else {
            stageFile(repo, child);
        }
    }
}

void gitAdd(string name) {
    Repository* repo = getCurrentRepository();

    if (name == ".") {
        string prefix = getRelativePath(current, repo->root);

        for (int i = repo->staging.size(); i > 0; i--) {
            string path = repo->staging[i - 1].path;

            if (prefix == "" ||
                path.find(prefix + "/") == 0) {
                repo->staging.erase(
                    repo->staging.begin() + i - 1);
            }
        }

        collectFiles(current, repo);
        return;
    }

    Node* file = findChild(current, name);

    if (file != nullptr) {
        if (file->isDirectory) {
            throw runtime_error("Not a file");
        }

        stageFile(repo, file);
        return;
    }

    string path = getRelativePath(current, repo->root);

    if (path != "") {
        path += "/";
    }

    path += name;

    int index = findSnapshot(repo->staging, path);

    if (index != -1) {
        repo->staging.erase(repo->staging.begin() + index);
    }
    else {
        throw runtime_error("File not found");
    }
}
Repository* getActiveRepository() {
    Node* temp = current;

    while (temp != nullptr) {
        if (temp->repository != nullptr) {
            return temp->repository;
        }

        temp = temp->parent;
    }

    throw runtime_error("Not a git repository");
}
int snapshotIndex(const vector<FileSnapshot>& files,
                  string path) {
    for (int i = 0; i < files.size(); i++) {
        if (files[i].path == path) {
            return i;
        }
    }
    return -1;
}

string repositoryPath(Node* node, Node* repoRoot) {
    string path = "";

    while (node != repoRoot) {
        if (node == nullptr) {
            throw runtime_error("Invalid path");
        }

        if (path == "") {
            path = node->name;
        }
        else {
            path = node->name + "/" + path;
        }

        node = node->parent;
    }

    return path;
}

void collectWorkingFiles(Node* node,
                         string path,
                         vector<FileSnapshot>& files) {
    if (!node->isDirectory) {
        FileSnapshot file;
        file.path = path;
        file.content = node->content;
        files.push_back(file);
        return;
    }

    for (int i = 0; i < node->children.size(); i++) {
        Node* child = node->children[i];
        string childPath = child->name;

        if (path != "") {
            childPath = path + "/" + childPath;
        }

        collectWorkingFiles(child, childPath, files);
    }
}

bool sameSnapshots(const vector<FileSnapshot>& a,
                   const vector<FileSnapshot>& b) {
    if (a.size() != b.size()) {
        return false;
    }

    for (int i = 0; i < a.size(); i++) {
        int index = snapshotIndex(b, a[i].path);

        if (index == -1) {
            return false;
        }

        if (a[i].content != b[index].content) {
            return false;
        }
    }

    return true;
}

void gitReset(string name) {
    Repository* repo = getActiveRepository();

    string path = repositoryPath(current, repo->root);

    if (path != "") {
        path += "/";
    }

    path += name;

    int index = snapshotIndex(repo->staging, path);

    if (index != -1) {
        repo->staging.erase(repo->staging.begin() + index);
    }

    if (!repo->commits.empty()) {
        vector<FileSnapshot>& last =
            repo->commits.back().snapshot;

        int oldIndex = snapshotIndex(last, path);

        if (oldIndex != -1) {
            repo->staging.push_back(last[oldIndex]);
        }
    }
}

void gitCommit(string message) {
    Repository* repo = getActiveRepository();

    if (userName.empty() || userEmail.empty()) {
        throw runtime_error("Configure user name and email first");
    }

    vector<FileSnapshot> previous;

    if (!repo->commits.empty()) {
        previous = repo->commits.back().snapshot;
    }

    if (sameSnapshots(previous, repo->staging)) {
        vector<FileSnapshot> working;

        collectWorkingFiles(repo->root, "", working);

        if (sameSnapshots(working, repo->staging)) {
            cout << "nothing to commit, working tree clean" << endl;
        }
        else {
            cout << "no changes added to commit" << endl;
        }

        return;
    }

    Commit c;

    c.id = repo->nextCommitID;
    c.parentID = 0;

    if (!repo->commits.empty()) {
        c.parentID = repo->commits.back().id;
    }

    c.message = message;
    c.authorName = userName;
    c.authorEmail = userEmail;

    time_t now = time(nullptr);
    char dateText[80];

    strftime(dateText, 80,
             "%Y-%m-%d %H:%M:%S",
             localtime(&now));

    c.date = dateText;
    c.snapshot = repo->staging;

    repo->commits.push_back(c);
    repo->nextCommitID++;
    repo->hasCommit = true;

    cout << "[" << repo->currentBranch
         << " " << c.id << "] "
         << message << endl;
}

void printStatusGroup(string title,
                      vector<string>& items) {
    if (items.empty()) {
        return;
    }

    for (int i = 0; i < items.size(); i++) {
        for (int j = i + 1; j < items.size(); j++) {
            if (items[i] > items[j]) {
                string temp = items[i];
                items[i] = items[j];
                items[j] = temp;
            }
        }
    }

    cout << title << endl;

    for (int i = 0; i < items.size(); i++) {
        cout << "    " << items[i] << endl;
    }
}

void gitStatus() {
    Repository* repo = getActiveRepository();

    vector<FileSnapshot> previous;
    vector<FileSnapshot> working;

    if (!repo->commits.empty()) {
        previous = repo->commits.back().snapshot;
    }

    collectWorkingFiles(repo->root, "", working);

    vector<string> staged;
    vector<string> modified;
    vector<string> untracked;

    for (int i = 0; i < repo->staging.size(); i++) {
        FileSnapshot file = repo->staging[i];

        int oldIndex = snapshotIndex(previous, file.path);
        int workIndex = snapshotIndex(working, file.path);

        if (oldIndex == -1) {
      staged.push_back("new file: " + file.path);
        }
        else if (file.content != previous[oldIndex].content) {
            staged.push_back(file.path + " (modified)");
        }

        if (workIndex == -1) {
            modified.push_back(file.path + " (deleted)");
        }
        else if (file.content != working[workIndex].content) {
            modified.push_back(file.path + " (modified)");
        }
    }

    for (int i = 0; i < previous.size(); i++) {
        if (snapshotIndex(repo->staging,
                          previous[i].path) == -1) {
            staged.push_back(previous[i].path + " (deleted)");
        }
    }

    for (int i = 0; i < working.size(); i++) {
        if (snapshotIndex(repo->staging,
                          working[i].path) == -1) {
            untracked.push_back(working[i].path);
        }
    }

    cout << "On branch " << repo->currentBranch << endl;

    printStatusGroup("Staged changes:", staged);
    printStatusGroup("Modified (not staged):", modified);
    printStatusGroup("Untracked files:", untracked);

    if (staged.empty() && modified.empty()
        && untracked.empty()) {
        cout << "nothing to commit, working tree clean" << endl;
    }
}

void gitLog() {
    Repository* repo = getActiveRepository();

    if (repo->commits.empty()) {
        throw runtime_error("No commits yet");
    }

    for (int i = static_cast<int>(
             repo->commits.size()) - 1; i >= 0; i--) {

        Commit c = repo->commits[i];

        cout << "commit " << c.id << endl;

        cout << "Author: " << c.authorName
             << " <" << c.authorEmail << ">" << endl;

        cout << "Date: " << c.date << endl;
        cout << endl;
        cout << "    " << c.message << endl;
        cout << endl;
    }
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
       else if (cmd == "echo") {
    executeEcho(command);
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
else if (subCommand == "config") {
    string key, value;

    if (!(ss >> key)) {
        throw runtime_error("Config key is missing");
    }

    getline(ss >> ws, value);

    if (value.size() >= 2 &&
        value.front() == '"' &&
        value.back() == '"') {
        value = value.substr(1, value.size() - 2);
    }

    gitConfig(key, value);
}
else if (subCommand == "add") {
    if (!(ss >> name)) {
        throw runtime_error("File name is missing");
    }

    checkNoExtraArguments(ss);
    gitAdd(name);
}
else if (subCommand == "reset") {
    if (!(ss >> name)) {
        throw runtime_error("File name is missing");
    }

    checkNoExtraArguments(ss);
    gitReset(name);
}
else if (subCommand == "commit") {
    string option, message;

    if (!(ss >> option) || option != "-m") {
        throw runtime_error("Commit message is missing");
    }

    getline(ss >> ws, message);

    if (message.size() < 2 ||
        message.front() != '"' ||
        message.back() != '"') {
        throw runtime_error("Invalid commit message");
    }

    message = message.substr(1, message.size() - 2);

    if (message.empty()) {
        throw runtime_error("Empty commit message");
    }

    gitCommit(message);
}
else if (subCommand == "status") {
    checkNoExtraArguments(ss);
    gitStatus();
}
else if (subCommand == "log") {
    checkNoExtraArguments(ss);
    gitLog();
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

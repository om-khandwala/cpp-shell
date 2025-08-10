#include "shell.h"
#include <readline/readline.h>
#include <readline/history.h>
#include <unistd.h>
#include <cstdlib>

unordered_set<string> external_commands;
string cached_path_env;

void cache_external_commands() {
    const char* path_env = getenv("PATH");
    if (!path_env) return;
    string path_str(path_env);
    if (path_str == cached_path_env) return; // No change

    cached_path_env = path_str;
    external_commands.clear();

    stringstream ss(path_str);
    string dir;
    while (getline(ss, dir, ':')) {
        if (!fs::exists(dir)) continue;
        for (const auto& file : fs::directory_iterator(dir)) {
            if (file.is_regular_file() && access(file.path().c_str(), X_OK) == 0) {
                external_commands.insert(file.path().filename().string());
            }
        }
    }
}

char* command_generator(const char* text, int state) {
    static vector<string> matches;
    static size_t match_index;

    if (state == 0) {
        cache_external_commands();
        matches.clear();
        match_index = 0;

        unordered_set<string> all_candidates = commands;
        all_candidates.insert(external_commands.begin(), external_commands.end());

        string_view prefix(text);
        for (const auto& candidate : all_candidates) {
            if (candidate.compare(0, prefix.size(), prefix) == 0) {
                matches.push_back(candidate);
            }
        }
    }

    if (match_index < matches.size()) {
        return strdup(matches[match_index++].c_str());
    }
    return nullptr;
}


char** command_completion(const char* text, int start, int end) {
  // rl_attempted_completion_over = 1; // prevent readline from filename completion
  return rl_completion_matches(text, command_generator);
}
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <vector>
#include <algorithm>

std::string fixPath(std::string path) {
    // /c/... -> C:/...
    #ifdef _WIN32
    std::replace(path.begin(), path.end(), '/', '\\');
    if (path.size() > 2 && path[0] == '\\' && std::isalpha(path[1]) && path[2] == '\\') {
    #else
    if (path.size() > 2 && path[0] == '/' && std::isalpha(path[1]) && path[2] == '/') {
    #endif
        path[0] = std::toupper(path[1]);
        path[1] = ':';
    }

    // /ucrt64/... -> C:/msys64/ucrt64/...
    if (path.rfind("\\ucrt64\\", 0) == 0) {
        path = "C:\\msys64" + path;
    }


    return path;
}

std::string extractPath(const std::string& line) {
    auto pos = line.find("=>");
    if (pos == std::string::npos) return "";

    std::string right = line.substr(pos + 2);

    auto end = right.find("(");
    if (end != std::string::npos)
        right = right.substr(0, end);

    // trim
    while (!right.empty() && right.front() == ' ') right.erase(0, 1);
    while (!right.empty() && right.back() == ' ') right.pop_back();

    return fixPath(right);
}

bool shouldCopy(const std::string& path) {
    return path.find("C:\\WINDOWS") == std::string::npos &&
           path.find("System32") == std::string::npos;
}

std::vector<std::string> readDepsFile(const std::string& file) {
    std::ifstream in(file);
    std::vector<std::string> paths;

    if (!in) {
        std::cerr << "Error opening file!\n";
        return paths;
    }

    std::string line;
    while (std::getline(in, line)) {
        std::string path = extractPath(line);

        if (path.empty()) continue;
        if (!shouldCopy(path)) continue;

        paths.push_back(path);
    }

    return paths;
}

void copyFromFile(int argc, char * argv[]) {
    std::filesystem::path exePath = std::filesystem::absolute(argv[1]);
    std::filesystem::path arquivo_txt = exePath.parent_path() / "deps.txt";

    auto arquivos = readDepsFile(arquivo_txt.string());

    for (const auto& path : arquivos) {
        try {
            std::filesystem::path p(path);
            std::string nome = p.filename().string();

            std::filesystem::copy(
                path,
                exePath.parent_path().string() + "/" + nome,
                std::filesystem::copy_options::overwrite_existing
            );

            std::cout << "Copied: " << path << "\n";
        } catch (...) {
            std::cout << "Failed: " << path << "\n";
        }
    }
}

void doLdd(int argc, char * argv[]){
    

    std::filesystem::path exePath(argv[1]);
    std::filesystem::path depsFile =
    exePath.parent_path() / "deps.txt";

    std::string command = "ldd \"" + exePath.string() + "\" > \"" + depsFile.string() + "\"";
    system(command.c_str());
}

int main (int argc, char * argv[]){
    if (argc < 2){
        std::cerr << "Uso: " << argv[0] << " <executavel>\n";
        return 0;
    }
    doLdd(argc, argv);
    copyFromFile(argc, argv);
    return 0;
}
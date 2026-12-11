#include "selftest_core.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <sys/stat.h>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace envtest {
namespace {

std::string joinPath(const std::string& directory, const std::string& name)
{
    if (directory.empty() || directory == ".") {
        return "./" + name;
    }
    const char last = directory.back();
    return directory + ((last == '/' || last == '\\') ? "" : "/") + name;
}

int processId()
{
#ifdef _WIN32
    return _getpid();
#else
    return static_cast<int>(getpid());
#endif
}

}

CheckResult checkConfigFile(const std::string& directory, const std::string& name)
{
    const std::string path = joinPath(directory, name);
    struct stat info {};
    if (stat(path.c_str(), &info) != 0) {
        return { name, false, "missing or inaccessible: " + path };
    }
    if (!S_ISREG(info.st_mode)) {
        return { name, false, "not a regular file: " + path };
    }

    std::ifstream input(path);
    if (!input.is_open()) {
        return { name, false, "cannot open: " + path };
    }

    double value = 0.0;
    if (!(input >> value)) {
        return { name, false, "not a numeric value: " + path };
    }
    input >> std::ws;
    if (!input.eof()) {
        return { name, false, "trailing non-whitespace data: " + path };
    }
    if (!std::isfinite(value)) {
        return { name, false, "value is not finite: " + path };
    }

    std::ostringstream detail;
    detail << "value=" << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return { name, true, detail.str() };
}

CheckResult checkDirectoryWrite(const std::string& directory)
{
    const std::string probeName = ".smartcar_env_selftest_probe_" + std::to_string(processId());
    const std::string path = joinPath(directory, probeName);
    const std::string token = "smartcar-env-selftest\n";
    std::remove(path.c_str());

    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        if (!output.is_open()) {
            return { "directory_write", false, "cannot create probe: " + path };
        }
        output << token;
        if (!output.good()) {
            output.close();
            std::remove(path.c_str());
            return { "directory_write", false, "cannot write probe: " + path };
        }
    }

    std::string actual;
    {
        std::ifstream input(path, std::ios::binary);
        if (!input.is_open()) {
            std::remove(path.c_str());
            return { "directory_write", false, "cannot reopen probe: " + path };
        }
        std::ostringstream buffer;
        buffer << input.rdbuf();
        actual = buffer.str();
    }

    const bool removed = std::remove(path.c_str()) == 0;
    if (actual != token) {
        return { "directory_write", false, "probe content mismatch" };
    }
    if (!removed) {
        return { "directory_write", false, "cannot remove probe: " + path };
    }
    return { "directory_write", true, "create/read/remove probe succeeded" };
}

}

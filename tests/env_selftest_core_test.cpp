#include "selftest_core.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

static void writeText(const fs::path& path, const std::string& value)
{
    std::ofstream out(path, std::ios::binary);
    out << value;
}

int main()
{
    const fs::path root = fs::temp_directory_path() / "smartcar_env_selftest_core";
    fs::remove_all(root);
    fs::create_directories(root);

    writeText(root / "valid", "1500000\n");
    assert(envtest::checkConfigFile(root.string(), "valid").passed);

    assert(!envtest::checkConfigFile(root.string(), "missing").passed);

    writeText(root / "empty", "");
    assert(!envtest::checkConfigFile(root.string(), "empty").passed);

    writeText(root / "trailing", "12.5 garbage\n");
    assert(!envtest::checkConfigFile(root.string(), "trailing").passed);

    writeText(root / "not_finite", "nan\n");
    assert(!envtest::checkConfigFile(root.string(), "not_finite").passed);

    fs::create_directories(root / "directory");
    assert(!envtest::checkConfigFile(root.string(), "directory").passed);

    assert(envtest::checkDirectoryWrite(root.string()).passed);
    for (const auto& entry : fs::directory_iterator(root)) {
        assert(entry.path().filename().string().find(".smartcar_env_selftest_probe_") != 0);
    }

    fs::remove_all(root);
    std::cout << "ENV_SELFTEST_CORE_TESTS=PASS\n";
    return 0;
}

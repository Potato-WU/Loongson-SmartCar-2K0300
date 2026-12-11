#ifndef SMARTCAR_ENV_SELFTEST_CORE_H
#define SMARTCAR_ENV_SELFTEST_CORE_H

#include <string>

namespace envtest {

struct CheckResult {
    std::string name;
    bool passed;
    std::string detail;
};

CheckResult checkConfigFile(const std::string& directory, const std::string& name);
CheckResult checkDirectoryWrite(const std::string& directory);

}

#endif

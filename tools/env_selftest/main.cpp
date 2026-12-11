#include "selftest_core.h"

#include <array>
#include <cerrno>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/core/version.hpp>
#include <opencv2/imgproc.hpp>
#include <string>
#include <sys/types.h>
#include <sys/utsname.h>
#include <unistd.h>

namespace {

void printResult(const envtest::CheckResult& result, int& failureCount)
{
    std::cout << (result.passed ? "[PASS] " : "[FAIL] ") << result.name;
    if (!result.detail.empty()) {
        std::cout << " - " << result.detail;
    }
    std::cout << '\n';
    if (!result.passed) {
        ++failureCount;
    }
}

envtest::CheckResult checkOpenCvVersion()
{
    const std::string runtimeVersion = cv::getVersionString();
    const bool compileVersionOk = CV_VERSION_MAJOR == 4 && CV_VERSION_MINOR == 10;
    const bool runtimeVersionOk = runtimeVersion.rfind("4.10", 0) == 0;
    return {
        "opencv_version",
        compileVersionOk && runtimeVersionOk,
        std::string("compile=") + CV_VERSION + ", runtime=" + runtimeVersion,
    };
}

envtest::CheckResult checkOpenCvOperation()
{
    try {
        const cv::Mat bgr(2, 2, CV_8UC3, cv::Scalar(10, 20, 30));
        cv::Mat gray;
        cv::cvtColor(bgr, gray, cv::COLOR_BGR2GRAY);
        const double checksum = cv::sum(gray)[0];
        const bool valid = gray.rows == 2 && gray.cols == 2
            && gray.type() == CV_8UC1 && checksum > 0.0;
        return {
            "opencv_memory_operation",
            valid,
            "cvtColor checksum=" + std::to_string(checksum),
        };
    } catch (const cv::Exception& error) {
        return { "opencv_memory_operation", false, error.what() };
    } catch (const std::exception& error) {
        return { "opencv_memory_operation", false, error.what() };
    }
}

}

int main()
{
    std::cout << "[INFO] SELFTEST_START=smartcar_env_selftest\n";
    int failureCount = 0;

    struct utsname systemInfo {};
    if (uname(&systemInfo) == 0) {
        std::cout << "[INFO] system=" << systemInfo.sysname
                  << " release=" << systemInfo.release
                  << " machine=" << systemInfo.machine << '\n';
    } else {
        printResult({ "uname", false, std::strerror(errno) }, failureCount);
    }
    std::cout << "[INFO] effective_uid=" << static_cast<unsigned long>(geteuid()) << '\n';

    std::array<char, 4096> currentDirectory {};
    if (getcwd(currentDirectory.data(), currentDirectory.size()) != nullptr) {
        std::cout << "[INFO] working_directory=" << currentDirectory.data() << '\n';
    } else {
        printResult({ "getcwd", false, std::strerror(errno) }, failureCount);
    }

    printResult(envtest::checkDirectoryWrite("."), failureCount);

    constexpr std::array<const char*, 13> configNames {
        "kp",
        "ki",
        "kd",
        "mortor_kp",
        "mortor_ki",
        "mortor_kd",
        "start",
        "showImg",
        "destfps",
        "foresee",
        "saveImg",
        "speed",
        "servoMid",
    };
    for (const char* name : configNames) {
        printResult(envtest::checkConfigFile(".", name), failureCount);
    }

    printResult(checkOpenCvVersion(), failureCount);
    printResult(checkOpenCvOperation(), failureCount);

    std::cout << "[INFO] failure_count=" << failureCount << '\n';
    if (failureCount == 0) {
        std::cout << "SELFTEST_RESULT=PASS\n";
        return 0;
    }

    std::cout << "SELFTEST_RESULT=FAIL\n";
    return 1;
}
